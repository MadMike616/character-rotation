# Native model rotation contract

Original maintained source: Character Rotation Plugin. Author: MadMike.
Release: 1.0.2. Audited instructions: D2R 3.4.95032 / D2RLoader 1.4.1.

One SDK inline hook wraps the native HDCharacterSelectorWidget update entry at
RVA `0x627D90`. It forwards the original once, preserving its return value.
The loader's selector wrapper is left intact. No CharacterSelectPanel event
hook, model-transform entry detour, vtable replacement or shared-slot patch is
installed. Offline Character Order's `0x61FDF0` site is untouched.

The admitted widget must have vtable `exeBase + 0x1D45608` and the exact six-byte
native name `Player`, stored through the widget string at offsets `0x08/0x10`.
It must have a ready state of 3 at `0xE94`, a model handle in 0..64 at `0xE50`,
boolean visible/transform-dirty flags and a finite native angle. Its complete
parent chain (bounded to 32 entries) must be visible. The native base constructor
and visibility setter witness offsets `0x30` and `0x51`. Writable memory is
checked before modifying the angle and dirty flag.

SDK WidgetService confirms a visible CharacterSelectPanel and excludes the
known creation, difficulty, delete, rename, convert, options and message panels.
Lookup, state or handle-release errors fail closed. Every successful lookup
handle is released in the same callback. The process must own the foreground
window on the selector's UI thread. Gameplay lifecycle events disable input.
No Online/Offline mode selector or separate D2R.exe process is assumed.

The native update loads angle `0xD4C`, position `0xD40` and scale `0xD50` and
calls `0x679E30` at `0x627FBC` when dirty flag `0xE4C` is set. Its transform
implementation converts degrees to a half-angle using pi / 180 * 0.5, creates
the Y-axis quaternion, and updates the normal native transform/history matrices.

While forwarding the selected Player update, the plugin temporarily adds its
bounded angle to `0xD4C` and marks `0xE4C` dirty when needed. It restores both
fields immediately afterward if they still contain the injected values. If a
nested native animation changed either field, its new value is retained.
Position, scale, appearance, equipment and all
other widget bytes are untouched. Leaving the supported selector restores a
native transform on the next ready Player update. Recreated model handles,
time discontinuities and pauses over 250 ms reset the temporary angle. Each
step is capped at 50 ms to avoid a large jump after a delayed frame.

A thread-scoped `WH_KEYBOARD` hook consumes bare Left/Right press/repeat/release
only for the validated selector. It preserves CallNextHookEx for other input.
Held input is checked against physical key state each frame. It is removed on
unsupported/hidden selector updates, game join, observed UI departure or unload.
SDK UI-message callbacks observe changes and never consume game messages.
The parent/name/type checks exclude the class models on character creation.

Nine expected-byte spans cover the update entry/state, native angle producer,
transform call context, native quaternion/transform store and base-widget layout.
All nine spans are verified before the inline hook is installed. There is no
explicit game version gate. An existing patch to one of these spans refuses
admission; the plugin does not overwrite an unknown hook.

Capture SHA-256:
`7A7A887EB7F49D0731030A94963D27D6A8DA2043232EFEB9E584866CD7CE53BA`.
The capture is retained development evidence and is not
distributed with this plugin.

Headless tests run the production load, update, keyboard and lifecycle callbacks
against mocked SDK/window services and private native-layout widget buffers.
The public regression mocks native admission; the optional capture mode compares
all nine guards with the retained capture. Both exercise held and opposite keys,
reset/transition/focus/error paths, exact forwarding, widget-byte preservation,
handle cleanup and no configuration writes. Neither independently establishes
visible native behavior. On 2026-12-17 the user confirmed that native rotation
works perfectly. Broader individual matrix checks were not separately enumerated.
Version 1.0.2 changes build/release packaging, version metadata and documentation.
Runtime logic, all nine native witnesses and both hook sites are unchanged.
