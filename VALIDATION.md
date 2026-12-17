# Validation — 1.0.0

Verified 2026-12-17. Author: MadMike. Original maintained source: this folder.

- MSVC x64 Release build passes with C++20, `/O2 /MT /DNDEBUG /W4 /WX`.
- Windows FileVersion and ProductVersion are `1.0.0`; Author and
  CompanyName are MadMike; Windows debug flag is clear.
- The exported loader metadata reports `character-rotation`, Character Rotation,
  version `1.0.0`, author MadMike and ABI 5. All reserved fields are zero.
- The only three DLL exports are the standard metadata/load/unload entry points.
  Resource 1001 is ABI 5; resource 1002 exactly matches the source TOML, including
  `[iht].exclude = false`.
- 10,082 headless assertions pass against production callbacks and the retained
  native code capture. They cover key holding, opposite keys, modifiers, native
  field preservation (including nested animation changes), dialogs/focus,
  parent visibility, game transitions, service/hook/byte-check failures,
  configuration validation, bounded rotation and widget handle cleanup.
- Installed DLL and owned documents are compared with the source/build by
  SHA-256. Active configuration and the corresponding IHT mirror are identical.
  Existing changed installed files are backed up before replacement.
- The installable ZIP includes the Release DLL, documentation and licenses;
  generated TOML defaults are excluded.

Headless tests use private buffers and mocked window/SDK services. The verifier
loads only this DLL in its own process to read constant metadata, without
calling its plugin-load function. Neither the game nor D2RLoader was launched.
No saves, game-data files or other plugin settings were changed.

On 2026-12-17, the user confirmed that the tested candidate works perfectly.
The loader/plugin logs independently confirm its successful load. This release
retains that runtime behavior and all nine native witnesses; only metadata and
documentation changed. Individual checks in the broader matrix were not
separately reported.

Optimization review found no worthwhile runtime changes for this small plugin.
No diagnostic traces are present in the shipping source/binary. Intended startup
and actionable error messages are retained.
