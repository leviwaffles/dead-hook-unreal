# Dead Hook in Unreal: decisions
- Separate project from the Godot game, which stays playable. Stages: 1 one street, 2 towing/traffic/people/police, 3 city/garage/Danny/Free Roam, 4 subway/story/LAN.
- The street comes out of the old game: `scenes/ue_export.tscn` (Godot repo) -> `tools/bake.py`, `tools/cars.py` -> `tools/editor/imp.py`, `mats.py`, `cars.py`, `people.py`, `level.py`. The export needs the real renderer; headless returns empty copies.
- Lumen in software, virtual shadow maps, TSR, fixed exposure. No hardware ray tracing: the target card is a GTX 1660 Ti (24-27 ms a frame at 1080p on 2026-12-26).
- Cars use their own springs and tyres (`DHCar.cpp`), carried over from the old game's numbers, not Chaos vehicles.
- Mesh materials are set through `UDHTools::Dress`; the editor's own calls rebuild every mesh.
