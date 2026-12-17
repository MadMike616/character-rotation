# User-run qualification

Native rotation was confirmed working on 2026-12-17. For a new installation
or compatibility check, start your mod through D2RLoader and check the
following behavior.

1. Select an existing character. Hold Right Arrow for about four seconds: the
   character should turn through a complete circle. Release: turning should
   stop. Hold Left: it should turn the other way. Both arrows should cancel.
2. Confirm equipment, dye colors, animation, model position and scale remain
   correct while turning. Switch between two characters, including different
   classes, and repeat. Check existing sorting/custom ordering still works.
3. Open difficulty, rename and delete dialogs without confirming any action.
   Arrows should keep their normal dialog/text behavior. Cancel each dialog.
   Check character creation without creating a character, then return to the
   existing-character list and test rotation again.
4. Alt-tab away and back. Turning should stop while unfocused. Check Ctrl/Alt/
   Shift arrow combinations retain normal behavior. Press and release both
   arrows repeatedly and confirm no stuck turning.
5. Enter a game, use arrow keys normally, then Save and Exit. Rotation should
   work again at character selection. Restart D2RLoader and repeat once.
6. Confirm only the plugin's documented TOML was created. Saves should change
   only through ordinary game actions. The plugin does not write saves,
   game-data files, other configurations or runtime/user records.

Report whether Left/Right rotation works and its direction. If nothing happens,
provide the `character-rotation.log` and the corresponding loader log from the
mod's `d2rloader/logs` folder. A short clip is useful for model motion;
a screenshot can establish menu/model placement but cannot prove rotation.
