# The Sims 2: Castaway (PS2) decompilation

A hobby reverse-engineering project for the US PS2 build, `SLUS_216.64`. The goal is C++ source that rebuilds the original binary, and later a native PC version.

**This repo contains no game data.** You need your own copy of the game. `pkg/target.sha1` holds the checksum of the expected executable.

## Status

- 7,737 of 13,231 functions are named, each with a confidence tier.
- Structs are recovered for `CasSimDescription`, `SimBodyPart` and its subclasses.
- 10,156 functions are matched byte for byte (2,384,504 bytes, 64.09% of the code). 9,691 are hand-written game code: Create-a-Sim (`CasSimDescription`, `SimBodyPart` and its 15 subclasses, the model and texture parts, `CasUtils`), the behaviour tree interpreter (`TreeSim`, `TreeStack`, `Behavior`), the primitives matched so far, the routing state handlers, the family inventory and its four item classes (every slot of their vtables is checked), the user's pick-up, place and delete checks, an object's set-up, footprint, armour, room score, chair facing, wall adjacency, reset and cleanup, age, the object hierarchy, placing and picking up, containment, what blocks a tile, what an object may overlap, where a good spot for it is, how its slots are loaded and how an object is saved, the Sim animators (adult, boar and chimp) with their route speeds and doorway handling, the Sim's own reset, load, damage and room tracking, its Sim-type tests, motives and routing helpers, neighbours and their relations, the game clock, the random number generator, the sound effect, music and sound system classes, houses, the tree tables' entries and ads, families and relationships (every slot of `Family` and `RelMatrix` named from the Wii), the world's tile grids and walls, the object module and object folder, rooms' change notices, the `ReconBuffer` save stream, the resource file classes (`iResFile`, `ChainResFile`, `SeqResFile`), goal unlocks, plans and their unlocking, lots, the tree tables' quick data and the object-data factories, the behaviour trees' loading, the resource lookups, the string buffers, the object function tables, the simulator's event listeners, and outside the simulator the game's state machines and states, the cursor-mode interactors and their manipulators, the Flash player's XML parser, the UI's base class and its targets' destructors, dialogs, keyboard and memory-card screens, the Create-a-Sim event listener and Create-a-Sim screens, the interaction menu, the HUD, the crafting screen and fire code, the UI's command, update, draw and sound tables, the save, main-menu and credits screens, the sequence manager, shared helpers, cursor, screen manager, router and reflow commands, the shop catalog entries and plaza shops, many UI screens' variable handlers, the global data lookups, live mode and loading, the resource classes and their managers, the type information and factories of the streamable resources, the graphics manager, the 16-bit string functions and `EString`, the menu pane items, the heap, threads, semaphores, mutexes, the background thread, the application object, the resource prefetcher, windows, the controller filters, and the Apt player's values, objects, arrays and script functions, the base library's containers, maths, decompressors and strings, the fonts, shaders, models, animations and characters, the trip code and its list of ways between lots, the weather clock, the camera and its director, the plumb bob, the Sim cache, the mid-lot instances, the sequence manager, the build and buy tools and their callbacks, the inventory screen, the sound players, the object module, neighbourhoods and their save file, the game's string classes, the graphics manager's frames and display lists, the effects manager, the file layer, the object variables, the audio tracks, how the next weather is chosen, the house and its name, the unlock display and picture-in-picture, the Create-a-Family and personality screens' text, EA's string class `EAString` and the Apt player's hash table, action handlers and context lookup, shaders and the particle emitters, the resource prefetch file, the sound caches and portals, the static models and wall parts, the state machine, the virtual functions of everything placed in a level, loading a house, the fades and colour quantizers, the animation controller's tracks, the simulator's clock and undo, the sound tracks, the object selectors, the string sets, the passive influences, the direct and ray interactors' updates, the Sims' idle animations, the Apt player's movie clips, garbage collector, XML and date classes and most of its script actions, the weather, the printf formatter, the heap allocator, the frame effects, the texture compositing and character images, the interaction menu's building, the state machines' updates, most UI screens' constructors, and the game's copies of EASTL's vector, map, sort and heap functions and of EA's TArray. The other 465 are functions of one to four instructions in 94 classes across the game, generated from patterns; for those a match confirms the code but not the name. The rest is still undecompiled.
- BHAV instructions are decoded: [docs/formats/bhav.md](docs/formats/bhav.md) has the format, the primitive table, the expression operators, all 69 operand scopes, tree constants and the semi-global link, and `tools/bhav.py` tests the format on every tree on the disc.
- The compiler for the Create-a-Sim code is SN Systems ee-gcc 2.95.3 build 1.36 at `-O2 -G0 -fno-rtti -fno-exceptions`, with SN's own assembler. The exact assembler build isn't available, so one of its behaviours, the padding of very short loops, is reproduced by `tools/asm_filter.py` (see HANDOFF.md). The Apt library (the Flash player) was built with other tools: the same compiler with `-mvu0-use-vf0-vf31`, and GNU `as`.
- A full rebuild links all of those functions in place of their assembly and reproduces the game's checksum. Five of them are linked under an exception, a weaker check on one constant each ([rebuild/README.md](rebuild/README.md)). String literals and jump tables are checked against the game's copies. The data sections are still raw binary.

