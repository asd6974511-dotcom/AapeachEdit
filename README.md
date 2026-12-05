# AapeachEdit

[![Build AapeachEdit](https://github.com/asd6974511-dotcom/AapeachEdit/actions/workflows/build.yml/badge.svg)](https://github.com/asd6974511-dotcom/AapeachEdit/actions/workflows/build.yml)

An unofficial fork of [BetterEdit](https://github.com/HJfod/BetterEdit) by HJfod, updated for **Geometry Dash 2.2091** and **Geode 6.1.0**. It builds on the [2.2091 community port](https://github.com/Wongmetu/BetterEdit-Fork-2.2091) and is maintained by Aapeach.

| Geometry Dash | Geode | Platforms |
| --- | --- | --- |
| 2.2091 | 6.1.0 | Windows x64, Android 32-bit and 64-bit |

## Features

- Two-page movement controls with precise block steps.
- A View tab for editor display controls.
- Color, font, scale, rotate, grid, and Group ID tools.
- A typeable layer number with lock and Next Free layer buttons.
- Quick save, autosave, and level backups.
- Editor keybinds and mobile pinch-to-zoom.

## Install

1. Download `aapeach.aapeachedit.geode` from [Releases](https://github.com/asd6974511-dotcom/AapeachEdit/releases). The same file works on Windows and Android.
2. Disable BetterEdit in Geode. Both mods change the same editor controls and cannot run together.
3. Install the dependencies below.
4. Put the file in Geode's `mods` folder and restart Geometry Dash.

| Dependency | Version |
| --- | --- |
| [NodeIDs](https://geode-sdk.org/mods/geode.node-ids) | 1.24.1 |
| [Level ID API](https://geode-sdk.org/mods/cvolton.level-id-api) | 2.1.0 |
| [Editor Tab API](https://geode-sdk.org/mods/alphalaneous.editortab_api) | 3.0.0-beta.9 |
| [GMD API](https://github.com/HJfod/GMD-API) | 1.6.0 |

The GMD API on the Geode Index still targets 2.2081, so you need a 1.6.0 build that supports 2.2091. [BUILD.md](BUILD.md) explains how to build one.

Settings and recovery files are stored under AapeachEdit's own mod ID. BetterEdit's settings are not carried over, so save your work in BetterEdit before you switch. Level backups stay in the shared `betteredit-level-backups` folder.

## Building

See [BUILD.md](BUILD.md). GitHub Actions builds all three platforms on every push.

## Credits

- **HJfod**: creator of BetterEdit
- **Aapeach**: AapeachEdit port and maintenance
- **wongmetu** and contributors: Geometry Dash 2.2091 community port
- **ninXout, TheSillyDoggo, Fleym, CattoDev, Mat, and Alphalaneous**: original BetterEdit contributors

The [Git history](https://github.com/asd6974511-dotcom/AapeachEdit/commits/) keeps every contributor's original authorship.

## License

AapeachEdit is licensed under the GNU LGPL v3.0, like BetterEdit. See [LICENSE](LICENSE), [COPYING](COPYING), [NOTICE.md](NOTICE.md), and [MODIFICATIONS.md](MODIFICATIONS.md).

## Bug reports

Report bugs in [Issues](https://github.com/asd6974511-dotcom/AapeachEdit/issues). Remove account details and personal file paths from any logs you attach.
