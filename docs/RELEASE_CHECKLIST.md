# Release checklist (launcher)

Pushing and publishing happen only with Miko's explicit go-ahead for that release. The go-ahead names what may be pushed; it does not carry over to the next release.

## 1. Build and package
1. Wait for the game session's `PROMOTED:` note (game repo `docs\NOTE_FOR_LAUNCHER_*.md`); take the exe from `ste-recomp\mission-l6\artifacts\` and check its version and SHA-256 against the note.
2. `scripts\package.ps1 -Version X -GameExe <exe> -Out E:\GodzillaSTE\release -BuildDir <dir>`. Move old outputs of the same version to `release\_to_delete\` first (the script refuses to overwrite).
3. Smoke-test an unzipped copy in a new scratch folder: each Button prompts value starts the game, no console window, `--game-console` works, no `[CRASH]`, nothing written outside the package and its data folder.
3b. Overlay (when the package has `ste_overlay.dll`): `scripts\smoke_overlay.ps1 -Pkg <unzipped package> -Game <extracted game folder>` (Back+Start chord opens it, a setting applies live, Return to launcher exits with code 20; the pad script must press at 60 s or later). Guide and F1 are keys the game reads: check by hand once.
4. Write the release notes (`RELEASE_NOTES-vX.md`): what's new, known issues, source links, SHA-256 of the zip and of the game exe. Keep DRAFT until the tests Miko names are done.

## 2. Screenshots (standing rule, every release)
1. **Launcher:** capture the main screens with the release build: Overview, Video, Controllers (with button pictures), Mods, the file browser, and the in-game overlay once it ships. Put them in `publish\launcher\docs\screenshots\`.
2. Before replacing them, move the previous set to `docs\screenshots\archive\<previous version>\` (never delete).
3. Update the **Screenshots** section of the launcher `README.md` so every image it shows is a current one, and check that `PLAYER_GUIDE.md` and `MODDING.md` still point at files that exist.
4. **Release page:** put 3 to 5 of the best current shots (game and launcher) into the release notes, taken from both repos' `docs\screenshots\`. Game screenshots must not contain game imagery that cannot be shown; use only ones the game session has cleared.
5. Screenshots show no personal text (user name, folders outside the package).

## 2b. READMEs (standing rule, every release)
- Both READMEs (`publish\ste-recomp\README.md`, `publish\launcher\README.md`) advertise the project first and are written for someone who has never heard of a recompilation: logo, one-line pitch, badges, hero image, what you get, play in 3 steps, what you need, what's new, FAQ, disclaimer. Technical detail stays, in the "For developers" part at the bottom.
- Every release: update **What's new in vX** and "Coming next", and refresh the screenshots they show (section 2). Check the links to the new release and the badges.
- Show Miko the README text before pushing; push only after her approval.

## 2c. Credits check (Miko, standing, every release)
- `CREDITS.md` has two separate sections: "Code and assets used in this project" (only what is included: source, version, licence, which files use it) and "Research and inspiration (no code used)" (who, what they contributed, plain statement that none of their code or files are included). Anything new used or researched this release is listed in the right section.
- Features we wrote ourselves but inspired by someone say so wherever credited (UI headings, notes, READMEs, MODDING.md): "Inspired by <name>'s research (our own code; no code from <name> used). Full credits: <link to CREDITS.md>". UI short form: "Inspired by G:STEM (our own code) - see Credits".
- Release notes and both READMEs have a "Credits" line linking to CREDITS.md.

## 3. Checks before publishing
- Personal-text and no-game-data scan on both publish repos (`scripts\sync_publish.ps1` scans; also check tracked file types and sizes).
- Release notes have no leftover DRAFT marks; the zip's SHA-256 in the notes matches the file.

## 3c. Release media (standing rule, every release; Miko 2026-11-17)
For every release make a **trailer** (16:9, 60 to 90 s, 1080p60), a **Short** (9:16, 1080x1920, 60 fps, 30 to 45 s, under 60 s) and a **thumbnail** (1280x720) for the Replay Revival channel (https://www.youtube.com/@ReplayRevivalGames), each with a `.txt` (title, description, tags, pinned comment; the description has the download link and the disclaimer: unofficial fan project, no game files, you need your own copy). Output: `E:\GodzillaSTE\release\media\<version>\`. Miko reviews and makes them public. Uploading (as PRIVATE only) happens only with Miko's explicit go-ahead for that release, see 3d.
1. Ask the game session for clips (`docs\MEDIA_CLIPS_REQUEST.md`; for the first one after a PROMOTED note) and put them in `media\<version>\clips\` with a `CLIPS.txt`.
2. Copy `scripts\media\manifest.example.json` to `media\<version>\manifest.json`, set clip names and start times, write the release-specific beats and the "what's new" text. Every caption must be true for that release (it says what the release notes say).
3. `python scripts\media\make_media.py media\<version>\manifest.json --draft` (fast 540p check), look at frames of every scene, then without `--draft` (1080p60 and 4K60 trailer, Short, thumbnail, chapters, audio stem, `.txt`). Check: no personal text on screen, no game logos or game files (rendered footage only), loudness about -18 LUFS (trailer) so a music track can be added, Short under 60 s and the first 2 s are the hook.
4. Report the folder and what to review. Tooling and what we do better than the first videos: `docs\MEDIA_PLAN.md`.

### Media rules (Miko 2026-11-18, standing)
- **Smoothness first.** Clips are recorded and exported at 1080p60. Verify every clip frame by frame before use (ffprobe frame timestamps for gaps, `mpdecimate`/duplicate-frame check) and reject clips with dropped or duplicated frames or hitches. Never write "4K"/"4K60" in a caption, title, description or thumbnail unless the footage itself was verified smooth at that resolution. Upload 1080p60 (a 1440p upscale for YouTube's bitrate is fine; do not advertise it as 4K).
- **Shorts frame the action, not buildings.** Ask the game session for pulled-back or widest-FOV takes; crop to 9:16 following both monsters; where a crop loses the action put the 16:9 shot in the middle with a blurred, darkened copy filling top and bottom. Check that every second of the Short shows at least one monster clearly.

- **Intro has no hard stop (Miko 2026-11-18).** The gameplay audio keeps running through the logo (duck about -8 to -10 dB, fade back up after) and the logo sits on a semi-transparent navy layer (60 to 75 % opacity) over the continuing gameplay footage, cross-faded in and out. Logo and colours stay. `make_media.py` scene type `intro` does this (`clip`, `ss`, `dur`, `tagline`, `duck_db`, `opacity`).
- **Draw-distance shots: only verified clips.** Footage that shows buildings popping in and out is not used. Use only the game session's verified "Unlimited" clips (no pop on a far-skyline frame-diff check). Until such clips exist, cut the draw-distance beat, its caption, and any "unlimited draw distance" wording in titles and descriptions.
- **Holding uploads:** when Miko says to hold the video upload, publish nothing to YouTube; if videos were already uploaded, leave them private and upload the fixed versions as new private videos for her to swap.

## 3d. Upload the media to YouTube as private (only with Miko's explicit go-ahead for that release)
`scripts\youtube_upload.py` (YouTube Data API v3, scope `youtube.upload` only; always private/unlisted, never public). Venv `F:\launcher_smoke\venv_youtube` (google-api-python-client, google-auth-oauthlib; recreate with `python -m venv` + `pip install google-api-python-client google-auth-oauthlib` if missing). OAuth client `E:\GodzillaSTE\secrets\youtube_client_secret.json`, token `E:\GodzillaSTE\secrets\youtube_token.json`; `secrets\` stays out of every repo (in both `.gitignore` files); never copy or print them.
`<venv>\Scripts\python.exe scripts\youtube_upload.py --video <trailer 2160p60 mp4> --text <trailer .txt> --thumb <thumbnail.jpg>` then the same for the Short (no thumb). Use `--dry-run` first (checks title <= 100 characters). The first run opens a browser: tell Miko to sign in and approve. The upload scope cannot pin comments, so Miko pins the PINNED COMMENT in Studio; if the thumbnail is refused (channel not verified) she sets it in Studio. Report the links; Miko reviews and makes the videos public.

## 4. Publish (only after the explicit go-ahead)
- Back up the existing remote first if anything will be replaced.
- Push the repos, then create the release (pre-release while the project is alpha) with the zip and its `.sha256` on both repos so the update check sees it.
- Record what was pushed in `.agent-state\CHECKPOINT.md`.

## Credits that must appear (Miko, standing)
- G:STEM-inspired options: group "G:STEM-inspired options" with the note "Inspired by G:STEM (our own code) - see Credits" (full wording in CREDITS.md and the notes: credit to Gojirex, Shame Devs, GR8GODZILLAGOD and the STEM community; no G:STEM code used). (launcher tab and in-game menu), and in the release notes.
- Godzilla Ultra features: group "Godzilla Ultra features", note "Inspired by ANILORAK's Godzilla Ultra research (our own code) - see Credits", off by default, rows only when the game ships them (capability `ultra_features`); credit ANILORAK in the release notes of every release that includes one. No ANILORAK code or files are bundled.

## Modding docs (Miko, standing, every release)
- `docs\MODDING.md` stays current: Start here; one walkthrough per mod type (Retexture a monster, Install and share a mod, Patch mods, each new type as it lands); "Settings and tweaks you can change" regenerated from `config\settings.json` (`scripts\gen_modding_settings.py`); Troubleshooting and FAQ; "What's changed for modders" with an entry for this version.
- The game README links to the guide in its "Can I mod it?" FAQ and in What's new.
- If the release touches mods, settings or tools: clean-folder test. Follow the guide from scratch (fresh folder on F:, only the public docs and the release zip), fix anything unclear, then release. Record the result in the REPORT.
- The game session reports every change to a format, tool, ini key or mod behaviour; fold it into the guide.

## Media reuse (Miko, 2026-11-20, standing)
- Build the trailer and Short mainly from the clip library: `E:\GodzillaSTE\release\media\CLIP_LIBRARY.md` indexes every earlier recording (file, what it shows, version, length, smoothness result, safe for Shorts yes/no). Copy the previous release's `manifest.json`, swap the "What's new" beat and the version text, keep the rest.
- Ask the game session to record only footage of what is NEW in the release (one or two short clips). Do not request a full new set.
- Render once, run `check_clip.py` once. Media is a small part of the release, not a big render job.
- After new clips arrive, run `python scripts\media\make_clip_library.py` (cached; only new clips are checked) so the index stays current. Clips marked DO NOT USE (for example the draw-distance clips) stay out.
