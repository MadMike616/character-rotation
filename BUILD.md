# Building Character Rotation

## Prerequisites

Use Windows x64 and an **x64 Visual Studio Developer Command Prompt** with the
Desktop development with C++ workload, MSVC, Windows SDK, CMake 3.29 or newer,
Ninja and Git on PATH. The maintained generator is Ninja with MSVC. No alternate
generator or direct compiler fallback is used.

Release toolchain tested: MSVC 19.51.36260.0, Windows SDK 10.0.26100.0,
CMake 4.3.1-msvc1 and Ninja 1.13.2. Optional verification/export scripts use
Python 3.11 or newer (tested with 3.13.14), standard library only.

## Configure, build, test and package

Run these commands from the source directory, including an extracted source ZIP:

```text
cmake --preset windows-x64-release
cmake --build --preset windows-x64-release
ctest --preset windows-x64-release
cpack --preset windows-x64-release
```

The preset puts all output in the sibling directory
`<source-directory-name>-build/windows-x64-release/`. The source tree remains
unchanged. CPack writes `character-rotation-<version>-windows-x64.zip` there.
Its complete file list comes from CMake install rules and
`packaging/runtime-files.json`; it contains the DLL and owned documents/licenses.
It excludes source tools, symbols and plugin-generated default TOMLs.

CMake's `project(VERSION)` is the authoritative version. Configuration generates
`generated/character_rotation_version.h` and `build-provenance.json` in the build
directory. C++ and Windows resources use that header. The SDK helper generates
the embedded configuration resource from `config/character-rotation.toml`.
No manual generation or Python is needed for a normal build.

The Release target uses C++20, `/O2 /MT /DNDEBUG /W4 /WX`, the Windows resource
compiler and `user32.lib`. C++ module scanning is disabled because no modules are
used. Compiler settings live only in CMake.

## Dependency restoration

CMake FetchContent retrieves the public MIT-licensed PluginSDK repository:

```text
https://github.com/D2RLoader/PluginSDK.git
8d6bf3633554800f0f870d9ae84fc1935ce223a3
```

This exact revision declares SDK **0.5.0** and integer plugin **ABI 5** in its
`include/D2RLPlugin/version.h`. It is header-only; there are no other third-party
runtime dependencies or companion executables. Git and network access to this
public repository are needed on first configure. The dependency is stored under
the external build directory. Restoration works without this project's Git
metadata and does not use a local SDK path. See THIRD_PARTY_NOTICES.md.

## Public tests and optional private capture

The test preset runs 10,082 assertions through production load/update/input/
lifecycle callbacks, mocked SDK/Windows services and private widget buffers.
It does not open a game process. Public tests mock native-byte admission;
they do not independently establish that a game build matches the guards.

`src/native_profile.h` is reviewed generated source sufficient for normal builds.
Its provenance and nine instruction spans are documented in NATIVE_CONTRACT.md.
Optional regeneration requires a separately supplied, non-distributed D2R
3.4.95032 / D2RLoader 1.4.1 `.text` capture, 30,076,928 bytes, SHA-256
`7a7a887eb7f49d0731030a94963d27d6a8da2043232efeb9e584866cd7ce53ba`.

```text
python tools/generate_native_profile.py --capture <capture> --output <external-directory>/native_profile.h
cmake --preset windows-x64-release -DCHARACTER_ROTATION_NATIVE_CAPTURE=<capture>
cmake --build --preset windows-x64-release
ctest --preset windows-x64-release
```

Compare the generated header with the retained source before replacing it.
The optional CTest verifies the capture hash before exercising all 10,082
assertions against actual captured instruction spans. The public test remains
enabled. Neither mode substitutes for the user-run game checks in TESTING.md.

## Release source and verification

Finalize all source, documentation and version changes, commit them and create
the `v<version>` tag **before** building published artifacts. From that checkout:

```text
python tools/export_source.py --ref v<version> --output <external-release-directory>
```

`packaging/source-files.json` declares the complete repository inventory.
The exporter requires it to match every release-commit blob, rejects unresolved
LFS pointers/submodules/symlinks, and exports raw Git blobs so export-ignore
attributes cannot drop build inputs. The ZIP has one
`character-rotation-<version>-source/` directory, with no Git metadata or binaries.
Update this inventory when adding/removing maintained inputs.

Extract that actual ZIP into a new clean directory and run the four normal
preset commands there. Use only its source and the pinned public SDK restore.
Then verify the new DLL without invoking its plugin-load callback:

```text
python tools/verify_binary.py --dll <build>/d2rl-character-rotation.dll --config config/character-rotation.toml --version <version> --output <external-directory>/binary-verification.json
```

This checks x64, exports, ABI and embedded defaults, loader metadata, Windows
file/product versions, author and absence of debug flags/runtime imports. Also
confirm Release in CMakeCache.txt and the compiler command line. It loads only
this DLL into its own process for constant metadata; it never starts the loader
or game.

Record an external verification JSON with `clean_source_build`, `public_tests`,
`binary_metadata` and `runtime_inventory` objects, each having `status: passed`
only after its checks succeed. Include actual commands, test counts, optional
capture status and `game_test` status/limitations. Use public text without local
paths; retain detailed logs privately. The release manifest helper rechecks both
archive inventories and every packaged byte against this extracted source/build:

```text
python tools/release_manifest.py --build <build> --source-zip <source-zip> --commit <full-release-commit> --verification <verification-json> --output <external-release-directory>
```

Publish its five files: the runtime ZIP, source ZIP, identical loose DLL,
`release-manifest.json` and `SHA256SUMS.txt`. The manifest records actual toolchain,
SDK version/revision/ABI, final commit/tag, artifact sizes/hashes and verification.
SHA256SUMS covers every other asset including the manifest; the checksum index
is not self-hashed. Confirm all uploaded asset hashes match. A clean rebuild
does not by itself establish byte-for-byte reproducibility.
