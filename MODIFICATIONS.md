# Dated modifications

On 2026-12-05, Aapeach modified this distribution from the [Wongmetu 2.2091 port](https://github.com/Wongmetu/BetterEdit-Fork-2.2091/tree/8ac4ecaf1645c9a3ccfb1bb60ba0302922478ab9), based on the [original BetterEdit source](https://github.com/HJfod/BetterEdit/tree/9035dc03d53e70a79bfcd5afd35156b7ebc8bfe4). The retained histories identify earlier changes and their authors.

| Changed files | Changes dated 2026-12-05 |
| --- | --- |
| `CMakeLists.txt`, `mod.json` | Retargeted the manifest, dependency versions, platform selection, and local build settings. Removed absolute source paths from Clang diagnostics embedded in binaries. Declared the conflict with BetterEdit. |
| `src/features/MoveMenu.cpp`, `src/features/ViewTab/ViewTab.cpp`, `src/features/BackToContentButton.cpp` | Adapted to the Editor Tab API and current node tree. Kept movement controls and View toggles in their own tabs and paginated movement. |
| `src/features/ImprovedScaleAndRotate.cpp`, `src/features/NextFreeOffset.cpp`, `src/features/Keybinds.cpp` | Updated bindings and node lookups for the current editor. |
| `src/features/backups/QuickSave.cpp` | Updated save hooks and crash recovery precedence. New recovery files follow the new mod ID. |
| `src/features/about/AboutBEButton.cpp`, `AboutBEPopup.cpp`, `ChangelogPopup.cpp`, and `src/utils/UIDiagnostics.hpp` | Updated branding and issue links, kept attribution, and added opt-in runtime diagnostics for the port. |
| `src/features/supporters/ActivateLicensePopup.cpp`, `MySupportPopup.cpp`, `Pro.cpp`, `Pro.hpp`, `SupportersPopup.cpp`, `UpdateUserCache.cpp`, and `src/server/Server.cpp` | Updated builds for the current SDK. Separated the license path and made legacy background sync opt-in. |
| `logo.png`, `resources/ae-button.png`, `resources/be-button.png` | Replaced the original logo and pause-button sprite with PNGs made from the supplied profile image. |
| `README.md`, `about.md`, `changelog.md`, `UPSTREAM-CHANGELOG.md`, `COPYING`, `NOTICE.md`, `BUILD.md`, `MODIFICATIONS.md`, `patches/` | Documented distribution, license terms, build inputs, and credits. Preserved the previous changelog as a separate document. |
| `.github/`, `.gitignore`, `scripts/`, `BetterEdit-file-yang-diedit.zip` | Replaced the upstream CI and issue forms, removed the upstream funding shortcut and redundant source ZIP from the release tree, and added packaging scripts. |

| Changed files | Changes dated 2026-12-06 |
| --- | --- |
| `src/features/LayerNames.hpp`, `src/features/LayerNames.cpp`, `src/features/TypeInZLayer.cpp` | Added layer names: a name under the layer number on the layer row, a rename popup, and per-level storage in the mod's saved values. |
| `src/features/about/AboutBEButton.cpp` | Extended the opt-in layer row diagnostics to cover layer names. |
| `src/features/LayerList.hpp`, `src/features/LayerList.cpp`, `src/features/TypeInZLayer.cpp` | Added a layer list popup, opened by a list button on the layer row, with object counts per layer and search by number or name. |
| `src/features/about/AboutBEButton.cpp` | Extended the opt-in layer row diagnostics to cover the layer list button and popup. |
| `src/features/LayerVisibility.hpp`, `src/features/LayerVisibility.cpp`, `src/features/LayerList.hpp`, `src/features/LayerList.cpp`, `src/features/TypeInZLayer.cpp` | Added hiding and locking layers from the layer list popup. Hidden layers are editor-only and skipped by taps, swipes and select all; locks are editor-only, separate from GD's layer locking, and do not apply on the locked layer itself. |
| `src/features/about/AboutBEButton.cpp` | Extended the opt-in layer row diagnostics to cover hiding, locking and selecting overlapping objects. |
| `src/features/scripting/`, `js-scripts/`, `CMakeLists.txt`, `mod.json` | Brought back BetterEdit's unfinished scripting from `src/scrapped-features/scripting`. Updated it for the current SDK, added a real input popup, a 10 minute time limit, object scale, color channels, HSV, Z layer and order and object options, level color channels with blending, creating objects from a level object string, `nextFrame()`, absolute object positions, layers, groups, deleting and selecting, fixed reference leaks and property lookups in the QuickJS wrapper, fixed the Run Script popup layout, and added example scripts. |
| `src/features/about/AboutBEButton.cpp` | Added opt-in diagnostics for scripting. |
