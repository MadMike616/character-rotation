# Validation — 1.0.2

Author: MadMike. Original maintained source: this folder. The release manifest
records the full final commit, actual toolchain, artifact hashes and results.
See BUILD.md for maintained commands and optional inputs.

The release workflow verifies a Release build from the actual source ZIP,
extracted into a clean directory without project Git metadata. Only the public,
exactly pinned SDK is restored. CTest runs 10,082 public assertions against
production callbacks and mocked services. Optional private-capture testing is
reported separately and checks the nine retained native instruction spans.

Binary verification checks Windows x64, FileVersion/ProductVersion 1.0.2,
MadMike author/company, clear debug flag, loader ID/version/ABI, reserved fields,
exactly three loader exports, no Debug runtime imports, ABI resource 1001 and
config resource 1002 matching the source template. Archive verification compares
the complete declared inventory and every packaged byte with verified outputs.
SHA256SUMS includes every published payload and the release manifest.

No game or D2RLoader is launched by these checks. On 2026-12-17 the user confirmed
that the original tested candidate works perfectly. Runtime logic, two hook sites
and all nine witnesses remain unchanged; only the generated version reference
changes in production C++/resources. A new 1.0.2 game session and individual
checks in the broader matrix have not been separately reported. TESTING.md gives
the user-run procedure.

Optimization review found no worthwhile runtime changes. Unused C++ module
scanning remains disabled. No temporary diagnostic traces ship; intended startup
and actionable failure messages remain.

Installed changed files are backed up before synchronization. Configuration and
user data are preserved, including active IHT exclusion choices and user-deleted
IHT copies. Embedded defaults retain exclude=false. No saves, game-data files or
other plugin settings are part of this update. No batch build helper is included
in source or runtime packages.
