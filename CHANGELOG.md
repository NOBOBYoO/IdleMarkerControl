# Changelog

## [2.0.0] - 2026-12-24

### ✨ Additions

- Added real poses for every idle marker that still showed the generic beacon, such as smoking, using Jet, cleaning a knife and preparing a rifle.
- Added support for more idle markers, including shopping, lockpicking, Dogmeat sniffing and Mr Handy's gardening and welding.
- Added an **About** page, opened by clicking the version number, with a **Changelog** page beside it.

### 🔄 Changes

- Moved the entire interface from PrismaUI F4 to **RmlUi**, with a fully redesigned settings panel. The panel and labels are now built into the mod, so no separate interface mod is needed.
- Only idle markers from the base game and its DLCs are shown. Marker types added by other mods no longer get a hologram.
- Holograms are no longer rebuilt each time they are hidden and shown, so they come back faster.
- Hologram models are much smaller, which cuts the download to about half the size.

### 🗑️ Removals

- Idle Marker Control no longer uses **PrismaUI F4**. It can be uninstalled if no other mod needs it. Idle Marker Control no longer appears in the PrismaUI dock.
- Removed the plain HUD labels and the setting that switched to them.
- Removed the scan distance setting. The settlement's build area now decides which markers are shown.

### 🛠️ Fixes

- Fixed markers from nearby places being shown and counted in a settlement, such as those at Red Rocket while in Sanctuary.
- Fixed markers behind the player sometimes being selected. The marker closest to the middle of the screen is now selected.
- Fixed military pose, Pip-Boy, examining and standing markers all showing the same bent-over pose.

### 🌿 Quality of Life

- The corner label is now moved by dragging it on a small preview of the screen. **Default spot** puts it back.
- What happens to the holograms when a game starts is now one choice: as they were left, shown or hidden.
- The corner label now says whether the holograms are shown or hidden, instead of Enabled or Disabled.

## [1.0.0] - 2026-10-26

### ✨ Additions

- Paint, sink, dish-washing, map lean/stand, refugee, couple, radio-listen, screwdriver and primping markers, plus the Nuka-World paint-ghoul and fence-cheer markers, now use pose holograms instead of the generic beacon.
- Those markers now show clear prompt labels, even when their names are not available.

### 🔄 Changes

- Hologram colour (green enabled, red disabled) is now applied in-game per marker.
- Separate disabled meshes are gone, so the download is about half the size.
- Laser cutter markers now use the welding poses.
- Hologram meshes are cleaned up to a single shape each.
- PrismaUI views now wait until the runtime is ready, and the marker label no longer shows the cursor.

### 🛠️ Fixes

- Spouse wall-lean, prisoner floor-sit and radio floor-sit markers no longer show the wrong pose.
- Kneel-sit, praying, mortar and noodle holograms no longer render fainter than the rest.

## [0.2.0] - 2026-10-04

### ✨ Additions

- Hologram shown / hidden state is remembered between sessions (`bRememberHologramState`, also a switch in the settings panel).
- New ini key `sExtraAllowedMenus` for other mods' menus that block **E**.

### 🔄 Changes

- **E** and **H** are ignored while any other input menu is open (message boxes, scrap confirmation, Pip-Boy, terminals, crafting). HUD overlays from other mods don't count.
- The marker label hides while another menu is open on top of workshop mode.

### 🛠️ Fixes

- Fixed crashes when opening menus such as workbench crafting, terminals and the Pip-Boy.
- Fixed IMC overriding the game's input lock during crafting, terminal use and furniture use.
- Fixed holograms being built twice on entering workshop mode.
- Fixed the settings panel not opening with **Use PrismaUI for labels** turned off.

## [0.1.0] - 2026-09-26

- Initial release
