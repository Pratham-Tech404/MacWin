#include <archive.h>
#include <archive_entry.h>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>

namespace {
struct Summary {
    std::uint64_t entries = 0;
    std::uint64_t known_uncompressed_bytes = 0;
    bool has_build_manifest = false;
    bool has_restore_plist = false;
    bool has_firmware_payload = false;
};

bool ends_with(std::string_view value, std::string_view suffix) {
    return value.size() >= suffix.size()
        && value.substr(value.size() - suffix.size()) == suffix;
}

int inspect(const std::filesystem::path& path) {
    archive* reader = archive_read_new();
    if (!reader) {
        std::cerr << "MacWin: could not allocate archive reader.\n";
        return 2;
    }
    archive_read_support_filter_all(reader);
    archive_read_support_format_zip(reader);
    const std::string filename = path.string();

    if (archive_read_open_filename(reader, filename.c_str(), 64 * 1024) != ARCHIVE_OK) {
        std::cerr << "MacWin: cannot open archive: "
                  << (archive_error_string(reader) ? archive_error_string(reader) : "unknown error")
                  << "\n";
        archive_read_free(reader);
        return 2;
    }

    Summary summary;
    archive_entry* entry = nullptr;
    int status = ARCHIVE_OK;
    while ((status = archive_read_next_header(reader, &entry)) == ARCHIVE_OK) {
        ++summary.entries;
        const char* raw_name = archive_entry_pathname(entry);
        const std::string_view name = raw_name ? raw_name : "";
        const la_int64_t size = archive_entry_size(entry);
        if (size >= 0) summary.known_uncompressed_bytes += static_cast<std::uint64_t>(size);

        if (name == "BuildManifest.plist" || ends_with(name, "/BuildManifest.plist"))
            summary.has_build_manifest = true;
        if (name == "Restore.plist" || ends_with(name, "/Restore.plist"))
            summary.has_restore_plist = true;
        if (ends_with(name, ".dmg") || ends_with(name, ".aea")
            || ends_with(name, ".im4p") || ends_with(name, ".img4"))
            summary.has_firmware_payload = true;

        archive_read_data_skip(reader);
    }

    const bool read_ok = status == ARCHIVE_EOF;
    if (!read_ok) {
        std::cerr << "MacWin: archive scan stopped: "
                  << (archive_error_string(reader) ? archive_error_string(reader) : "unknown error")
                  << "\n";
    }
    archive_read_close(reader);
    archive_read_free(reader);

    std::cout << "MacWin IPSW Inspector 0.1.0\n"
              << "File: " << path.string() << "\n"
              << "Entries: " << summary.entries << "\n"
              << "Known uncompressed size: " << summary.known_uncompressed_bytes << " bytes\n"
              << "BuildManifest.plist: " << (summary.has_build_manifest ? "found" : "not found") << "\n"
              << "Restore.plist: " << (summary.has_restore_plist ? "found" : "not found") << "\n"
              << "Firmware-like payloads: " << (summary.has_firmware_payload ? "found" : "not found") << "\n";

    if (!read_ok) return 3;
    if (summary.entries == 0 || !summary.has_build_manifest) {
        std::cerr << "MacWin: archive does not look like a complete IPSW restore image.\n";
        return 4;
    }
    std::cout << "\nInspection complete. No firmware was extracted, decrypted, or modified.\n"
              << "Archive recognition does not prove that this IPSW targets a supported Mac.\n";
    return 0;
}
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: macwin-inspect <Apple-Silicon-macOS.ipsw>\n";
        return 1;
    }
    const std::filesystem::path path = std::filesystem::u8path(argv[1]);
    if (!std::filesystem::exists(path) || !std::filesystem::is_regular_file(path)) {
        std::cerr << "MacWin: input file does not exist or is not a regular file.\n";
        return 1;
    }
    return inspect(path);
}
