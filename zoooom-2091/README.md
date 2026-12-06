# Zoooom! (2.2091)

Zoom in on the level while paused, for **Geometry Dash 2.2091** on **Geode v6**.
This is a from-scratch rewrite of BobbyShmurner's [Zoooom!](https://github.com/BobbyShmurner/Zoom)
(which currently only supports 2.2081 / Geode v5).

## Features
| Platform | Controls |
| --- | --- |
| Windows / macOS | Scroll to zoom toward the cursor, hold middle click to pan, **Home** hides/shows the pause menu, hold **Alt** to scroll without zooming |
| Android / iOS | Magnifying-glass button in the pause menu, then pinch to zoom, drag to pan, arrow (or Back) to exit |

Settings: Zoom Speed, Max Zoom, Toggle Pause Menu keybind, Auto Hide Menu, Auto Show Menu, Alt Disables Zoom.

Compared to the original it also:
- ignores sideways scrolling (tilt wheels / trackpads), which used to zoom in by accident
- leaves scrolling alone when a popup is open on top of the pause menu
- restores the camera to exactly where it was (works alongside other camera mods)

## Building

### Easiest: GitHub Actions (no tools needed)
1. Create a new GitHub repository and upload everything in this folder (including the hidden `.github` folder).
2. Open the **Actions** tab. The "Build Geode Mod" workflow runs automatically on every push (or start it by hand with **Run workflow**).
3. When it finishes, download the **Build Output** artifact. It contains `zoomport.pause-zoom.geode`.

### Locally
Install the [Geode CLI and SDK](https://docs.geode-sdk.org/getting-started/), then from this folder:
```sh
geode sdk install-binaries
geode build
```

## Installing
Put `zoomport.pause-zoom.geode` in your Geometry Dash `geode/mods` folder (or drag it onto the
game window with Geode open) and restart the game. If you have the original Zoooom! installed,
disable it first; the two are marked incompatible.

## Before publishing
`zoomport` in `mod.json` is a placeholder. Change `developer` and the `id` prefix
(e.g. `yourname.pause-zoom`) to your own name before uploading to the Geode index.
