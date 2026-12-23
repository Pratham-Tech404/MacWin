# MacWin

**Exploring Apple Silicon macOS firmware from Windows.**

MacWin is an experimental project focused on bringing Apple Silicon macOS IPSW inspection and related tooling to a native Windows environment.

The long-term research direction is ambitious: start with firmware inspection, investigate the underlying formats and architecture, and explore whether a macOS guest environment could eventually be built from that foundation.

MacWin is **not currently a macOS virtual machine, emulator, or Windows app that can boot macOS**. Those are not implemented features.

## Project direction

- **Host platform:** Windows 10 and Windows 11, x64
- **Implementation language:** C++20
- **Firmware target:** Apple Silicon macOS IPSW images
- **Initial focus:** IPSW container inspection, metadata parsing, and property-list format detection
- **Long-term research:** ARM64 execution and a possible macOS guest environment

## Current status

MacWin is in an early research and development stage.

| Area | Status |
| --- | --- |
| Windows x64 project direction | Defined |
| IPSW ZIP container and XML metadata inspection | Initial work |
| Binary property-list detection | Initial work |
| Full property-list decoding | Not implemented |
| APFS and AEA processing | Not implemented |
| ARM64 emulation | Not implemented |
| Graphical interface | Not implemented |
| macOS guest boot or execution | Not implemented |
| Windows build and test verification | Incomplete |

The status above is deliberately conservative. A file-format experiment is not the same thing as a working macOS runtime. Apparently that distinction still needs to be written down.

## Development roadmap

1. Establish a reliable Windows-native IPSW inspection workflow.
2. Expand metadata and property-list support.
3. Investigate firmware filesystem and image formats.
4. Research ARM64 execution and the system interfaces a guest would require.
5. Evaluate the feasibility of a macOS guest environment.

The roadmap describes research goals, not promised release features or dates.

## Repository lineage

MacWin is a separate project from **MacDows**. Its starting point is the [iDroid codebase](https://github.com/tiann/iDroid), which explores running iOS user space on Android.

The repository currently retains substantial iDroid-era source, build files, and documentation. That inherited material is not evidence that the Windows MacWin application or a macOS runtime is already implemented. MacWin-specific work is being developed toward its own Windows-focused purpose.

Please refer to the original [iDroid project](https://github.com/tiann/iDroid) for the upstream project's functionality and documentation.

## Contributing

Issues, technical discussion, and focused contributions are welcome. Please keep proposals aligned with the project's actual stage and avoid describing planned functionality as implemented.

## License

This repository is distributed under the GNU General Public License v3.0 or later. See [LICENSE](LICENSE) for the full terms. Code originating from other projects remains subject to its applicable copyright and license notices.
