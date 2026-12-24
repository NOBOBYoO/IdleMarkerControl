<p align="center">
  <img src="art/IdleMarkerControl.png" alt="Idle Marker Control" width="420">
</p>

<p align="center">
  <strong>Choose which idle markers your settlers use.</strong>
</p>

<p align="center">
  <a href="https://www.nexusmods.com/fallout4/mods/109458">Nexus Mods</a> ·
  <a href="https://github.com/NOBOBYoO/IdleMarkerControl/releases/latest">Latest release</a> ·
  <a href="CHANGELOG.md">Changelog</a> ·
  <a href="#building-from-source">Building from source</a>
</p>

# Idle Marker Control

Idle markers are the spots where settlers lean on a wall, smoke, hammer or sit on the ground. The game keeps them invisible and offers no way to change them. A settler who hammers at thin air or leans on a wall that was scrapped long ago is using one.

Idle Marker Control is an F4SE plugin for Fallout 4 that shows each of these markers in workshop mode as a hologram of its pose. Walk up to one and press a key to turn it off, and settlers stop using it. Press the key again to turn it back on.

It is non-intrusive:

- No plugin (.esp), no scripts.
- Markers are turned on and off with the game's own enable/disable on the existing marker references. No objects are moved, deleted, or permanently added; the only change saved is whether each marker is on or off.
- Precombines and previs are not touched.
- Holograms are temporary display objects that exist only in workshop mode and are removed when you leave it.

## Features

### Holograms

- Every supported marker shows the pose settlers take there, at life size, on its spot and facing the right way.
- **Green** means the marker is on, **red** means it is off.
- Holograms have no collision. They never get in the way of building or walking.
- Tap **H** to hide or show all of them. The state is remembered between sessions, or each game can start with them shown or hidden.
- Markers that are off can stay visible in red or be hidden as well.

### Turning markers on and off

- Walk up to a hologram, look at it and press **Interact** (**E** by default; the prompt follows your binding).
- The marker closest to the middle of the screen is selected. A label over it shows its name, whether it is on or off, and the key to press.
- How close you need to stand can be set from about 1 to 15 meters.
- **E** is left to the game while another menu that takes input is open (message boxes, scrap confirmation, Pip-Boy, terminals, crafting) and while the holograms are hidden. HUD overlays from other mods don't count.

### Only this settlement

Markers are shown for the settlement's build area and about 15 meters around it, which is where settlers wander. Markers of neighboring places are neither shown nor counted.

### Supported markers

129 marker types of the base game and its DLCs, with 107 different holograms:

| Group | What settlers do there |
| --- | --- |
| Resting | Leaning, sitting, sitting on the ground, kneeling, praying, smoking, reading the paper, warming hands, listening to the radio, looking up, military pose, push-ups, primping, using a Pip-Boy, couples |
| Food, drinks and chems | Drinking coffee or soda, chugging a drink, eating noodles, using Jet, Psycho or a syringe, preparing a needle, the pick-me-up station |
| Work | Hammering, wrench work, welding, laser cutting, screwdriver work, sweeping, painting, digging, washing dishes, using a sink, clipboards, consoles and scanners, mortars, butchering, tending the bar, preparing a rifle, cleaning or playing with a knife |
| Outdoors | Hoeing, weeding, gathering berries, feeding fish |
| Looking around | Examining, examining in power armor, searching, searching a box or a car, studying a map, shopping, picking a lock, kicking a door or a safe |
| People | Guard posts, ushers, soap box speeches, refugees, the wounded and those who tend to them |
| Animals and robots | Cats drinking, sitting and sunning, Dogmeat jumping, resting and sniffing, Mr Handy gardening, trimming hedges, welding and doing maintenance |

### Corner label

A small label in workshop mode says whether the holograms are shown or hidden and which key changes that. It can be moved, resized or turned off.

### Settings panel