## Where to start

- [HANDOFF.md](HANDOFF.md): project goals, rules, findings and next steps.
- [pkg/README.md](pkg/README.md): setting up Ghidra and applying the names.
- [docs/STANDARDS.md](docs/STANDARDS.md): how code is written, checked and kept safe to publish.

## Checking the decompiled code

`tools/verify.py` builds `src/` with the game's compiler and compares each function with your copy of the game. It needs WSL with Wine, the compiler from decompme/compilers, and the game executable; [docs/STANDARDS.md](docs/STANDARDS.md) has the command.

`tools/verify_vtables.py` checks names: each class's declared virtual functions must sit in the same vtable slots as in the game. It confirms 7,053 slots across 466 classes.

`rebuild/rebuild.py` goes further: it links the C++ into a complete executable and checks its SHA-1. [rebuild/README.md](rebuild/README.md) has the setup.

## Reading the game's assets

`tools/arc.py` lists and extracts the disc's `.ARC` archives, `tools/texture.py` turns all 13,249 textures into PNGs, `tools/model.py` turns all 2,404 models into OBJ files with their materials and textures, `tools/skeleton.py` reads the 338 character skeletons, `tools/anim.py` decodes all 3,104 animations, `tools/gltf.py` exports models as binary glTF with their rigs and animations, ready for Godot or Blender, and `tools/sim.py` assembles a whole Sim with its skin, clothing, face, hair and body shape. `tools/audio.py`, `movie.py`, `font.py` and `gamedata.py` cover sound, video, fonts and the game's data tables, and `tools/livecheck.py` compares all this with the game running in PCSX2. They read your own disc image in place and use only the standard library. [docs/ASSET_FORMATS.md](docs/ASSET_FORMATS.md) describes the formats and what's still unknown. What they extract is game data, so keep it out of the repo.

## Credits

Function names come from the symbol table in [simdecomp/ts2c](https://github.com/simdecomp/ts2c), a decompilation of the Wii build. This project wouldn't have got far without that work.

PS2 analysis uses [Ghidra](https://github.com/NationalSecurityAgency/ghidra) and [ghidra-emotionengine-reloaded](https://github.com/chaoticgd/ghidra-emotionengine-reloaded). Compiler builds for testing come from [decompme/compilers](https://github.com/decompme/compilers).

## License

The original tools and docs are under the [MIT License](LICENSE). That doesn't cover the game or anything derived from it, or third-party material such as the ts2c symbol names.

The Sims is a trademark of Electronic Arts. This project isn't affiliated with or endorsed by EA.
