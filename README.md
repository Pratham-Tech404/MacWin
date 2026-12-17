# MacWin

**A Windows-native research project for inspecting Apple Silicon macOS IPSW restore images.**

MacWin is an experimental fork of [iDroid](https://github.com/tiann/iDroid), redirected toward a native Windows desktop application and research into Apple Silicon macOS execution on Windows.

> **Status: early prototype.** MacWin does not currently boot macOS, emulate Apple Silicon, or provide a macOS virtual machine. Its first Windows milestone is a native IPSW inspection tool.

## Project direction

The intended host is Windows 10/11 x64. An Apple Silicon macOS IPSW is a device restore image, not a conventional desktop installer.

Planned stages:
1. IPSW inspection and restore-manifest parsing.
2. Research into APFS, cryptexes, and firmware payload formats.
3. Evaluation of ARM64 CPU emulation and virtualization on Windows x64.
4. Research into the platform interfaces expected by Apple Silicon macOS.
5. A native Windows frontend for configuration, logs, and display.

Opening an IPSW does not mean its operating system can boot on another computer.

## Windows prototype

The initial native tool lives in the `windows-native/` directory.

### Requirements

- Windows 10 or Windows 11, x64
- Visual Studio 2022 Build Tools or another C++20 compiler
- CMake 3.24+
- Git and vcpkg

### Build

From Developer PowerShell:

```powershell
git clone --branch macwin/windows-native-prototype https://github.com/pratham-tech404/MacWin.git
cd MacWin
$env:VCPKG_ROOT = "C:\src\vcpkg"
cmake -S windows-native -B windows-native/build -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake"
cmake --build windows-native/build --config Release
```

Run:

```powershell
.\windows-native\build\Release\macwin-inspect.exe "C:\path\to\restore.ipsw"
```

The inspector reads the ZIP archive and reports entries, total uncompressed size, and selected fields from an XML `BuildManifest.plist`. Binary plist manifests are detected but not decoded yet. It does not decrypt firmware or modify the IPSW.\n\nRun the synthetic test suite after building:\n\n```powershell\nctest --test-dir windows-native/build -C Release --output-on-failure\n```

## Continuous integration\n\nThe `Windows native CI` GitHub Actions workflow configures the project with vcpkg, builds it on `windows-latest`, and runs the CTest suite.\n\n## Technical and licensing limits

- An Apple Silicon macOS IPSW targets Apple Silicon hardware. It is not a generic x64 Windows boot image.
- A Windows x64 host needs a substantial emulation or virtualization layer; native ARM64 execution cannot be assumed.
- Apple's macOS software licence restricts the hardware and virtualization environments in which macOS may be installed and run. Check the licence applicable to the exact version and intended setup.
- MacWin will not bundle Apple's firmware, keys, credentials, or proprietary operating-system components.

## Relationship to iDroid

MacWin is a fork. The inherited Android/iOS implementation and its history remain in the source tree while the Windows-native path is developed separately. Preserve upstream notices, file-level licences, and third-party licences. See `TRADEMARKS.md` and `LICENSE`.

## Roadmap

See `docs/macwin-roadmap.md` for milestones and architecture.

## Disclaimer

MacWin is independent and is not affiliated with, endorsed by, or sponsored by Apple Inc. Apple, macOS, and Apple Silicon are trademarks of Apple Inc.
