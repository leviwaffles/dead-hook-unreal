# Dead Hook in Unreal: decisions
- Separate project from the Godot game, which stays playable.
- The street comes out of the old game: `scenes/ue_export.tscn` (Godot repo) -> `tools/bake.py`, `tools/cars.py` -> `tools/editor/imp.py`, `mats.py`, `cars.py`, `people.py`, `level.py`. The export needs the real renderer; headless returns empty copies.
- Lumen in software, virtual shadow maps, TSR, fixed exposure. No hardware ray tracing: the target card is a GTX 1660 Ti (24-27 ms a frame at 1080p on 2026-12-26).
- Cars use their own springs and tyres (`DHCar.cpp`), carried over from the old game's numbers, not Chaos vehicles.
- Mesh materials are set through `UDHTools::Dress`; the editor's own calls rebuild every mesh.
- **The whole game (2026-12-27).** City, story, jobs, garage, shops, subway, LAN and menus run in Unreal from data taken out of the Godot game: `Content/Data/city.json` (what stands where), `story.json` (45 nights, upgrades, places), `cars.json` (48 kinds).
- The city is put up in pieces round the player (`DHTown`): cars, people and loose things over a block that is not there yet wait instead of falling.
- The story runner (`DHStory`) plays the old steps one after another. The smaller crimes (`DHCrimes`) are made out of the same simple steps. The bank is planned at the board upstairs, with a crew, and played in full (`DHHeist`, `DHBank`).
- People in the rooms over the garage, the chair, the men they send and the police raid are in `DHKeep`; the dog in `DHDog`; the uniform in `DHBadge` (lines in `Content/Data/badge.json`); the roofs in `DHRoofs`; the pier, its container trade, customs and thieves in `DHDocks`.
- Trains keep a timetable; one gets on and off with a key at the doors, not by walking through them.
- LAN (`DHNet`): small UDP packets, port 27416, 20 a second, up to four. One city for all (`DHShare`): each car, person and thing has one owner, whose PC works it out; the others show it. Whoever touches it owns it from then on. Whoever is nearest fills the streets. An officer belongs to the PC of the one he is after. A Free Roam crime runs on the PC of whoever started it; the others are in on it when they come near, can do its steps, and get the same pay. Not shared: the story nights, the inside of the garage and its people, the dog, and the special doors and drills inside a bank, which only the one who started the job can work.
- The save is `Saved/DeadHook/progress.json`, apart from the Godot game's. Written whole beside the old one, then moved over it. Tests never touch it (`-Test`, `-Act`), and `-Save=name` uses another.
- Tests: `allnights.sh` (a robot plays all 45 nights; it jumps from place to place, so it proves the order of things and not the driving), `alljobs.sh`, `ui.sh <script>` (cross, tow, chase, fight, subway, stairs, house), `monkey.sh <seed> <seconds>` (random keys).
- The voice maker and Unreal must not use the graphics card at the same time: the card hangs and the game dies. `polite.py` holds the voices while any Unreal runs.
- `pack.sh` makes the stand-alone game in `Pack/`. More tests: `ui.sh flow -Menu` (every menu with real keys), `life` (Danny, elevator, keeping and selling cars), `roads` (every lane near the start), `lanhost` + `languest` (two copies, real time: `FIX=`), `speed.sh`. `logic.sh <script>` runs one without the graphics card (keep, dog, blue, roofs, docks), `two.sh sharea shareb` two games together.
- Meshes with a see-through material go without Nanite (`tools/editor/glass.py`, after every mesh import): the engine draws a broken stand-in otherwise.
- **The bus (2026-12-28, `DHBus`).** Only the city bus can be kept; the school bus is too short for a cage, a tow and a rack. It has to pass for a bus, so every part looks stock from outside: nothing on the roof but a ladder to it. The back quarter holds 35 and nobody breaks out, by the user's wish. The inside only has walls to bump into while Nick is in it.
- Whoever pays for somebody comes by car, to the yard or to the bus, and these meetings are always safe.
- Danny's errands take real minutes, and he is not there meanwhile.
- **Trust below (`DHDeep::Trust`).** Money spent, tolls, boxes delivered and cars stripped there raise it; blows lower it. From Regular on there is no toll and one stray blow is forgiven; Trusted gets 15 % back (One of them 25 %) and crews pay more; One of them has the strong ones fight on his side. Gambling and loans earn trust but give no money back, or it could be farmed.
- The kept bus without armor is frail on purpose (`Toughness` .4 up to 3.1): eleven tons shrug off nearly every crash otherwise, and the armor would do nothing.
- **Same as the old game (2026-12-28).** Walking, views, car weight, springs and damage follow the Godot version number for number (`-Act=feel`, `-Act=garage` against `--play=feel`, `--play=drop`). The big garage door opens by itself; there is no key for it.

