#include <archive.h>
#include <archive_entry.h>
#include <pugixml.hpp>

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <limits>
#include <set>
#include <string>
#include <string_view>

namespace {
constexpr std::uint64_t kMaxEntries = 1'000'000;
constexpr std::uint64_t kMaxPlistBytes = 16 * 1024 * 1024;
constexpr std::string_view kBinaryPlistHeader = "bplist00";

struct Summary {
    std::uint64_t entries = 0;
    std::uint64_t known_uncompressed_bytes = 0;
    bool has_build_manifest = false;
    bool duplicate_build_manifest = false;
    bool has_restore_plist = false;
    bool has_firmware_payload = false;
    std::string build_manifest_xml;
};

bool ends_with(std::string_view value, std::string_view suffix) {
    return value.size() >= suffix.size()
        && value.substr(value.size() - suffix.size()) == suffix;
}

bool is_build_manifest(std::string_view name) {
    return name == "BuildManifest.plist" || ends_with(name, "/BuildManifest.plist");
}

bool is_restore_plist(std::string_view name) {
    return name == "Restore.plist" || ends_with(name, "/Restore.plist");
}

bool read_entry_bounded(archive* reader, std::string& output) {
    char buffer[64 * 1024];
    for (;;) {
        const la_ssize_t count = archive_read_data(reader, buffer, sizeof(buffer));
        if (count == 0) return true;
        if (count < 0) return false;
        const auto amount = static_cast<std::uint64_t>(count);
        if (amount > kMaxPlistBytes - output.size()) {
            std::cerr << "MacWin: BuildManifest.plist exceeds the 16 MiB inspection limit.\n";
            return false;
        }
        output.append(buffer, static_cast<std::size_t>(count));
    }
}

void collect_key_values(const pugi::xml_node& node,
                        const std::string& wanted,
                        std::set<std::string>& values) {
    for (pugi::xml_node child = node.first_child(); child; child = child.next_sibling()) {
        if (child.type() != pugi::node_element) continue;
        if (std::string_view(child.name()) == "key"
            && std::string_view(child.child_value()) == wanted) {
            const pugi::xml_node value = child.next_sibling();
            if (value && value.type() == pugi::node_element) {
                const std::string text = value.child_value();
                if (!text.empty()) values.insert(text);
            }
        }
        collect_key_values(child, wanted, values);
    }
}

void print_manifest_field(const pugi::xml_node& root,
                          const char* label,
                          const char* key) {
    std::set<std::string> values;
    collect_key_values(root, key, values);
    std::cout << label << ": ";
    if (values.empty()) {
        std::cout << "not present\n";
        return;
    }
    constexpr std::size_t kMaxShown = 8;
    std::size_t shown = 0;
    for (const auto& value : values) {
        if (shown == kMaxShown) {
            std::cout << ", ...";
            break;
        }
        if (shown++) std::cout << ", ";
        std::cout << value;
    }
    std::cout << "\n";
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
        if (++summary.entries > kMaxEntries) {
            std::cerr << "MacWin: archive exceeds the one-million-entry inspection limit.\n";
            status = ARCHIVE_FATAL;
            break;
        }

        const char* raw_name = archive_entry_pathname(entry);
        const std::string_view name = raw_name ? raw_name : "";
        const la_int64_t size = archive_entry_size(entry);
        if (size >= 0) {
            const auto unsigned_size = static_cast<std::uint64_t>(size);
            if (unsigned_size > std::numeric_limits<std::uint64_t>::max()
                                     - summary.known_uncompressed_bytes) {
                summary.known_uncompressed_bytes = std::numeric_limits<std::uint64_t>::max();
            } else {
                summary.known_uncompressed_bytes += unsigned_size;
            }
        }

        if (is_build_manifest(name)) {
            if (summary.has_build_manifest) {
                std::cerr << "MacWin: archive contains multiple BuildManifest.plist entries; refusing ambiguous metadata.\\n";
                summary.duplicate_build_manifest = true;
                status = ARCHIVE_FATAL;
                break;
            }
            summary.has_build_manifest = true;
            if (!read_entry_bounded(reader, summary.build_manifest_xml)) {
                status = ARCHIVE_FATAL;
                break;
            }
        } else {
            if (is_restore_plist(name)) summary.has_restore_plist = true;
            if (ends_with(name, ".dmg") || ends_with(name, ".aea")
                || ends_with(name, ".im4p") || ends_with(name, ".img4")) {
                summary.has_firmware_payload = true;
            }
            archive_read_data_skip(reader);
        }
    }

    const bool read_ok = status == ARCHIVE_EOF;
    if (!read_ok) {
        std::cerr << "MacWin: archive scan stopped: "
                  << (archive_error_string(reader) ? archive_error_string(reader) : "inspection limit or read error")
                  << "\n";
    }
    archive_read_close(reader);
    archive_read_free(reader);

    std::cout << "MacWin IPSW Inspector 0.2.0\n"
              << "File: " << path.string() << "\n"
              << "Entries: " << summary.entries << "\n"
              << "Known uncompressed size: " << summary.known_uncompressed_bytes << " bytes\n"
              << "BuildManifest.plist: " << (summary.has_build_manifest ? "found" : "not found") << "\n"
              << "Restore.plist: " << (summary.has_restore_plist ? "found" : "not found") << "\n"
              << "Firmware-like payloads: " << (summary.has_firmware_payload ? "found" : "not found") << "\n";

    if (summary.duplicate_build_manifest) return 7;
    if (!read_ok) return 3;
    if (summary.entries == 0 || !summary.has_build_manifest) {
        std::cerr << "MacWin: archive does not look like a complete IPSW restore image.\n";
        return 4;
    }

    if (summary.build_manifest_xml.size() >= kBinaryPlistHeader.size()
        && std::string_view(summary.build_manifest_xml.data(), kBinaryPlistHeader.size()) == kBinaryPlistHeader) {
        std::cerr << "MacWin: BuildManifest.plist uses binary plist encoding. "
                     "This build detects binary plists but does not decode them yet.\n";
        return 6;
    }

    pugi::xml_document manifest;
    const pugi::xml_parse_result parsed = manifest.load_buffer(
        summary.build_manifest_xml.data(), summary.build_manifest_xml.size());
    if (!parsed) {
        std::cerr << "MacWin: BuildManifest.plist is not readable XML: "
                  << parsed.description() << "\n";
        return 5;
    }

    std::cout << "\nBuild manifest metadata (values are read-only):\n";
    print_manifest_field(manifest, "ProductVersion", "ProductVersion");
    print_manifest_field(manifest, "ProductBuildVersion", "ProductBuildVersion");
    print_manifest_field(manifest, "ProductType", "ProductType");
    print_manifest_field(manifest, "DeviceClass", "DeviceClass");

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
