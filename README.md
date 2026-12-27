<p align="center">
  <img src="docs/brand/replay-revival-banner.png" alt="Replay Revival" width="460">
</p>

<h3 align="center">The launcher for Godzilla: Save the Earth on PC.<br>Pick your settings, set up your controllers, manage mods and press Play.</h3>

<p align="center">
  <a href="https://github.com/replayrevival/launcher/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/replayrevival/launcher?include_prereleases&label=release"></a>
  <a href="LICENSE"><img alt="Licence: GPL-2.0-or-later" src="https://img.shields.io/badge/licence-GPL--2.0--or--later-blue"></a>
  <img alt="Platform: Windows 10/11 64-bit" src="https://img.shields.io/badge/platform-Windows%2010%2F11-lightgrey">
  <img alt="Status: early alpha" src="https://img.shields.io/badge/status-early%20alpha-orange">
</p>

![The launcher's home page](docs/screenshots/0.4.5_launcher_home_1920x1080.png)

## Play it in 3 steps

1. **Download** the zip from [Releases](https://github.com/replayrevival/ste-recomp/releases/latest) and unpack it anywhere you can write (not Program Files).
2. **Run the launcher** (`launcher.exe`) and point it at your own copy of the game: a disc image (.iso) or a folder.
3. **Press PLAY.**

> **Windows may warn you the first time.** It can say "Windows protected your PC" or "unknown app" because the launcher is not signed with a paid certificate yet. Choose **More info**, then **Run anyway**. The whole source code is public on GitHub, and every release lists its SHA-256 so you can check your download.

### Updating to a newer version
The download is portable: your saves, settings and mods sit next to the program.
1. Unzip the new version into a **new folder**, next to the old one. Don't unzip over the old one, and keep it for now.
2. Run `launcher.exe` in the new folder and press **Bring over my saves, settings and mods from my old version**. The launcher finds your old folder (or lets you pick it) and **copies** your saves, settings, mod switches and your own mods. Your old folder is only read: nothing in it is moved, changed or deleted.
3. Press **PLAY** once. The launcher rebuilds your script mods from your own game files.

If something looks wrong, your old folder still has everything.

## What it does

- **Finds your game.** Point it at your own copy of *Godzilla: Save the Earth* (a disc image or a folder). It checks that it is the right game. Your game files are only ever read, never changed.
- **Presets and settings.** Choose ORIGINAL, MAX or LOW-END, or change single options: resolution, widescreen, draw distance and more.
- **Controllers.** Set up each controller port, remap any button, and pick Xbox, PlayStation or original Xbox button pictures.
- **Mods.** Install mods from a zip or a folder, switch them on and off and set their order. Unsafe or damaged zips are refused.
- **In the game too.** The same screens open over the game (hold Back and Start, or press F1) so you can change settings or go back to the launcher without quitting first.
- **Plain messages.** If something is missing or the game stops, it says what happened and what to do. **Save crash report** makes a zip you can send yourself.
- **Works with a controller, keyboard or mouse.**

The game itself is in its own repository: **[replayrevival/ste-recomp](https://github.com/replayrevival/ste-recomp)**. The download on its [Releases](https://github.com/replayrevival/ste-recomp/releases/latest) page contains the game and this launcher together.

## What's new in v0.4.7

**Updating:** unzip into a new folder and use **Bring over my saves, settings and mods** (see above), then press PLAY once.

- **Fixed:** a rare crash a few seconds after the game started.
- **Fixed:** PLAY no longer starts a second copy of the game. The running game comes to the front instead.
- **New setting:** the lens flare some beam attacks show can be switched off (Game > Interface).

## What's new in v0.4.6

- **Fixed:** the HUD keeps its original shape at every window size, and health bars stay inside their frame (Enhanced, Remastered and Ultra).
- **New setting:** camera shake can be switched off (Game > Interface).

## What's new in v0.4.5

**Updating:** unzip into a new folder and use **Bring over my saves, settings and mods** (see above), then press PLAY once.

- **Presets:** Original, Enhanced, Remastered, Ultra and Low-end. New installs start on **Enhanced**. Presets change video settings only, never your unlocks or cheats. Ultra replaces Max.
- **New picture options:** anti-aliasing (SMAA), sharpening, and an FPS counter. **Skip intros** skips the logo movies, or the logos and the opening video.
- **Unlock everything:** one switch under Enhancements.
- **Settings in three pages:** Display, Graphics and Interface, in the launcher and in the in-game menu.
- **Fixed:** photo mode now stops the fight; its button and settings are back; moving down no longer skips on/off switches; the launcher says why if it cannot start.
- Game build c498 (details in the [release notes](https://github.com/replayrevival/launcher/releases/tag/v0.4.5-alpha)). Credits: [CREDITS.md](CREDITS.md).

## What's new in v0.4.4

**Updating from 0.4.3 or earlier:** unzip into a new folder and use **Bring over my saves, settings and mods** (see above), then press PLAY once.

- **A new home page** with the game's picture and a big PLAY button, what's new, your game, your mods and your saves. The sections (Home, Game, Mods, Saves, Settings, Feedback) are now along the top.
- **Saves with backups.** A copy of your saves, settings, mod switches and your own mods is made before an update and after a play session; never game files. **Restore** from the Saves page (your current files are kept first). The launcher keeps the last 5 of its own copies.
- **Bring over my saves, settings and mods** from an older install.
- **Feedback page:** write a note and save a small report zip on your desktop. Nothing is sent by the launcher.
- **A clearer look:** Inter and Exo 2 fonts, one highlight for mouse and controller, no yellow arrow. **UI size** and a **TV mode** under Settings, Launcher.
- **In the game:** the overlay's Cheats menu applies invulnerable (you / computer) and super damage immediately; the two "red" cheats from the next match. Game build c485 on a newer runtime base (details in the [release notes](https://github.com/replayrevival/launcher/releases/tag/v0.4.4-alpha)).
- Credits: [CREDITS.md](CREDITS.md) (new fonts; design inspiration from Quiver Launcher and RecompLauncher, no code used).

## What's new in v0.4.3

**After updating, press PLAY once** (re-run Prepare mods): the Mods tab says "Needs build" and the launcher rebuilds your script mods. The launcher swaps in the updated Biollante mod (1.0.2) at the next start (the old copy goes to the mods folder's `_removed` folder; your on/off choice stays).

- Biollante's tile grid on the select screens no longer overlaps the portrait cards, the bios panel or the button hints.
- Game build c460, unchanged (details in the [release notes](https://github.com/replayrevival/launcher/releases/tag/v0.4.3-alpha)). Credits: [CREDITS.md](CREDITS.md).

## What's new in v0.4.2

**After updating, press PLAY once:** the Mods tab says "Needs build" and the launcher rebuilds your script mods. Biollante is now unlocked on every profile when her mod is on; re-run Prepare mods after updating. The launcher swaps in the updated Biollante mod (1.0.1) at the next start (the old copy goes to the mods folder's `_removed` folder; your on/off choice stays).

- The download carries game build c460 (details in the [release notes](https://github.com/replayrevival/launcher/releases/tag/v0.4.2-alpha)).
- Credits: [CREDITS.md](CREDITS.md).

## What's new in v0.4.1 (hotfix)

**After updating, press PLAY once:** the Mods tab says "Needs build" and the launcher rebuilds your script mods. If you have the 0.4.0 Solo Destruction mod, the launcher swaps in the updated one at the next start (the old copy goes to the mods folder's `_removed` folder; your on/off choice stays).

- Solo Destruction and Biollante are built together in one go, because both now change the same menu file.
- The download carries the new mod tool `solo_ui.py` and the game build c441 (fixes in the [release notes](https://github.com/replayrevival/launcher/releases/tag/v0.4.1-alpha)).
- Credits: [CREDITS.md](CREDITS.md).

## What's new in v0.4.0

- **Biollante is playable.** The download carries the Biollante mod (switched off). Turn it on in the **Mods** tab, press Play, and the launcher builds it from your own game files (a few seconds, nothing is downloaded). She appears on a third row of the character select screen. Biollante's data is the retail game's; the third select row is inspired by ANILORAK's research (our own code; no code from ANILORAK used). Walkthrough: **[Mods that are built on your PC](docs/MODDING.md#mods-that-are-built-on-your-pc-script-mods)**; for modders: **[Add a monster to the roster](docs/MODDING.md#add-a-monster-to-the-roster)**.
- **Several script mods at once.** Solo Destruction and Biollante can both be on; the launcher builds them together and names both mods if they ever clash. The Mods tab says "Needs build" until it is done, and "Built from your game files and ready" after.
- **Solo Destruction** ships inside the download too, switched off. Inspired by ANILORAK's Godzilla Ultra research (our own code; no code from ANILORAK used).
- **Photo mode** settings on the Controllers tab (on/off, keys, camera speed, controller shortcut) and a PHOTO MODE button in the in-game menu.
- A small Python comes with the download, so nothing has to be installed. New guide section: [make a mod from a modified disc image or folder](docs/MODDING.md#make-a-mod-from-a-modified-disc-image-or-folder).
- **Credits:** [CREDITS.md](CREDITS.md) now has two parts: code and assets used, and research and inspiration (no code used). Full list for the game: https://github.com/replayrevival/ste-recomp/blob/main/CREDITS.md
- Known issues are listed in the [release notes](https://github.com/replayrevival/launcher/releases/tag/v0.4.0-alpha).

## Screenshots

| | |
|---|---|
| ![Home](docs/screenshots/0.4.5_launcher_home_1920x1080.png) | ![Mods](docs/screenshots/0.4.4_launcher_mods_1920x1080.png) |
| *Home: the game, what's new, your mods and your saves.* | *Mods: switch on and off, set the order.* |
| ![Graphics](docs/screenshots/0.4.5_launcher_graphics_1920x1080.png) | ![Saves](docs/screenshots/0.4.4_launcher_saves_1920x1080.png) |
| *Game, Graphics: anti-aliasing, sharpening, draw distance.* | *Saves: backups with Restore.* |
| ![Enhancements](docs/screenshots/0.4.5_launcher_enhance_1920x1080.png) | ![Settings, Launcher](docs/screenshots/0.4.4_launcher_launcher_1920x1080.png) |
| *Game, Enhancements: unlocks, including Unlock everything.* | *Settings, Launcher: UI size, TV mode, backups.* |
| ![Feedback](docs/screenshots/0.4.4_launcher_feedback_1920x1080.png) | ![The overlay Cheats menu: three switches apply now, two from the next match](docs/screenshots/0.4.4_overlay_cheats_1920x1080.png) |
| *Feedback: a small report you send yourself.* | *The in-game menu's Cheats: three apply now, two from the next match (shown over the launcher).* |
| ![Interface](docs/screenshots/0.4.5_launcher_interface_1920x1080.png) | |
| *Game, Interface: volume, FPS counter, Skip intros, button prompts.* | |
| ![Controllers with PlayStation pictures](docs/screenshots/archive/0.2.3/0.2.3_launcher_controllers_playstation.png) | |
| *Controllers with PlayStation pictures (older look).* | |
| ![The in-game menu](docs/screenshots/0.1.6_ingame_menu_paused.png) | ![Choosing a mod in the built-in file browser](docs/screenshots/mod_browser_zip.png) |
| *The same screens inside the game (Back+Start or F1; older look).* | *The built-in file browser (older look).* |

On a very wide window the content stays centred:

![The home page at 3440x1440](docs/screenshots/0.4.4_launcher_home_3440x1440.png)

## Not included
**No game files, game data or game executables are in this repository, and none will be accepted.** You must own the game. This is an unofficial fan project, not affiliated with or endorsed by the game's publishers or rights holders (Toho, Atari or Pipeworks). Game names are used only to say which games the launcher works with.

## Using it
See the [player guide](docs/PLAYER_GUIDE.md). Making mods: [modding guide](docs/MODDING.md).

---

# For developers

One launcher for every recomp: everything game-specific lives in `config/profile.json` (identity, game program, environment), `config/settings.json` (the options and presets) and `config/controls.json` (the controller actions).

- A disc image (.iso) is played straight from the image, read-only (when the game program reports `disc_image` in its `capabilities.json`; an older game program makes the launcher unpack it once into `data\game\`). An extracted folder is used in place.
- C++20, SDL3 + [RmlUi](https://github.com/mikke89/RmlUi) (OpenGL 3.3 behind `src/platform/UiBackend.h`, so another renderer can be added). The UI code takes a Context/Document and has no global window state, so it can be hosted in-game as an overlay.
- Optional, quiet update check once a day (can be switched off on the Overview tab). Details: [docs/NETWORK.md](docs/NETWORK.md).

## Build
See [BUILD.md](BUILD.md). Windows, Visual Studio / Build Tools, CMake; all libraries are vendored.

## Docs
- [docs/PLAYER_GUIDE.md](docs/PLAYER_GUIDE.md), [docs/MODDING.md](docs/MODDING.md): for players and mod makers.
- [docs/INPUT_MAPPING.md](docs/INPUT_MAPPING.md): controller mapping file the launcher writes and the game reads.
- [docs/INTERFACE_ASSUMPTIONS.md](docs/INTERFACE_ASSUMPTIONS.md): what the launcher expects from a game program.
- [docs/SCREEN_FLOW.md](docs/SCREEN_FLOW.md): the screens.
- [docs/MODS.md](docs/MODS.md): the Mods tab and install safety.
- [docs/OVERLAY.md](docs/OVERLAY.md): the in-game overlay.
- [docs/RELEASE_CHECKLIST.md](docs/RELEASE_CHECKLIST.md): how a release is made.
- [CREDITS.md](CREDITS.md), [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md): dependencies, fonts and licences.

## Licence
GPL-2.0-or-later. `LICENSE` holds the GNU GPL version 2 text; you may also use any later version. Third-party code keeps its own licences (zlib, MIT, SIL OFL; FreeType under its GPLv2 option), see CREDITS.md.
