# Player guide

Godzilla: Save the Earth (Xbox), recompiled for Windows. This is an early alpha: expect bugs, and expect it to keep improving.

Not affiliated with or endorsed by Toho, Atari or Pipeworks. **You must own the game.** The download contains no game files.

## What you need
- Windows 10 or 11, 64-bit, a graphics card with Direct3D 11.
- Your own copy of the Xbox game: a disc image (`.iso`) or an extracted folder that contains `default.xbe`.
- About 6 GB of free space on the drive you unzip to: the first run creates the emulated Xbox hard disk (the `saves` folder, about 5.3 GB). Your `.iso` is played as it is, read-only.
- Windows "N" editions need Microsoft's Media Feature Pack.

## Install
1. Unzip the download into a folder you can write to (not Program Files). Keep all the files together.
2. Run `launcher.exe`.

**Windows may warn you the first time.** It can say "Windows protected your PC" or "unknown app" because the launcher is not signed with a paid certificate yet. Choose **More info**, then **Run anyway**. The source code is public and every release lists its SHA-256, so you can check your download.

### Updating to a newer version
The download is portable: your saves, settings and mods sit next to the program.
1. Unzip the new version into a **new folder**, next to the old one. Do not unzip over the old one.
2. Run `launcher.exe` in the new folder and press **Bring over my saves, settings and mods from my old version** on the first start screen. The launcher finds your old folder (or lets you pick it) and **copies** your saves, settings, mod switches and your own mods. The old folder is only read: nothing in it is moved, changed or deleted.
3. Press **PLAY** once. The launcher rebuilds your script mods from your own game files.

If something looks wrong, the old folder still has everything.