## Weapons (2026-12-28)
- All sixteen come out of the original: `scenes/ue_arms.tscn` there writes models and tables, `tools/arms.py` and `tools/editor/arms.py` bring them in, `Content/Data/arms.json` holds the numbers and the poses. Change a number there, not in the code.
- `DHArms` tables, counters, rack and bench; `DHSwing` blows, shots, loading, the ring of X; `DHMoves::Stance/Hold` the hands on the thing.
- Nobody dies of a shot, as in the original. Old saves: "pistol" is the revolver, the one number of rounds went to its box at home.
- Left out: the sledge on gates and jobs, forcing cars faster with some tools, the sandbag, dropped guns, a friend's weapon over the network.
- Tests: `./logic.sh arms`, pictures `./ui.sh armpics`.

## Shelf and mouse (2026-12-29)
- The shelf before the tunnel is cut out of `up_tunnel` when the city is read (`ADHTown::Load`) and hangs as a door of kind "shelf". The passage itself is the wide one since 31 December (below).
- The screen takes the mouse back whenever no page is open (`ADHHud::DrawHUD`): a level opened from the menu kept the menu's "hold to look".
- Tests: `./logic.sh shelf` (T=100).
- The man with keys in both underground lots (`ADHDeep::Wrecked`) sells three wrecks that stand there, other ones every 20 minutes: $80 to $160, hp 18-30, at most 15-18 m/s, half the push. Kept in the garage and loaded again, such a car drives at its normal speed. The gate of The Depot's ramp swings away from whoever comes. Test: `./logic.sh wreck -Only=0|1` (T=75).

## 29 December 2026: the old screens, the bus as a base, two crashes
- Menus, on-screen text, map, title view and the swinging hook while loading follow the original's sizes, colors and places. Money is no longer always on screen, as before: it is on the night card, the map and the pages that cost something.
- Beaten costs 10 % of the cash in hand, arrested 25 %, as in the original (it was a fixed $200 / $150).
- The flashlight (L on foot) is free. In the original it had to be bought first.
- "Our base for a while" on Danny's page makes the bus the place to wake up.
- Crash: the weapon ring picked a slot before the first one when pointed up and left.
- The packed game of 10:44 did not start: the command line was read before the program had one. `pack.sh` now starts the packed game and says START OK or START FAILED.

## Bringing the old mechanics back, group 1 and 2 (2026-12-29)
Fists (stance, strings of blows, guard, a well timed block opens them up, step-in, kicks), grabbing from behind, hostages, tying, the five stores with guests and robberies, the standoff with its negotiator, police and Wayne with guns, hands on the steering wheel, hot-wiring, wipers, first-time hints, the Morning Ballast with a photograph, the raid switch. Numbers and texts are those of the Godot game. Left as the user made them: motorcycles, bus, underground, trust, wreck sellers, snatch hook, graphics.
- `DHGrab` holds people, stores and the standoff; `DHPaper` the newspaper, hints and the raid switch; `DHWords.h` is made from the old scripts.
- Police draw only in Free Roam at three badges; the nights of the story keep their own balance.
- The photograph is cut from the middle of the finished picture, where nothing is written. Papers lie in `Saved/DeadHook/papers`.
- Danny wears his old colours: the denim man's materials alone are greyer, bluer and less shiny (`Tools/editor/danny.py`); everybody else keeps the new look.
- `DHSport` holds the pastimes of the original: the bag upstairs, street races for money or the cup, the demolition derby, and the harbor (Nick swims to a ladder, cars float and sink). The harbor has no floor any more, and the beam along the pier's edge stops nobody. The derby closes its list at once, since one plays alone here.
- `.cache/parts.sh <script> <seconds> parts...` runs independent parts of a test side by side.
- `DHFolk` holds what makes the street itself: rubbish that can be lifted, thrown and carried; twenty-one regulars with a home, friends and a timetable (hour kept in `Times["hour"]`, three minutes to the hour); and the lookout on the roof with binoculars, marks on the map and Danny on watch. Rubbish is taken out of the baked pieces and stays away until Nick is 400 m off.
- Who has reached a shop, home or the subway ahead of the clock is not put on the street again until the clock has caught up.

