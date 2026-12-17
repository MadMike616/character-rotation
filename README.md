# Character Rotation

Turn your character model with **Left Arrow** and **Right Arrow** on the
character selection screen. Hold either key to rotate, then release it to
keep the viewing angle. Holding both keys stops rotation.

**Version 1.0.1 · By MadMike · MIT License**

The default speed is 90 degrees per second, so a full turn takes four seconds.
Rotation is temporary and resets when the selector model is recreated or you
leave character selection. Character creation and gameplay keep their normal
controls. Ctrl, Alt and Shift combinations pass through, and rotation pauses
while a supported dialog is open or the game window is unfocused.

## Download and install

Download the DLL or installation ZIP from
[GitHub Releases](https://github.com/MadMike616/character-rotation/releases).
With D2RLoader and the game closed, place `d2rl-character-rotation.dll` in:

```text
<game>/mods/<mod>/d2rloader/plugins/
```

The ZIP contains this folder structure and can be extracted into the selected
mod folder. Start the mod through D2RLoader. Do not install a second copy of
the DLL in another plugin folder for the same mod.

Requires Windows x64 and D2RLoader with **SDK 0.5.0 / ABI 5** widget, gameplay
lifecycle and shared UI-message services. Tested with **D2R 3.4.95032 and
D2RLoader 1.4.1**; native character rotation was confirmed working in game.
Instruction and widget checks control compatibility. An unrecognized layout
is left unchanged and reported in `character-rotation.log`.

## Configuration

Defaults are embedded in the DLL. D2RLoader creates
`d2rloader/config/character-rotation.toml`:

```toml
[character-rotation]
enabled = true
degrees_per_second = 90.0

[iht]
exclude = false
```

`degrees_per_second` accepts 15 through 360. Restart D2RLoader after changing
settings. `[iht].exclude` controls configuration-editor visibility and accepts
either boolean value; use `enabled` to enable or disable rotation.

The plugin reads configuration without rewriting it. It does not change saves,
game-data files, equipment, character order, or another plugin's settings.
To uninstall, close D2RLoader and remove its DLL. Its configuration can also be
removed if no longer wanted.

## Compatibility and validation

The plugin uses the game's model transform and animation path. It does not
replace model assets or change position/scale. The release preserves the
runtime behavior of the in-game-tested candidate. Version 1.0.1 uses the
standard CMake source build and SDK configuration-resource pipeline.

10,082 headless assertions cover production load/update/input callbacks,
configuration, field preservation, key holding, focus/dialog/game transitions,
native guards and failure paths. See [VALIDATION.md](VALIDATION.md) and
[TESTING.md](TESTING.md) for the scope of verification. Hook sites and known
shared input channels are documented in [HOOK_INVENTORY.md](HOOK_INVENTORY.md).

## Building

Use CMake 3.29 or newer and an x64 Visual Studio Native Tools Command Prompt.
The project fetches the pinned official
[PluginSDK 0.5.0](https://github.com/D2RLoader/PluginSDK) (ABI 5). With Ninja
available in that prompt, build outside the source folder:

```text
cmake -S . -B ../build-character-rotation -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build ../build-character-rotation
```

For a Visual Studio generator, use the same source/build directories and
`cmake --build ../build-character-rotation --config Release`. Create the
installation ZIP with the CMake `package` target in the Release build directory.
The package contains the DLL, documentation and licenses; defaults are embedded
and no separate generated TOML is installed.

The build uses C++20, `/O2 /MT /DNDEBUG /W4 /WX` and `user32.lib`. The SDK
snapshot used for this release is official commit
`8d6bf3633554800f0f870d9ae84fc1935ce223a3`.
Generated native guards are checked in, so normal builds do not need a capture.
The optional generator and headless tests use a retained audited code capture,
which is not distributed. See [NATIVE_CONTRACT.md](NATIVE_CONTRACT.md).

The optional regression is enabled with `CHARACTER_ROTATION_BUILD_TESTS=ON`
and `CHARACTER_ROTATION_NATIVE_CAPTURE=<audited-text-capture>`. Build and run
it with `ctest --test-dir <build-directory> --output-on-failure`.

## Attribution

If you redistribute this plugin or a modified version, credit to **MadMike** in
your README or release description is appreciated. This credit is optional under
the MIT License and is not an additional license condition. MIT's copyright and
license notice requirements still apply.
