# Frostbyte Menu

A frosted-glass ImGui hack menu for Geometry Dash 2.2091 (Windows), built as a
[Geode](https://geode-sdk.org) 6.1.0 mod. Press **Insert** in game to open it.

![Player tab](preview/shots/tab2.png)

## What's in it

Around 84 toggles across seven tabs:

- **Universal**: speedhack (with music sync), FPS unlock, pitch shift, no transitions, keep running in background, lock cursor, safe mode
- **Visual**: hitboxes, FPS counter, accurate percentage, no shake / glow / particles / shaders / portal lightning, hide parts of the level UI
- **Player**: noclip, jump hack, autoclicker, auto kill, respawn delay, trail and effect options
- **Level**: auto practice, practice coins, force platformer, freeze attempts, legacy reverse physics
- **Bypass**: unlock icons, shops, vaults and main levels, text limits, comment history, low volume
- **Creator**: copy any level, verify bypass, level edit, free scroll, hide triggers, custom object bypass
- **Menu**: accent color, glass opacity, animations

Safe mode (on by default) stops progress from saving while a cheat is on.
Nothing here has been tested much in game yet.

## Building

Needs the [Geode CLI and SDK](https://docs.geode-sdk.org/getting-started/geode-cli).

```
cmake -S . -B build
cmake --build build --config RelWithDebInfo
```

The build packages `chris.hack-panel.geode` and installs it into GD.

### Preview app

`preview/` builds a small Windows app that draws the same menu outside GD, so
the look can be checked without launching the game. It reuses ImGui from the
mod's build, so build the mod first.

```
cmake -S preview -B preview/build
cmake --build preview/build --config RelWithDebInfo
preview/build/RelWithDebInfo/frostbyte-preview.exe
```

`--shot out.png --tab N` renders one frame to a PNG instead of opening a window.

## Credits

Feature ideas and which game functions to hook were taken from
[Eclipse Menu](https://github.com/EclipseMenu/EclipseMenu). The code here is
written separately.

## AI disclaimer

This mod was written with heavy help from an AI coding assistant. It's a
personal project and isn't meant to be submitted to the Geode mod index.
