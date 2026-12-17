# Hook Inventory — Character Rotation

## Plugin metadata

| Field | Value |
|---|---|
| Plugin name | Character Rotation |
| Plugin ID | character-rotation |
| Release version | 1.0.1 |
| Inventory updated | 2026-12-17 |
| Source revision | Release 1.0.1 runtime source SHA-256 c8ff3628996146d730d0919b0da82db58e2deb617367804fef08166fcc92a565 |
| D2R build(s) audited | D2R 3.4.95032 / D2RLoader 1.4.1 retained code capture; native rotation confirmed by the user on 2026-12-17 |
| D2RLoader SDK / Plugin ABI | SDK 0.5.0 / ABI 5 |
| Audit status | Complete |

## Scope and method

Inspected the complete original plugin source, configuration, resource/build
files and tests. Reviewed retained native selector/transform/base-widget code
and the relevant Offline Character Order and Gear Dye Preview sources read-only.
Searched the workspace conflict index for the candidate sites/ID. Nine startup
instruction witnesses gate the single inline interception. SDK widget, gameplay
and UI-message callbacks are ordinary service use. Memory and key-state queries
are ordinary Win32 API calls.

## Hook sites

| Site ID | Type | Target | Address / identifier | Operation | Guard / validation | Source reference | Notes |
|---|---|---|---|---|---|---|---|
| H-01 | Inline | HDCharacterSelectorWidget native update | RVA 0x627D90 | SDK InstallInlineHook forwards once with a temporary selected-Player angle and transform-dirty flag | Nine expected-byte spans; exact Player name/vtable, ready model, valid flags/angle/writable fields, visible ancestors, SDK selector/modal visibility, foreground/UI thread and gameplay gates | src/plugin.cpp — D2RLoaderLoadPlugin / Update; src/native_profile.h | Temporary values in 0xD4C and 0xE4C are restored after the call; nested native animation changes are retained. No vtable/shared-slot replacement. |
| H-02 | Win32 input-message | Left/Right selector keys, thread-scoped WH_KEYBOARD | N/A | SetWindowsHookExW intercepts bare Left/Right press/repeat and owned release on the selector UI thread | H-01 admission; SelectorActive, exact Player/ancestor checks; modifiers pass through; physical held-state validation; CallNextHookEx for unowned events | src/plugin.cpp — StartKeyboard / Keyboard / StopKeyboard | Removed on unsupported selector updates, gameplay, observed UI departure and unload. |

## Known collision overlaps

| Other plugin | Shared target | Relationship | Evidence / notes |
|---|---|---|---|
| Offline Character Order | UI-thread WH_KEYBOARD | Possible shared input channel; distinct keys and native entry | Its source uses Ctrl+W/S and native RVA 0x61FDF0. Both pass unowned keys through CallNextHookEx. No exact native-site overlap. |
| Webbrowser In-Game | UI-thread WH_KEYBOARD | Possible shared input channel; distinct screen/key gate | Its BrowserKeyboardHookProc owns Escape while its browser panel is active and calls CallNextHookEx for other input. |

## Audit notes

Complete source-site audit; native rotation was confirmed working by the user.
Release review: H-01 and H-02, their spans and all nine instruction witnesses
are unchanged from the confirmed testing.1 build. No additional hook or native
access was added. Version 1.0.1 uses CMake and SDK configuration-resource generation. H-01,
H-02 and all nine native witnesses are verified unchanged from 1.0.0. Shared OS
input channels do not establish compatibility. The loader's existing selector
wrapper/vtable and the native transform entry are not changed. Gear Dye Preview's
eight color CALL replacements do not overlap this plugin's one native entry or
the nine instruction witnesses. Binary-only/unavailable plugins remain unknown.
No save, model asset, game-data, or other plugin configuration changes are made.