Hold **H** for one second, in or out of workshop mode. The panel is part of the mod and drawn over the game with [RmlUi](https://github.com/mikke89/RmlUi). Changes apply immediately and are saved to `IdleMarkerControl.ini`.

- **Settlement**: its name, how many of its markers are on and off, and a button to hide or show the holograms.
- **Holograms**: what they do when a game starts (as you left them, shown or hidden), whether markers that are off stay visible, and how close you need to stand.
- **Shortcut key**: change the key and its hold time, and choose whether it opens the panel outside workshop mode. Keys the game or Place Everywhere already use are refused or come with a warning.
- **Corner label**: turn it off, drag it to its place on a small preview of your screen, or change its size.
- **Panel size**: 75–200%, for large and 4K screens.
- **Reset to defaults** restores everything in the panel.

Select **Idle Marker Control v2.0.0** in the bottom-left corner for **About**, with credits and third-party licenses. **Changelog** is beside it.

## Requirements

- [Fallout 4 Script Extender (F4SE)](https://f4se.silverlock.org/)
- [Address Library for F4SE Plugins](https://www.nexusmods.com/fallout4/mods/47327)
- Fallout 4 **1.10.163** (Old-Gen), **1.10.984** (Next-Gen), or **1.11.191+** (Anniversary Edition). One DLL covers all three.

## Installation

1. Install F4SE and Address Library for your game version.
2. Download Idle Marker Control from [Nexus Mods](https://www.nexusmods.com/fallout4/mods/109458) or the [latest release](https://github.com/NOBOBYoO/IdleMarkerControl/releases/latest) and install it with Vortex or Mod Organizer 2 (or copy its `Data` folder into the game folder).
3. Launch the game through F4SE and enter workshop mode in a settlement.

**Updating from 1.0.0 or older:** install over the old version. Markers that are off in a save stay off, and an existing `IdleMarkerControl.ini` still works. PrismaUI F4 is no longer used and can be uninstalled if no other mod needs it. After a manual install, these leftovers can be deleted:

- `Data\PrismaUI_F4\views\Interface\IdleMarkerControl`
- `IMCGenericIdle.nif`, `PatrolIdleMarker.nif` and `MarcyPatrolIdleMarker.nif` in `Data\Meshes\IdleMarkerControl`

## Usage

| Action | Where | Result |
| --- | --- | --- |
| Look at a hologram + **Interact** (E) | Workshop mode | Turn that marker on or off |
| Tap **H** | Workshop mode | Hide or show all holograms |
| Hold **H** 1 second | Anywhere (default) | Open the settings panel |
| **Esc** | Settings panel | Go back from About or Changelog, then close the panel |
| Tap **H** / **Close** | Settings panel | Close the panel |

## Settings reference

`Data\F4SE\Plugins\IdleMarkerControl.ini`, section `[IdleMarkerControl]`. Settings marked *ini only* are not in the panel.

| Setting | Default | Meaning |
| --- | --- | --- |
| `FocusRadius` | `150` | How close you need to be to select a marker, in game units (150 is about 2.1 m or 7 ft). |
| `ShowDisabled` | `true` | Keep a red hologram on markers that are off, so they can be turned back on. |
| `OverlayPoseScale` | `1.0` | Size of the holograms. *Ini only.* |
| `OverlayPoseHeight` | `0` | Moves the holograms up or down, in game units. *Ini only.* |
| `iToggleKey` | `0x23` (H) | Shortcut key as a DirectInput scan code (decimal or `0x` hex). `0` = off. |
| `fSettingsHoldSeconds` | `1.0` | Hold time to open the settings panel (0.3–5). |
| `bSettingsAnywhere` | `1` | `1` = the hold also works outside workshop mode. |
| `bRememberHologramState` | `1` | Remember shown / hidden between sessions, saved as `bHologramsVisible`. `0` = each session starts as `bShowOnStart` says. |
| `bShowOnStart` | `1` | Start state when not remembering, and on the first run: shown (`1`) or hidden (`0`). |
| `bShowStatusHud` | `1` | Show the corner label in workshop mode. |
| `fStatusHudX` | `0.842` | Horizontal position of the corner label, as a fraction of the screen width. |
| `fStatusHudY` | `0.080` | Vertical position of its top edge, as a fraction of the screen height (0–0.95). |
| `bStatusHudRightAlign` | `1` | `1` = `fStatusHudX` is where the label ends, `0` = where it starts. The panel sets this by itself. |
| `StatusHudScalePercent` | `100` | Size of the corner label, 75–200 in steps of 5. Without this line it is the same as `UiScalePercent`. |
| `UiScalePercent` | `100` | Size of the settings panel, 75–200 in steps of 5. |
| `sExtraAllowedMenus` | *(empty)* | Comma-separated menu names from other mods that should not block **E**. HUD overlays are already ignored. *Ini only.* |
| `VerboseLogging` | `false` | Extra detail in `IdleMarkerControl.log` (each **E** press, menu checks, scan details). *Ini only.* |

## Known limitations

- Markers that are off are stored in your save. Turn them back on before uninstalling if you want them back.
- Marker types added by other mods are not shown. Base game markers that another mod places in a settlement are.
- Patrol points, workshop jobs (stores and guard posts), creature spots and quest scenes are left out on purpose.
- A hologram shows one pose. Some markers play several animations in the game, and all of Mr Handy's markers share one pose.
- The settings panel needs a mouse and keyboard.

## Troubleshooting

- **No holograms**: check that the game was launched through F4SE, Address Library matches your game version, and the holograms aren't hidden (tap **H**).
- **A marker is missing**: check that it is not on the list of limitations, and that **Show markers that are off** is on.
- **Holding H does nothing**: close other menus and the NODE dashboard first. If the key was changed, the corner label shows the current one. If no labels appear either, the interface could not start; the log says why, and all settings are in `IdleMarkerControl.ini`.
- **E does nothing while another mod's menu is open**: add the menu name to `sExtraAllowedMenus`. With `VerboseLogging=true`, the log names the menu that blocked **E**.
- **Log**: `Documents\My Games\Fallout4\F4SE\IdleMarkerControl.log`. When reporting a problem, include your game version, mod version, this log, `f4se.log`, load order, and steps to reproduce.

## Building from source

### Tools

| Tool | Version | Notes |
| --- | --- | --- |
| Windows | 10 or 11, 64-bit | |
| [Visual Studio](https://visualstudio.microsoft.com/) | 2026 | With the **Desktop development with C++** workload |
| [CMake](https://cmake.org/download/) | 4.3 or newer | In `PATH` |
| [Git](https://git-scm.com/) | Any recent version | In `PATH` |
| [vcpkg](https://github.com/microsoft/vcpkg) | Any recent version | Set `VCPKG_ROOT` to its folder, or pass `-VcpkgRoot` |

Fallout 4 and the Creation Kit are not needed to build.

### Steps

```powershell
git clone https://github.com/NOBOBYoO/IdleMarkerControl.git
cd IdleMarkerControl
.\Build.ps1
```

If PowerShell refuses to run the script, use `powershell -ExecutionPolicy Bypass -File .\Build.ps1`.

The first build takes a few minutes and needs an internet connection. It gets these libraries by itself:

| Library | Version | From |
| --- | --- | --- |
| [CommonLibF4 AV](https://github.com/LucaDotGit/CommonLibF4) | Commit `e337150` | Git, with `cmake/CommonLibF4.patch` for game versions 1.11.221 and 1.11.240 |
| [RmlUi](https://github.com/mikke89/RmlUi) | 6.3 | GitHub |
| [FreeType](https://freetype.org/) | 2.14.1 | GitHub |
| [spdlog](https://github.com/gabime/spdlog) and [fmt](https://github.com/fmtlib/fmt) | Current vcpkg version | vcpkg |

The finished mod is in `build/package/Data`, laid out like the game's `Data` folder. Zip that `Data` folder to get a package for a mod manager. The debug symbols are in `build/RelWithDebInfo/IdleMarkerControl.pdb`.

### Options

| Option | Meaning |
| --- | --- |
| `-GamePath <folder>` | Also copies the mod into this Fallout 4 folder. Takes several folders, separated by commas. An `IdleMarkerControl.ini` that is already there is kept. |
| `-Clean` | Rebuilds everything. |
| `-VcpkgRoot <folder>` | Where vcpkg is, when `VCPKG_ROOT` is not set. |
| `-Generator <name>` | CMake generator. The default is `Visual Studio 18 2026`. |
| `-CMakeArgs <arguments>` | Extra arguments for the CMake configuration. |

### Project layout

| Path | Contents |
| --- | --- |
| `src` | The F4SE plugin: finding markers, placing holograms, input and settings |
| `src/IdleCatalog.cpp` | The list of supported markers: form ID, hologram model, name and DLC file |
| `rml` | The interface: drawing over the game with RmlUi, the panel and the labels |
| `rml/ui` | Layout, styles and pictures of the interface |
| `meshes` | The hologram models |
| `cmake/CommonLibF4.patch` | Support for newer game versions in CommonLibF4 |
| `IdleMarkerControl.ini` | Default settings |
| `Build.ps1` | Builds and packages the mod |
| `LICENSE`, `EXCEPTIONS.md` | The license, its additional permission and what it does not cover |

To support another marker, add a line for it to `kMarkers` in `src/IdleCatalog.cpp` and, if no existing hologram fits, a model to `meshes/IdleMarkerControl`.

## Palette

Used by the interface and artwork:

| Role | Color | Hex |
| --- | --- | --- |
| On / primary | Hologram Green | `#4CFF7A` |
| Accent | Signal Green | `#3DDC84` |
| Off | Red | `#FF4B4B` |
| Keys | Amber | `#FFD27A` |
| Text | Light Grey | `#D6DDD9` |
| Secondary text | Grey | `#8A9490` |

## License

Copyright (c) 2026 NOBODY.

Idle Marker Control is free software under the [GNU General Public License, version 3](LICENSE). You may use, study, change and share it. If you share a modified version, share its source code under the same license and keep the copyright notice. An [additional permission](EXCEPTIONS.md) allows using it with Fallout 4, F4SE and other mods.

Not covered by that license:

- The **hologram models** in `meshes` are derived from Fallout 4 and its Creation Kit. They belong to Bethesda and are included only for use with Fallout 4.
- The **logo and name** of Idle Marker Control. A modified version needs its own.
- The **third-party libraries**, which have their own licenses.

## AI usage disclosure

AI tools are used during development for automation, debugging, image generation, and implementation support. Design decisions, feature direction, review, testing, and release responsibility remain under the author's supervision.

## Support

Support for continued development is welcome on Ko-fi.

<a href='https://ko-fi.com/Z7Z028MXCC' target='_blank'><img height='36' style='border:0px;height:36px;' src='https://storage.ko-fi.com/cdn/kofi3.png?v=6' border='0' alt='Buy Me a Coffee at ko-fi.com' /></a>

## Credits

- [Fallout 4 Script Extender (F4SE)](https://f4se.silverlock.org/) — Ian Patterson, Stephen Abel, and Brendan Borthwick
- [Address Library for F4SE Plugins](https://www.nexusmods.com/fallout4/mods/47327) — meh321
- [CommonLibF4 AV](https://github.com/LucaDotGit/CommonLibF4) — LucaDotGit; based on alandtse's CommonLibF4 NG and Ryan McKenzie's original CommonLibF4
- [RmlUi 6.3](https://github.com/mikke89/RmlUi) — the RmlUi Team and contributors, CodePoint Ltd and Shift Technology Ltd
- [FreeType](https://freetype.org/) — the FreeType Team
- [spdlog](https://github.com/gabime/spdlog) — Gabi Melman and contributors
- [fmt](https://github.com/fmtlib/fmt) — Victor Zverovich and contributors
- [robin_hood](https://github.com/martinus/robin-hood-hashing) — Martin Ankerl
- [itlib](https://github.com/iboB/itlib) — Chobolabs Inc. and Borislav Stanimirov

Idle Marker Control is based in part on the work of the FreeType Team. The third-party notices are on the panel's **About** page and in `Data\F4SE\Plugins\IdleMarkerControl\licenses`.
