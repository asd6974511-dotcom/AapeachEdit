# v1.0.0-beta.11

- Fixed a crash when opening the editor with Tinker's improved layer controls enabled. AapeachEdit now leaves the lock and next free layer buttons to Tinker and keeps the layer list and layer names.
- Fixed possible crashes when leaving the editor right as an auto-save or the changelog popup was about to happen.

# v1.0.0-beta.10

- Scripts can now change an object's size, color channels, HSV, Z layer and Z order, and its No Glow, Don't Fade, Don't Enter and No Effects options. They can also change the level's color channels, including blending.
- Scripts can now run for up to 10 minutes without a break, and can wait for the next frame with <cj>await nextFrame()</c> to keep the editor responsive.
- Scripts can now create objects from a level object string with <cj>editor.createObjectsFromString()</c>, so they can place triggers with their settings.

# v1.0.0-beta.9

- Scripts can now be deleted from the Run Script popup with the trash button. Your own scripts are deleted from the scripts folder; the scripts that come with AapeachEdit are only removed from the list, and the Restore button brings them back.

# v1.0.0-beta.8

- Added scripting, which BetterEdit planned but never finished. Turn on <cy>Run Script Button</c> in the mod settings to get a script button in the editor toolbar. Scripts are small JavaScript files that can create, move, rotate, select, delete and group objects, and ask for values in a popup.
- Comes with four scripts: Create Circle, Number Groups, Random Rotation and Deselect Random. Put your own <cj>.js</c> scripts in the scripts folder; the folder button in the Run Script popup opens it.
- A script that runs for over 10 seconds without a break is stopped, so a mistake can't freeze the game. Scripts are also stopped when you leave the editor.

# v1.0.0-beta.7

- Layer 0 can now be locked from the layer list. Before, it had no lock button, and most levels keep their objects on layer 0.
- A layer locked from the layer list can now be edited while you are on that layer. Its objects still cannot be selected from other layers or from All. This lock is now separate from GD's own layer locking, and works whether that setting is on or off.

# v1.0.0-beta.6

- Added a layer list. Tap the green list button at the left end of the layer row to see every layer that has objects, with its name and object count. The current layer is highlighted. Tap a layer to go to it. Use the search box to find a layer by number or name.
- Added hiding and locking layers from the layer list. Tap the eye on a layer to hide it: its objects are not drawn and cannot be selected, so you can reach the objects under them. Tap the lock to stop a layer's objects from being selected. Hidden layers only affect the editor, and they are shown again when you playtest or close the editor. Locking works even when layer locking is turned off in the editor settings.

# v1.0.0-beta.5

- Fixed layer names being covered by the editor buttons below the layer row. The layer row is now slightly smaller and sits a little higher, and the name text is larger.

# v1.0.0-beta.4

- Added layer names. Tap the text under the layer number to name the current layer, such as "Background" or "Decor". Names are saved per level and kept after restarting the game. Clear a name with the Clear button in the rename popup.

# v1.0.0-beta.3

- Fixed the layer row collapsing after hiding and showing the editor UI or switching editor tabs. The arrows no longer cover the layer number.
- Made the layer number input smaller so the layer row is more compact.

# v1.0.0-beta.2

- Fixed the lock layer and Next Free layer buttons floating above the layer controls. They now sit on the layer row like in BetterEdit.
- Restored the BetterEdit movement panel order, arrow sprites, and labels: page one shows the Small, 1 block, Big, and Tiny steps without labels, and page two shows `1/2`, `1/4`, `1/8`, and `Pixel`.

# v1.0.0-beta.1

- Introduced AapeachEdit as an unofficial fork of HJfod's BetterEdit for Geometry Dash 2.2091 and Geode 6.1.0.
- Ported the Edit and View controls to the Editor Tab API. Kept the BetterEdit movement panel on its Edit tab to avoid overlapping vanilla UI.
- Edit movement page two shows blocks as `1/60`, `1/15`, `1`, and `5`.
- Included the 2.2091 compatibility fixes for the pause UI, scale and rotate controls, Next Free group offsets, and level recovery.
- Added separate Geode settings and recovery storage and made optional legacy supporter sync opt-in.

See [UPSTREAM-CHANGELOG.md](UPSTREAM-CHANGELOG.md) for the changes inherited from BetterEdit and the 2.2091 community port.
