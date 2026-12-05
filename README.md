# AapeachEdit

AapeachEdit is an unofficial, open-source fork of [HJfod's BetterEdit](https://github.com/HJfod/BetterEdit) for the Geometry Dash level editor. Aapeach maintains the port. The project's history includes BetterEdit and the [2.2091 community port](https://github.com/Wongmetu/BetterEdit-Fork-2.2091).

| Geometry Dash | Geode SDK | Platforms |
| --- | --- | --- |
| 2.2091 | 6.1.0 | Windows x64, Android ARMv7 and ARM64 |

The Edit tab provides two movement pages, with `1/60`, `1/15`, `1`, and `5` block steps on page two. The fork retains the View tab, color and font tools, scale and rotate tools, quick save, autosave, and level backups.

## Installation

Install Geode for Geometry Dash 2.2091 and disable BetterEdit in Geode before enabling AapeachEdit. The two mods hook many of the same editor controls. Place `aapeach.aapeachedit.geode` in Geode's mods directory and restart Geometry Dash. The combined package supports all three architectures listed above.

Install the following dependencies for Geometry Dash 2.2091.

| API | Tested build version | Source |
| --- | --- | --- |
| NodeIDs | 1.24.1 | [Geode Index](https://geode-sdk.org/mods/geode.node-ids) |
| Editor Level ID API | 2.1.0 | [Geode Index](https://geode-sdk.org/mods/cvolton.level-id-api) |
| Editor Tab API | 3.0.0-beta.9 | [Geode Index](https://geode-sdk.org/mods/alphalaneous.editortab_api) |
| GMD API | 1.6.0 | [Original project](https://github.com/HJfod/GMD-API) |

The GMD API build listed on the Index when this beta was prepared targets Geometry Dash 2.2081. For 2.2091 you need a compatible GMD API 1.6.0 build. The GitHub build workflow compiles a pinned community port for dependency checks. AapeachEdit's release archive contains the editor mod itself. [Build instructions](BUILD.md) explain how to provide an API package from an authorized source or build the dependency for your own use.

Geode stores AapeachEdit settings and recovery files under the new mod ID. Existing BetterEdit preferences and unflushed recovery files stay in their original directory. Finish and save edits in BetterEdit before switching. Both projects use the existing `betteredit-level-backups` directory for explicit level backups.

## Credits and license

- Original BetterEdit creator: HJfod
- AapeachEdit port and maintenance: Aapeach
- Geometry Dash 2.2091 community port: wongmetu and contributors
- Original in-game credits: ninXout, TheSillyDoggo, Fleym, CattoDev, Mat, and Alphalaneous. The preserved [Git history](https://github.com/asd6974511-dotcom/AapeachEdit/commits/) carries contributors' original authorship.

AapeachEdit continues the GNU Lesser General Public License v3.0. See [LICENSE](LICENSE), [COPYING](COPYING), [license notices](NOTICE.md), and [dated modifications](MODIFICATIONS.md). Build a matching version from its Git tag or corresponding source archive using [BUILD.md](BUILD.md).

Use [GitHub Issues](https://github.com/asd6974511-dotcom/AapeachEdit/issues) for reports about this fork. Omit credentials, account details, and personal paths from logs.
