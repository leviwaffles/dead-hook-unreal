# Dead Hook (Unreal)

Version 6.2.0

A rainy night in New York, sometime in the 1990s. You drive a tow truck on the night shift, and your brother owes thirty-six thousand dollars.

This is the Unreal Engine 5.9 version of Dead Hook. It is meant to play like the [Godot version](https://github.com/leviwaffles/dead-hook) (up to 5.1.6), with better graphics and a few things of its own: the bus as a base, motorcycles, and trust in the underground.

## Build

Windows, Unreal Engine 5.9 and its C++ tools. The scripts run in Git Bash.

1. The voices are not in this repository. Import them from `assets/voice` of the Godot version with `tools/editor/voice.py`, into `Content/Voice`.
2. `./build.sh` compiles the game.
3. `./pack.sh` makes the stand-alone game in `Pack/`; start `Pack/Windows/DeadHook.exe`.

`DECISIONS.md` says how it is put together and tested. `ASSETS.md` says where the assets come from.