Everything the launcher and game write stays in that folder: `data\` (settings, mods, logs), `saves\`, `shadercache\`. To start over, close the launcher and remove those folders. Your own disc image or game folder is only ever read.

## Add your game
The first time, the launcher asks for your game.

![Choose your game](screenshots/10_setup_choose.png)

- **Choose disc image** takes your `.iso`. It is checked, then unpacked once into `data\game\`.
- **Choose a folder** takes an already extracted game folder.
- You can also drag an `.iso` or a folder onto the window.

The launcher has its own file browser, which works with a controller, keyboard or mouse. Pick a drive, open folders, and press **USE THIS FOLDER**. The last folders you used are listed under RECENT. **WINDOWS DIALOG** switches to the normal Windows window if you prefer it.

![Folder browser](screenshots/browser_folder.png)

If it says "this is not a game", it is not the Xbox version of *Save the Earth*, or the copy is damaged. Nothing is changed.

## Presets
After that you land on the **Home** page: the game's banner with a big **PLAY** button, what is new, your mods and your saves. The sections are along the top: **HOME, GAME, MODS, SAVES, SETTINGS, FEEDBACK**. Presets, resolution and the other game options are under **GAME**.

![Home](screenshots/0.4.4_launcher_home_1920x1080.png)

The first time, settings start on **ENHANCED**. Choose:

| Preset | What it is |
|---|---|
| **ORIGINAL** | The game as it was on the console: 4:3, original draw distance, nothing extra. |
| **ENHANCED** | Widescreen, 2x draw distance, 16x texture filtering, anti-aliasing. |
| **REMASTERED** | 4x draw distance and clearer distance, plus light sharpening. |
| **ULTRA** | Unlimited draw distance, clearest distance, anti-aliasing and light sharpening. |
| **LOW-END** | Lighter settings for weak graphics cards. |

Presets change video settings only: your unlocks and cheats stay as you set them. Picking a preset sets many rows at once; you can still change single rows afterwards. Then press **PLAY**.

## Settings
- **DISPLAY**: resolution (starts at your screen's own, ultrawide included), display (which monitor), window / borderless window / fullscreen (borderless, covers the whole screen) / exclusive fullscreen (advanced), gameplay view ("Original (4:3)" or "Fit my screen"; menus always stay 4:3), frame limit, V-Sync (on by default) and variable refresh rate (needs FreeSync/G-Sync switched on in your driver).
- **GRAPHICS**: render scale and upscaling, sharpening, anti-aliasing, texture filtering, draw distance, fog and field of view.
- **INTERFACE**: the game's volume, whether the mouse pointer hides itself (Auto, always hidden or always shown), an FPS counter, skipping the start-up videos and button prompts. Volume and pointer are your own choices: the presets do not change them.
- **ENHANCEMENTS**: unlock options (all monsters, cities, challenges, gallery), cheats, and gameplay tweaks. All off until you switch them on; presets do not change them. **Unlock everything** switches all six unlocks at once.

![Video tab](screenshots/0.4.4_launcher_video_1920x1080.png)

Move with the arrow keys or d-pad, change a value with Left/Right, switch tabs with the shoulder buttons (or Q / E).

## Controllers and button prompts
The **CONTROLLERS** tab shows connected pads, per port. You can set the dead zone, turn rumble on or off (TEST RUMBLE checks it) and remap any button: pick a row, press the new button when it says "listening".

![Controllers](screenshots/40_controllers_port1.png)

**Button prompts** is the name set the game shows on screen: *Auto* (follows the pad you use), *Xbox*, *Original Xbox* (Black / White) or *PlayStation*.

![PlayStation prompts](screenshots/glyphs_remap_playstation.png)

The keyboard works too: arrows = d-pad, Enter = Start, Backspace = Back, Z X C V = A B X Y, Q / E = White / Black, 1 / 3 = triggers, W A S D and I J K L = sticks. Xbox pads are tested; PlayStation, Switch and generic pads are not yet, so tell us what happens.

The whole launcher can be used from a pad.

## Mods
The **MODS** tab installs mods from a `.zip` or a folder, turns them on and off, sets their order and removes them. Removed mods are moved aside, not deleted. A badge says whether a mod works with your game. See [MODDING.md](MODDING.md) for how mods are made. The download carries one mod, **Solo Destruction**, switched off: turn it on and press PLAY and the launcher builds it from your own game files (nothing is downloaded); it adds a SOLO DESTRUCTION row to the main menu. Modders host their own mods.

![Mods](screenshots/0.4.4_launcher_mods_1920x1080.png)

## Saves and backups
![Saves](screenshots/0.4.4_launcher_saves_1920x1080.png)

The **SAVES** page lists your saves and the backups the launcher made. A backup holds only what cannot be rebuilt: your saves, settings, mod switches and your own mods, each with its date and the game version. The unpacked game or disc data is never copied. The launcher keeps the **last 5** of its own backups and moves older ones aside. **RESTORE** brings a backup back and first keeps your current files as a "before restore" copy.

## Feedback
![Feedback](screenshots/0.4.4_launcher_feedback_1920x1080.png)

**FEEDBACK** writes a short report as a zip on your desktop and opens the page where you attach it. Nothing is sent by the launcher. You choose whether to include your PC's details and the game's logs; your user name and folder names are removed from the text files.

## Big screens, UI size and TV mode
Under **SETTINGS, LAUNCHER**: **UI size** (Auto fits the window, or 75 to 200 percent) and **TV mode**, a big full-screen look for a controller on a TV (Auto switches it on by itself on a Steam Deck or in Steam's Game Mode; that auto-detect is not tested on a Steam Deck yet). On very wide windows the content stays centred.

## Updates
Once a day the launcher can look on GitHub for a newer release and show a link on the Overview tab. It sends nothing about you and only opens github.com. Turn it off with the "Check for updates" row under SETTINGS, LAUNCHER. See [NETWORK.md](NETWORK.md).

## If the game stops
The launcher tells you in plain words what happened and offers:
- **TRY AGAIN WITH ORIGINAL SETTINGS** (your saved settings stay as they are),
- **TRY BORDERLESS INSTEAD**,
- **OPEN LOG FOLDER**,
- **COPY DETAILS**, to paste into a bug report,
- **SAVE CRASH REPORT**, after a crash.

![The game stopped](screenshots/61_game_stopped_crash.png)

**Save crash report** makes a zip on your desktop with the game's logs, the two settings files and a crash dump. Look it over; you send it yourself, nothing is uploaded. Names and folder paths in the text files are replaced, but the crash dump is a snapshot of memory and may contain your Windows user name. Only send it where you are happy to.

## Troubleshooting
| What you see | What to try |
|---|---|
| "The game program is missing" | Your virus scanner removed it, or the zip was not fully unzipped. Unzip again into a fresh folder. |
| "Not enough space" | Free some space, or unpack to another drive (the browser's unpack-to step lets you choose). |
| Black screen or crash at start | Try **ORIGINAL**, then **TRY BORDERLESS INSTEAD**. Update your graphics driver. |
| A mod is "marked" | It was made for another version of the game, or needs another mod. Details are on the mod's row. |
| Stutter on the first start | Shaders are compiled once into `shadercache\`; later starts are faster. |
| Controller not found | Plug it in before starting the launcher, or press a button on it. Check the CONTROLLERS tab. |
| Windows warns about the download | The file is new and unsigned. Check the SHA-256 on the release page against yours. |

Bug reports: <https://github.com/replayrevival/ste-recomp/issues>. Please include your Windows version, graphics card and what you did before the problem.

Known issues of the current alpha are listed in the release notes.

## The in-game menu
While the game runs, hold **Back and Start** together for a second on any controller (or press **F1**). The Guide / Home button opens it too if you switch on **Guide button opens the menu** on the Controllers tab (off by default). The game pauses and the launcher's own screens open over it: Display, Graphics, Interface, Enhancements and Controllers (with button pictures and remapping), plus **Return to launcher** and **Quit game**.
- **Volume** and **Mouse pointer** change at once. **Button prompts** and the enhancements apply from the next match. Everything else is saved and used the next time you start the game; each row says which.
- **Return to launcher** asks once more, then closes the game and brings you back to the launcher. Unsaved progress is lost.
- The menu needs `ste_overlay.dll` next to the game program (it is in the download). Without it the game runs as before.
- Back and Start held together are not passed to the game.

## Photo mode
Pause a fight and fly a free camera: wider or narrower field of view, roll, hide the HUD, and save full-resolution PNG screenshots (no menu in the picture). It works during a fight only, not in menus.
- **Open it:** the in-game menu's **PHOTO MODE** button, **F8**, or hold **Back and Y** for about half a second (switch the controller shortcut on in the Controllers tab).
- **Fly:** left stick or W A S D to move, right stick or the arrow keys to look, LT / RT or Q / E down and up, LB / RB or Ctrl / Shift slower and faster.
- **Camera:** D-pad up / down or the + / - keys change the field of view, D-pad left / right or Z / X roll the camera.
- **Pictures:** Y or H hides the HUD, A or F12 saves a screenshot to the `screenshots` folder inside the launcher's data folder. B, Esc or F8 closes photo mode and the match carries on.
- The match is frozen while photo mode is open (the HUD clock picture keeps counting while the HUD is shown and snaps back when you close). Keys and speed are on the Controllers tab.