## The long list of 29 December
- **The bus stays where it is left.** While parked it is anchored; its place is saved every time it stops. Only one that sinks in the harbor comes back to the yard, for $300.
- **Everybody at once.** On foot behind a car, truck or motorcycle within 20 m of the bus: F moves all the living in it to the back of the bus, as many as fit (35). Needs the steel wall.
- **From the wheel to the back.** E at the wheel stands Nick up beside the seat; there is no F any more, neither at the wheel nor at the door. The front seats are narrower (`Tools/busfront.py`, `Tools/editor/busfront.py`), so there is room to stand between them.
- **Curbs as full as they were:** 9 of 10 parking places taken, kinds by the old weights, neighbours by the old rule (`ADHCity::InWay`). Traffic no longer takes parked cars away. A place whose car was taken fills again after 15 minutes (not in a shared game).
- **Three wrecks stand for sale in Level E and Phase Two** (`ADHDeep::Sales`), to be bought at the car or from the man with the keys.
- **The walk clip carries the body 1.2 m and starts over.** Its way is taken out as soon as it counts at all (`P.Pin`); "Cool" is a walk too and never a way to stand.
- **The platforms have people again** (`UDHBelow`, from `under_life.gd`): a clerk at every booth, people who wait, ride, get on and off and come down from the street, the drummer (Mercer St, Columbia Av), the preacher (Orchard Av), chess (River Road), the pickpocket, R. Hollis and the briefcase, the trader and the sleepers at Clay St, where no train stops. Not brought over: tokens, rats on the track, the two regulars on their benches.
- **A towed car follows the road:** its pitch comes from the height of the hook and of the road under its free axle.
- **Nobody jumps away from Nick's car unless he honks** (H). Other cars are still dodged.
- **People he has knocked out can be seen where he puts them:** side by side in an open truck bed, two on the back seat of a car; only the rest go in the trunk, and vans and box trucks stay closed.
- **A car knocks down whoever its bumper touches.** Before, the body was pushed along, which nobody saw while everyone jumped away.
- **Side door.** Cut into the empty wall beside the cell, with steps that come down when the bus is parked. The bus also has the garage's safe (one safe, two doors) and a blanket for the dog.
- **Textures that depend on the place in the world** slid over anything that moved. Parts that hang on something moving use `M_SurfaceAlong`, which counts from the object.
- **Slits below the street.** `tools/scan` walks every reachable place and shoots rays; whatever sees nothing gets a small piece of concrete behind it (`tools/mend.py`, meshes `C_D9000`..). They have no collision and never stand in sight of anything else. Tunnels also load 280 m ahead instead of 130.
- **The alley.** The doors of five shops were put up at the origin of the world, which is the home alley; now they hang in their shops and swing. The invisible wall was the toll gate's box, waiting at the origin until it was needed.
- **Motorcycles** go onto the tow truck and into pickups, vans, trucks and the bus wherever they fit, as in the original.
- **Towed cars** were moved by teleport each frame, which left them without motion for the anti-aliasing: they smeared.
- **Thrown off a motorcycle** the body no longer drags its own anchor away; whoever does fall out of the world is put back where he last stood.

## Vehicles with the bus, lights, pockets, seats (28 December 2026)

- **What he brings stays.** Up to sixteen cars and motorcycles that stand within 60 m of the bus, hang on its hitch or rack, or lie in something there are noted in the save (`camp`) and stand there again the next time, stolen ones too. One that he parks elsewhere leaves the list. Owned cars and the truck that stand in the yard stay the yard's.
- **Lights outside the bus.** Free, off at first: dim (about as much as the amber lamps in the stripping lot), then floodlights, then off. The switch is by the walk-in door, inside and out.
- **Pockets** as in the original: G, six things, ten with the belt pouch. Sold at the diner, the bar, the pawnshop, the clothes shop and the machine by the dryers. Food at the diner no longer always heals fully: it depends on what he orders.
- **Out of a moving car** at any speed, as in the original; the car rolls on. Off a motorcycle he falls.
- **Seats.** People were set down by a fixed offset. Now the hips go to the seat and the head stays under the roof, for all 49 kinds of car.
- **Yards.** The places come from the original (`Content/Data/people.json`): 5, 9 or 12 people by quality, never in sight when they appear.
- **The tow truck** is dark red over cream again.

## Hands on the cars, the bus as a place to pay, Danny's way round (after 6.0.0)
- **Doors and lids** are cut out of the car meshes by `Tools/cuts.py` (the tag of a piece is in the red of its points) and brought in by `Tools/editor/cuts.py`. A car stays one mesh until something is opened; then the shell and the pieces take its place, with the same materials, until all is shut.
- **Where people lie** (`DHHaul`) is the original's `haul.gd` and `limp.gd`: bed, back, back seat, front seat, as many as the measures of the car allow. The pose is worked out once, fitted into the walls of the car, and swung into from the shoulder.
- **Feet in cars** are put on the floor, 0.25 m under the seat. **Bodies hit by a car** have loose, one-way joints (`Tools/editor/limber.py`), and leave with the legs first.
- **Danny's way** (`DHWay`) is the original's `wayfinder.gd`; it knows slopes and won't step where there is no ground. Only after two tries is he put past what he is caught in.
- **Ransom at the bus**: Danny walks people out one after the other, whether the player is inside, near, or gone.
- **Manholes** can be used without the bus. Covers over the rails lead straight down; any other one leads through a drain to the nearest.
- **From a car into the bus**: Danny, when he is with the bus or along, empties any car that is left standing within 20 m of it, one person at a time. He lets go of it the moment somebody gets in. F behind the car still moves everybody at once.
- **The hole in the subway wall** for the passage is walled up (`C_E0002`, set "plug") until the passage is dug; before, you could see out of the world through it.

