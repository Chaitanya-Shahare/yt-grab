# YT Grab

**Paste a YouTube link inside Ableton Live and get an MP3 you can drag straight onto a track.**

YT Grab is a free Audio Unit / VST3 plug-in for macOS. It wraps
[yt-dlp](https://github.com/yt-dlp/yt-dlp) and [ffmpeg](https://ffmpeg.org) behind a small window in your DAW,
so you don't have to switch to Terminal every time you want to sample something.

<p align="center">
  <img src="docs/downloading.png" width="560" alt="YT Grab downloading a link, with a progress bar and a list of finished MP3s">
</p>

- **Paste & Grab**: copy a link in your browser, click one button.
- **Queue**: add more links while one is still downloading.
- **Drag to a track**: drag any finished file from the list onto an audio track in Live.
- **Best-quality MP3**, saved to `~/Music/YT Grab`.
- Audio passes through untouched, so you can drop it on any track.
- Universal binary (Apple Silicon and Intel), macOS 11 or later.

It works in Ableton Live (including **Live Lite**), Logic, GarageBand, Reaper, Bitwig, and any other
host that loads AU or VST3 plug-ins.

---

## Install

### With Homebrew (recommended)

```sh
brew install --cask chaitanya-shahare/tap/yt-grab
```

This installs the plug-in, plus `yt-dlp` and `ffmpeg`, which it needs. If Homebrew says the tap is
untrusted, run `brew trust chaitanya-shahare/tap` and install again.

To update later, including when YouTube downloads start failing:

```sh
brew upgrade yt-dlp
brew upgrade --cask yt-grab
```

To uninstall: `brew uninstall --cask yt-grab`. Your downloaded MP3s stay in `~/Music/YT Grab`.

### Manual install

1. Install the tools it uses: `brew install yt-dlp ffmpeg`
2. Download `YT-Grab-x.y.z.zip` from the [latest release](https://github.com/Chaitanya-Shahare/yt-grab/releases/latest) and unzip it.
3. Move the plug-ins into place:
   - `YT Grab.vst3` → `~/Library/Audio/Plug-Ins/VST3/`
   - `YT Grab.component` → `~/Library/Audio/Plug-Ins/Components/`

   (In Finder, press <kbd>⌘</kbd><kbd>⇧</kbd><kbd>G</kbd> and paste the path.)
4. The plug-in isn't notarized by Apple, so clear the download flag or your DAW will refuse to load it:

   ```sh
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"YT Grab.vst3" \
                                  ~/Library/Audio/Plug-Ins/Components/"YT Grab.component"
   ```

---

## Set up Ableton Live (one time)

Live doesn't scan for Audio Units or VST3 plug-ins until you turn that on.

1. Open **Live → Settings → Plug-Ins**.
2. Turn **Use VST3 Plug-In System Folders** to **On**. Turning on **Use Audio Units v2** also works; you only need one.
3. Click **Rescan**.
4. In the browser sidebar, open **Plug-Ins → VST3 → YTGrab** (or **Audio Units → YTGrab**) and drag **YT Grab** onto any track.

> Don't see it? Clear the browser's search box, then check that the files exist in the folders listed under
> [Manual install](#manual-install).

## Use it

<p align="center">
  <img src="docs/done.png" width="560" alt="YT Grab after a download finished, showing the MP3 list">
</p>

1. Copy a YouTube link in your browser.
2. Open the plug-in window and click **Paste & Grab**. You can also paste into the box and press <kbd>Return</kbd>,
   but Live sometimes keeps the keyboard for itself, which is why the button exists.
3. When it says **Done**, drag the file from the list onto an audio track.

Other controls:

- **Double-click** a file to show it in Finder.
- **Open Folder** opens `~/Music/YT Grab`.
- **Refresh** re-reads the folder if you added or deleted files yourself.

Downloads keep running if you close the plug-in window, but stop if you delete the plug-in from the track.

**Tip:** add `~/Music/YT Grab` to Live's browser (**Places → Add Folder…**). Then every download also shows up
in Live's own browser, with preview.

---

## Troubleshooting

| Message | Fix |
| --- | --- |
| `HTTP Error 403: Forbidden` | YouTube changed something and yt-dlp needs updating: `brew upgrade yt-dlp` |
| `yt-dlp not found` / `ffmpeg not found` | `brew install yt-dlp ffmpeg`. YT Grab looks in `/opt/homebrew/bin`, `/usr/local/bin` and `~/.local/bin`. |
| `This video is unavailable` | The video is private, age-restricted, region-locked or deleted. |
| Plug-in doesn't appear in Live | See [Set up Ableton Live](#set-up-ableton-live-one-time). Then quit and reopen Live. |
| Live says the plug-in failed to load | Run the `xattr` command from [Manual install](#manual-install), then rescan. |
| macOS says "YT Grab" can't be opened | **System Settings → Privacy & Security**, scroll down, click **Open Anyway**, then rescan. This happens because the plug-in isn't notarized by Apple. |

---

## Build from source

You need Xcode (or the Command Line Tools) and CMake (`brew install cmake`).

```sh
git clone https://github.com/Chaitanya-Shahare/yt-grab.git
cd yt-grab
./build.sh
```

`build.sh` downloads [JUCE](https://juce.com) 8, builds the AU and VST3, and copies them into
`~/Library/Audio/Plug-Ins`.

Layout:

```
Source/Downloader.*       runs yt-dlp on a background thread and parses its progress
Source/PluginEditor.*     the window: link box, progress, draggable file list
Source/PluginProcessor.*  a pass-through audio effect that hosts the window
tools/Screenshots.cpp     renders the README screenshots without a DAW
scripts/release.sh        builds a universal release, publishes it, bumps the Homebrew cask
```

### Releasing

1. Bump `VERSION` in `CMakeLists.txt` and commit.
2. Run `scripts/release.sh`. It builds a universal binary, ad-hoc signs it, uploads the zip to a GitHub release,
   and updates the cask in [homebrew-tap](https://github.com/Chaitanya-Shahare/homebrew-tap).

To regenerate the screenshots:

```sh
cmake -B build-shots -DCMAKE_BUILD_TYPE=Release -DYTGRAB_BUILD_SCREENSHOTS=ON -DYTGRAB_INSTALL_AFTER_BUILD=OFF
cmake --build build-shots --target YTGrabScreenshots
YTGRAB_OUTPUT_DIR=/path/to/demo/mp3s \
  build-shots/YTGrabScreenshots_artefacts/Release/YTGrabScreenshots.app/Contents/MacOS/YTGrabScreenshots "$PWD/docs"
```

---

## Please use responsibly

Only download audio you have the right to use: your own uploads, Creative Commons or royalty-free material, or
content whose owner has given you permission. Downloading may be against YouTube's Terms of Service, and
releasing music built on copyrighted samples without clearance can get you into real trouble. You are
responsible for how you use this tool.

## License

[AGPL-3.0](LICENSE). YT Grab is built with [JUCE](https://juce.com), which is used here under its AGPLv3 license.
yt-dlp and ffmpeg are separate programs you install yourself; they are not bundled.
