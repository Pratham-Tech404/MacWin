import pathlib
import subprocess
import sys
import tempfile
import zipfile

INSPECTOR = pathlib.Path(sys.argv[1])
MANIFEST = b"""<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
  <key>ProductVersion</key><string>27.2.1</string>
  <key>ProductBuildVersion</key><string>24B156</string>
  <key>BuildIdentities</key><array><dict>
    <key>Info</key><dict>
      <key>DeviceClass</key><string>MacBookPro18,3</string>
      <key>ProductType</key><string>MacBookPro18,3</string>
    </dict>
  </dict></array>
</dict></plist>
"""

def run(path):
    return subprocess.run(
        [str(INSPECTOR), str(path)],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        check=False,
    )

with tempfile.TemporaryDirectory(prefix="macwin-tests-") as temp:
    root = pathlib.Path(temp)

    valid = root / "valid.ipsw"
    with zipfile.ZipFile(valid, "w", zipfile.ZIP_DEFLATED) as archive:
        archive.writestr("BuildManifest.plist", MANIFEST)
        archive.writestr("Restore.plist", b"<plist/>")
        archive.writestr("Firmware/test.im4p", b"placeholder")
    result = run(valid)
    assert result.returncode == 0, result.stderr
    assert "ProductVersion: 27.2.1" in result.stdout
    assert "ProductBuildVersion: 24B156" in result.stdout
    assert "MacBookPro18,3" in result.stdout

    missing = root / "missing-manifest.ipsw"
    with zipfile.ZipFile(missing, "w") as archive:
        archive.writestr("Restore.plist", b"<plist/>")
    result = run(missing)
    assert result.returncode == 4, (result.returncode, result.stdout, result.stderr)

    malformed = root / "malformed-manifest.ipsw"
    with zipfile.ZipFile(malformed, "w") as archive:
        archive.writestr("BuildManifest.plist", b"<plist><dict>")
    result = run(malformed)
    assert result.returncode == 5, (result.returncode, result.stdout, result.stderr)

    duplicate = root / "duplicate-manifest.ipsw"
    with zipfile.ZipFile(duplicate, "w") as archive:
        archive.writestr("BuildManifest.plist", MANIFEST)
        archive.writestr("Firmware/BuildManifest.plist", MANIFEST)
    result = run(duplicate)
    assert result.returncode == 7, (result.returncode, result.stdout, result.stderr)
    assert "multiple BuildManifest.plist" in result.stderr

    binary = root / "binary-manifest.ipsw"
    with zipfile.ZipFile(binary, "w") as archive:
        archive.writestr("BuildManifest.plist", b"bplist00" + bytes(32))
    result = run(binary)
    assert result.returncode == 6, (result.returncode, result.stdout, result.stderr)
    assert "binary plist encoding" in result.stderr

    broken_zip = root / "broken.ipsw"
    broken_zip.write_bytes(b"this is not a zip archive")
    result = run(broken_zip)
    assert result.returncode == 2, (result.returncode, result.stdout, result.stderr)

    oversized = root / "oversized-manifest.ipsw"
    with zipfile.ZipFile(oversized, "w", compression=zipfile.ZIP_STORED) as archive:
        with archive.open("BuildManifest.plist", "w") as target:
            target.write(b"x" * (16 * 1024 * 1024 + 1))
    result = run(oversized)
    assert result.returncode == 3, (result.returncode, result.stdout, result.stderr)

print("MacWin inspector tests passed.")