## The subway, people, and what blows leave behind (30 December 2026)
- **Trains** are the original's: solid cars one walks into, doors that wait for whoever stands in them, everything loose inside is carried along, and a driver who brakes for whoever is on the rails. The timetable holds again as soon as nobody is below.
- **The money car** goes round by itself in Free Roam: seven minutes after the start, half an hour after it was last robbed or let go. The old list of steps stays for LAN games and tests.
- **The map below the street** is a sheet of its own with every car of every train; V switches to the city.
- **Flung through the ceiling:** the harbour counted as water down to 15 m, so the rooms under the docks were "in the river" and Nick swam up. It now ends at 5 m. His movement also no longer turns being pushed out of a wall into speed.
- **Blows from behind the guard** are allowed; the original didn't.
- **Whoever is hit hits back**, by fist always, else by nerve.
- **Pick-ups at the bus:** one car takes up to three people before it leaves; they jog, and it drives faster.
- **The second tow truck:** one that is with the bus is that truck; no other appears at the yard. Copies that are already in a save are kept.
- **Lights** go off when Nick gets out.
- **Dents, cracked glass and dead lamps** are kept per car (eight dents, four blows) and saved.

## Solid things nobody sees, parked cars, the motorcycle, the updater (30 December 2026, 6.1.0)
- The pier's side walls began 11 m too early and stood unseen across the waterfront road at x = -118 and 118. They now begin at the harbour wall. The harbour wall itself was solid but not drawn beside the pier (118 to 128, -136 to -118): it is drawn now. `-Act=camp -Part=36 -From=x:y -To=x:y` walks a grid and names everything solid that has no picture; the streets from -260 to 260 are clean.
- Cars that touch or stand in one another are let apart gently: push-out speed 4 m/s at most for the whole world, no car leaves a blow faster than whoever came into it, and saved cars that overlap are nudged clear before they are put down. 1.5 m/s was tried and made cars climb each other.
- The motorcycle goes down only when there is something there: a wall, a car, a person. Any other jolt (a seam, an edge in the road) is ridden over. The log names what it hit.
- The updater works like the first version's: it asks GitHub for the latest release, says so on the title screen, and does nothing until told to. It uses Windows' own curl, certutil and tar. The download is checked against GitHub's checksum. `swap.ps1` moves the old files aside after the game has closed and puts them back if anything is in the way. It needs a release asset called `DeadHook-<version>-Windows.zip` with a folder `Dead Hook` in it, in the repo named in `DefaultGame.ini`.

## Fuller streets, the finder, the wide passage, the curves (31 December 2026)
- **Nothing is offered through a wall or a floor** (`ADHNick::Clear`): every offer knows the place it is about, and is dropped when something fixed stands between it and Nick. In tests the log names what it drops ("HIDDEN ..."). A thick thing such as the shelf is measured to its middle.
- **The finder** (`DHFinder`), on the computer at the base and in the bus, lists the types of car; up to twelve parked ones can be marked. What it names really stands there, and the mark goes when the car is taken.
- **Parking garages** are the blocks of kind 4: 13 in the city, nearly two thirds of the stalls taken. The nearest is in the list of the map.
- **The edge of the map** is closed between the buildings by solid walls (`DHEdge`).
- **The passage from the garage to the trains** is the original's wide one (`tools/tunnel.py`; exported by the original's `ue_tunnel` scene). A motorcycle under the player is steered gently round its corners, unless the player holds against it.
- **The curves of the subway** have a round bank along the outer wall (`DHBend`), up to 80 degrees. Only motorcycles and the camera feel it. In it the speed is kept; the rider is never drawn leaning more than 48 degrees from the surface. Not in the original: asked for.
- **Vans, minivan, delivery truck, ambulance** have longer and taller fronts than the original's (`tools/vans.py`). Asked for.
- **Damage:** a dent is one broad, smooth hollow with at most one fold, scraped along; it begins softly, since a hard edge drew a ring. Bullets make holes, not dents.
- **Wrecks that were picked clean** in the lots lack hood, engine, doors, wheels, lamps and glass.
- **A pick-up** is done at once; Danny stays within reach while people are loaded; a stolen police car's siren is off until L.
