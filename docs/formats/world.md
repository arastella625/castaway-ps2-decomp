# World and data formats

Agent `world`. Everything here was read from the Wii assembly and then tested on the bytes of the
US PS2 disc. `tools/gamedata.py check <iso>` repeats every whole-archive test below, each with a
negative control, and ends with "all checks pass". All values are little-endian unless stated.

Labels: **proven** means a whole-data test passes and a wrong rule fails it. **Code** means it was
read from the Wii code and the PS2 bytes fit, but nothing tested its effect. **Likely** and **open**
mean what they say.

## What a Godot port needs, in order

1. **Name hash and the ARC tables.** Every cross-reference in the game is a hash of a name. The ARC
   tables are enough; the `.IND` files add nothing a port needs except sample rates.
2. **Model scale.** One float per model. Without it nothing but characters has the right size.
   `tools/gltf.py` and `tools/model.py` should apply it. Details below.
3. **`LEVELS.ARC`.** Terrain, every scattered plant and rock, and the build and placement grids.
   Decoded, except for how models with a rig get sized.
4. **`CreateASim`.** The clothing database, costumes and body part tables. Decoded; `sim.py` can
   drop its name guessing.
5. **`DEFAULT.NGH`.** This is where placed game objects are: the lot file holds none. Sections and
   the object type lists are decoded, and so are the positions in `ObjM`: `tools/placed.py` reads
   them and can write a lot with its objects. `Arry` (floors, walls, tile flags) is still open.
6. **`SimsObjects`, `SimsTiles`, `world`.** Object definitions, wall and floor tiles, lighting and
   weather. Tables read, most columns unnamed.
7. **`EDITHTRE`.** Object behaviour: 5,396 SimAntics BHAVs. Chunks and instruction fields decoded; see [bhav.md](bhav.md). This
   is needed for gameplay, not for showing a lot, and needs a VM, so it comes last.
8. **Not needed:** `DATASETS` (copies of other archives, useful only as preload lists) and the
   `.IND` files.

## Name hash

**Proven** on all 37,911 entries in all 23 archives, 0 wrong.

`EResourceManager::CalcId` returns 0 for null or `undefined` (compared without case), and otherwise
calls `EChecksum::ComputeSymbol`. That's reflected CRC-32 (polynomial 0xEDB88320, final inversion)
over folded bytes:

- `a`-`z` become upper case. `A`-`Z` and `0`-`9` stay. **Everything else becomes `_`.**
- If the first character is a digit, the CRC starts as if a `_` came first. The code writes this as
  `table[0xA0] ^ 0x00FFFFFF`.

Controls: plain CRC-32 misses 37,869 names, dropping the digit rule misses 93, and dropping the
`_` rule misses 1,657. So `a-b` and `a_b` collide, as well as `cliffLush` and `clifflush`.

A separate hash: **class keys** in object streams (below) are plain CRC-32 of the class name, case
kept, from `ETypeInfo::Register`. **Proven** on the 5 classes that occur.

## INDEX.IND and INDEX1.IND

**Proven:** all 23 records equal their archive's table exactly, in order: hash, position and size.

The game opens both at start (`allocateGlobalIndex`) so it can find anything without reading the
archive tables. `INDEX.IND` has 21 records and `INDEX1.IND` has `Movies` and `AudioStreams`.

| Type | Meaning |
|---|---|
| u32 | Count of offsets, less one: 2 per record (42, or 4) |
| u32[] | Offsets: name, record, name, record, ..., then the file size |

A record's name is the manager's name. Its first 8 letters upper-cased give the archive:
`AudioStreams` is `AUDIOSTR.ARC`. A record:

| Type | Meaning |
|---|---|
| u32 | 0 marks this long form. `LookupId` also accepts a short form with the count here |
| u32 | Entries |
| u32 | Record size |
| u32 | Low half 1. High half is bytes of extra data per entry: 0, or 4 for `Samples` |
| u32 | Size of the tail: 0, or 320 for `Samples` |
| u32[] | Hashes, sorted |
| (u32, u32)[] | Position and size |
| u32[] | Extra word per entry, `Samples` only |
| bytes | Tail, `Samples` only |

**This is the missing header for audio.** `SAMPLES.ARC` entries have no header of their own. The
tail is five 64-byte `VAGp` headers named `generic NNNNN Hz`: 24000, 22050, 12000, 44100 and
11025. In the extra word:

- Low 24 bits: the length of the sound data. **Proven:** on all 7,656 it's 64 to 112 bytes less than
  the entry's size, which is padding.
- Bits 24-30: 0 to 4 on every entry, so an index into those headers. **Likely**; rates weren't
  tested against audio.
- Bit 31: open. Set on 144 entries, but on only 36 of the 417 names with `loop`, so it isn't simply "loops".

## DATASETS

**Proven:** all 693 parse to the last byte, and all 15,774 items inside are byte-for-byte copies of
the entry with the same hash in their own archive. None differ and none are missing.

So these are **not behaviour data**, as the task supposed: they're preload bundles, laid out for one
seek. The port can skip them. They are useful as a list of what a lot or object loads.

`ERDataset::Load`. The header is `EDataHeader`: version 10, tag `TSTD`, -1, name size, name, bytes
left. Then a char[64] name, a u32 item count, and per item:

| Type | Meaning |
|---|---|
| char[32] | Manager name: `Textures`, `Models`, `Datasets` and so on |
| u32 | Name hash |
| u32 | Size |
| u32 | Padding bytes to skip, so data lands on a 2048 or 4096 boundary |
| bytes | The resource file, unchanged |

Kinds found: Shaders 3,703, Textures 3,608, SoundEvents 2,273, Animations 1,613, Models 1,507,
EdithTreeSets 1,381, Datasets 818, Characters 520, EffectsAttachments 207, Flashes 68,
SocialAnimationSets 37, Levels 34, SoundTrackDatas 4, Fonts 1. A dataset can hold other datasets.

## EDITHTRE: object behaviour

**Proven:** all 694 walk to the last byte: 5,396 BHAVs and 61,593 instructions, and every BHAV's
size is exactly its header plus 12 bytes per instruction.

`EREdithTreeSet::Load`. Header version 3, tag `HTDE`, -1, name, bytes left. Then a real Maxis IFF
file: the 64-byte banner `IFF FILE 2.5:TYPE FOLLOWED BY SIZE`, then chunks:

| Type | Meaning |
|---|---|
| char[4] | Type. Only `BHAV` occurs |
| u32 **big-endian** | Size, including these 76 bytes |
| u16 **big-endian** | Id |
| u16 | Flags |
| char[64] | Name, like `Function - Init` |

BHAV body, little-endian: u16 signature (0x8002 on 5,390; 0x8001 and 0x8000 on 3 each), u16
instruction count, 8 more header bytes, then instructions. An instruction is u16 opcode, u8 true
target, u8 false target and 8 operand bytes. **Proven**: `tools/bhav.py` tests this on every tree,
and the interpreter is matched. 587 different opcodes occur, the most common being 2, Expression
(36,093 uses). The set's name matches the object's `ResFile` row (below). What the instructions
mean is in [bhav.md](bhav.md).

## Model scale: how objects get their true size

**Proven.** This closes the open question. The doc's statement that models have "no scale of their
own" is wrong: there's a float in every model header, at the place `ERModel::LoadFromFile` reads
into `+0x70`.

    metres = stored integer x model scale

The header after the `n+0` size field is: u32, 48 bytes, u8, a u32 count of 64-byte records, then
counted arrays of BSplineVolume, ENDummy, ENCamera and SimsLightInfo, then u8, **f32 scale**, u32
submodel count. With empty arrays the scale is at n+0x4E, just before the n+0x52 the doc already has.

Array items:

| Item | Layout |
|---|---|
| BSplineVolume | u32 version 0, char[128], 5 x u32 (open, x, y, z, frames), then frames x x x y x z x 12 bytes if frames > 1 |
| ENDummy | u32 0, char[64], u32, u32 n, n x 80 bytes |
| ENCamera | u32 0, char[64], u32, u32 n, n x 96 bytes |
| SimsLightInfo | 28 bytes |

Tests:

- All 2,404 models walk to a scale that's an exact power of two, from 2^-21 to 2^-5, or 1.0 on the 21
  models with an empty box.
- **All 1,235 models with geometry not at 1/4096 have a largest coordinate between 16,384 and
  32,768.** So the exporter picked the scale to fill the 16-bit range. Real size was then rounded to
  fit, which is why sizes looked random.
- All 33 lots: the union of the lot's float bounds equals the model's box times its scale, within 1
  cm. With twice the scale, 0 of 33 fit. The float bounds were written separately, in metres.
- All 868 `af_` and `am_` models are at 1/4096. So are 280 others, mostly props and trees that fit
  in that range or share rigs. 4096 per metre was never a character rule, just the common value.

Sizes in metres (x, y, z): `doorStylishDoor1` 1.00 x 0.13 x 3.00, one tile wide and full wall height.
`bambooWorkbench` 1.43 x 0.91 x 1.33. `isHamResource` 0.38 x 0.50 x 0.32. `icon_simoleon_x_x` 0.58 x
0.06 x 1.00. `torch` 0.09 x 0.09 x 0.47. `skydome` 1,238 across. The end of the file holds, in stored
units: sphere (4 floats), a box (6), a second box (6), then 7 flag bytes, 71 bytes in all. The second
box is the whole-number range of the vertices.

**Code:** `EIStaticModel` and `EMidLotInstance` apply this as a uniform scale on the draw matrix.
That was read on Wii only. The PS2 bytes prove the numbers, not the PS2 draw path, though the bounds
test shows they mean the same thing there.

## Save streams: ReconBuffer

**Proven** from the matched `ReconBuffer` functions (`common/ReconBuffer.cpp`); the save files
themselves are not tested against this yet.

The buffer has three modes (+0xC): 0 reads, 1 writes, 2 only measures, moving the offset (+0x8) on.
Uncompressed, `Recon8`, `Recon16` and `Recon32` copy 1, 2 or 4 bytes a value, reversed when the
swap flag (+0x10) is set; `ReconFloat` streams a float's bits as `Recon32`, `ReconInt` calls
`Recon32`, and `ReconBool` streams the bool as one signed byte. Compressed (+0x18), every value
goes through `ReconCmprInt` as an int, with one packing scheme for each width (`scheme8`,
`scheme16`, `scheme32`; their layout is open).

Marks link the stream: `ReconMark` writes, at the previous mark, the offset of this one (4 bytes,
swapped like the values), leaves 4 zero bytes for the next link, and skips them; reading, it loads
the next mark's offset there. `ReadToNextMark` jumps the read offset to it, so a reader can skip
data it doesn't understand. In compressed mode both first drop the bits in hand (`PadBits`).

## Object streams

`EStream::ReadStructure`, used by lots. **Proven** on all 33.

| Type | Meaning |
|---|---|
| u32 | Number of objects. 0 is a null pointer |
| per class | u32 key, u16 version, u32 count, until the counts add up |
| per object | Its `Read`, then one byte, always 0xB7 |
| u32 | Index of the root object |

A pointer inside the stream is a u32: 0 for null, otherwise object index + 1. A class's version is
set from this table and each `Read` checks it, so files carry the version they need. That's why
lots "have no common header".

## LEVELS.ARC: lots

**Proven:** all 33 parse to the last byte, and the name inside equals the entry's name. Every lot
is laid out the same way.

`ERLevel::AllocAndLoadLevel` reads a u32 (the position of the tail, always file size - 8), the
stream, then a final u32 of 0. Classes: `EInstance` v1, `EStorable` v0, `EResource` v0 (no objects,
just versions), then 1 to 3 `EIStaticSubModel` v0 and one `ERLevel` v7, which is the root.

**A lot places terrain and scenery. It places no game objects.** Those are in `DEFAULT.NGH`.

`EIStaticSubModel`, the terrain:

| Type | Meaning |
|---|---|
| u32 | Flags, 0 on all |
| u32 | Level pointer |
| u32 | Bound tree pointer, 0 on all |
| u32 | 15 on all; open |
| f32 x 6 | Bounds in metres: min, max |
| u32 | Model hash: the lot's model of the same name, `lot_26` in MODELS |
| u32 | Submodel index |
| f32 x 4 | Bounding sphere |

No transform: terrain is already in lot space, in metres after scaling. `model.submodels` splits a
model's meshes by submodel. Each is a run of mesh records, and `ESubModel::Read` puts a u32, a counted
list of 28-byte quadtree nodes and a u32 mesh count just before the first. **Proven:** the bounds here
are the exact box of those meshes on all 63 lot submodels, which `placed.py check` tests.

`ERLevel` v7:

| Type | Meaning |
|---|---|
| char[] | Name, NUL-terminated |
| u32 | File version, 47 on all. `>= 39` adds mid-lot objects, `>= 40` adds the grids |
| u32 x 3 | 0 on all |
| u32 | Instance tree size, 0 on all |
| u32 | Open: 1 on `casroom_01` and `worldmap`, else 0 |
| u32 + refs | Submodel list 1, empty on all |
| u32 x 2 | 0 on all |
| u32 + refs | Submodel list 2: `ERLevel +0x2AD1C` on Wii. Empty on all 33 levels. Only this list fades |
| u32 + refs | Submodel list 3: Wii `+0x2AF7C`. The floor Sims stand on, never drawn |
| u32 + refs | Instance list: what's drawn. A lot's submodels are split between this and list 3 |
| u32, then items | Mid-lot objects |
| grid x 3 | Tile grids |

The lists sort a lot's submodels into groups. References count from 1 in file order. **Proven**, from
the stream order in `ERLevel::Read`: lists 2 and 3 are separate arrays, and an earlier version of this
page mixed them up. The instance list goes in the array `Draw` and
`DrawOuterLotInstancesWithShadow` walk. See "How ground is drawn" for list 3. `placed.py lot` writes it
as a separate node, `lot_24 floor`.

### Mid-lot objects

`MidLotObject`, 60 bytes, 6,284 in all. Every one names a real resource. This is the scenery: grass,
ferns, trees, rocks, sky, clouds, fog planes and particle anchors.

| Type | Meaning |
|---|---|
| f32 x 3 | Position in metres. 5,692 of 6,284 lie within 1 m of the lot's bounds; the rest are scenery beyond it |
| f32 x 3 | Rotation in **degrees** |
| f32 x 3 | Scale |
| u32 | Character (rig) hash, or 0; set on 2,609 |
| u32 | Model hash |
| u32 | Animation hash |
| u32 | Flags (0, 9, 257 and a few others); the magic cookie, open |
| u32 x 2 | 0 on all |

**Code**, from `EMidLotInstance::Init` and `SetupModel`:

    quaternion = SetEuler(rotation in radians) = Qz * Qy * Qx, X applied first
    matrix = rotation, then PreScale(scale), then PostTranslate(position)
    if character hash == 0: PreScale(model scale)

So **scale here multiplies the model's own scale**. `placed.py lot` follows this, and `lot_01`
looks right by eye: cliffs, palms and plants sit as a coherent cove. That is **likely**, not a test.
The wind plants are the 2,272 with rig `windyPlantSkel`.

### Tile grids

Three `BitArray2D`: u16 (1 on all), u8 x offset, u8 y offset, u8 width, u8 height, then
`ceil(width / 8) x height` bytes, low bit first. Outside the rectangle a bit reads as 0.

**Code**, from `cFixedWorld::Load`, which folds them into per-tile flags. It calls `Get(y, x)`, so
the grid's first axis is tile Y:

| Grid | Effect |
|---|---|
| 0 | Sets flag 0x01 |
| 1 | Clears flags 0x10 and 0x20, which the load otherwise sets on every tile |
| 2 | Sets flag 0x80 |

`IsBuildable` is 0x01 set and neither 0x20 nor 0x80. `IsPlaceable` is neither 0x20 nor 0x80. So grid
0 is where you can build, grid 1 where you can place, and grid 2 an exclusion. Lots are up to 63 by
63 tiles. `### Arry` below tests these meanings against the stored flags and the objects.

### The world in memory

**Proven** on PS2 by the matched functions named here (`core/FixedWorld.cpp`, `core/TileWalls.cpp`,
`core/RoomManager.cpp`, `core/ObjectModule.cpp`).

`cFixedWorld` holds the lot size at +0x10 (x) and +0x14 (y), then four per-tile grids. Each is a
Wii `cArray<T>`: Y size at +4, X size at +8, row pointers by x at +0xC, so a tile is `rows[x][y]`
with x and y read through the out-of-line `CTilePt::GetX` and `GetY`.

| Offset | Grid | Element | Read by |
|---|---|---|---|
| +0x18 | floor | u8 | `SetFloor` (returns the old value, writes only on a change) |
| +0x1C | room | u16 | `GetRoom` (0 when the grid doesn't exist yet or the tile is off it), `SetRoom` |
| +0x20 | flags | u8 | `IsOutside` (bit 2), `HasRoof` (bit 3) |
| +0x24 | walls | 8 bytes | `HasWalls` (byte 0 non-zero), `GetWallStorage` |

`OutOfGrid` is true outside 0 to size - 1 on either axis; `OutOfBounds` also counts the edge row and
column as out. `GetMaxSize` is 0x40.

`TileWalls`, the 0x40-byte form `GetWall` returns: word 0 holds the segment bits. `HasWall(segment)`
needs every bit of the segment, `HasWall()` any, `HasDiagonal` bits 0x30. Fence styles are 2, 0xC,
0xD, 0xE and 0x10 (the inlined `IsFenceStyle` in `HasWallNotFence` and `HasFenceNotWall`); what
each looks like is open.

`ObjectModule` keeps which object stands on each tile in a 64 by 64 grid of s16 at +0x30
(`GetTileObjectID`, 0 off the grid; `SetTileObjectID` ignores tiles outside it), and a word per
object ID at +0x18: the idle status in the low half and the Sim flags (2 independent, 4 error,
8 autonomous) shifted up 16.

Rooms: `RoomManager` +0 is an `eastl::map<u16, Room *>`. A score or lighting change sets the room's
dirty word (+0x8C), or every used room's (used is +0x3C), and the manager's (+0x38). On PS2 the
score and lighting notices are the same code.

## DEFAULT.NGH: placed objects

**Proven** for sections, chunks, `objt` and the `ObjM` and `Arry` streams.

The starting save, on the disc root and outside any archive. Sections sit on 2048-byte boundaries:

| Type | Meaning |
|---|---|
| u32 | Kind: 0, 1, 2 (thumbnails, a different codec) or 3 (a house) |
| u32 | Header size, 0x1C |
| u32 | Size unpacked |
| u32 | Size packed |
| u32 | Checksum |
| u32 | Version, 11 |
| u32 | Items in the section |

Bodies are LZSS: Okumura's, 4096-byte window of zeros, writing from 0xFEE, lengths 3 to 18
(`LZSSCompressor::Decode`). All kind 0, 1 and 3 sections come out at exactly their stated size.

There are 28 house sections, and `urbzui/HouseData` has 28 rows, so **likely** one each. A house
section starts with type tags (reversed), start offsets (which count the header), lengths and u16
ids. All 28 hold the same five chunks:

| Chunk | Id | Meaning |
|---|---|---|
| `Arry` | 11 | `kExtFloorRsrcID`: floor. Starts u32 0, width, height |
| `Arry` | 12 | `kExtWallRsrcID`: walls |
| `Arry` | 8 | `kFlagLayrerRsrcID`: tile flags |
| `objt` | 0 | The object types on the lot |
| `ObjM` | 1 | The objects themselves |

The first word 0 sends `Arry` to `_c2DArray::DoStream`: see `### Arry` below.

`objt` is u32 0, u32 2, `tjbo`, then entries of u32 GUID, 6 x u16 and a name padded to even length,
ending in a zero word. The fifth u16 counts up. **Proven:** 1,134 of 1,135 GUIDs are in
`ObjDefinition`, and flipping one bit finds 0. The one miss is 0x334945B8 in the last house.

### ObjM

`tools/placed.py check` reads all 2,611 objects in the 28 houses. **Proven:** every object ends
exactly on its mark, except two of type 9 that the game throws away, and every house ends on a zero
mark. A stream moved by one byte, a stream cut short, an empty type list and reading every object as
single-tile are all rejected. An earlier version of this page read an extra i32 after the "always 1"
field, which wasn't in the code. The value it kept finding was the attribute count plus a bit, and
every field after it was misread, including the variables.

The chunk is u32 0, a u32 version (0x78 to 0x82), `MjbO`, then a `ReconBuffer` stream from offset 12.
Bits run most significant first within each byte. A compressed integer (`ReconCmprInt`) is:

| Bits | Meaning |
|---|---|
| 1 | 0 means the value is 0, and nothing follows |
| 2 | Index into the widths for this integer size |
| that width | The value, sign-extended |

The widths are 2, 4, 6, 8 for 8-bit integers, 5, 8, 13, 16 for 16-bit, and 6, 11, 21, 32 for 32-bit.

A **mark** drops to a byte boundary and holds a u32 giving the position of the next mark, counted
from offset 12. The reader can skip what it doesn't understand.

| Field | Meaning |
|---|---|
| i8 | Non-zero when the integers below are compressed |
| i16 id, i16 type, repeated | Ends at id 0. Type is a 1-based index into `objt` |
| mark | |
| per object, then a mark | See below. The last mark is 0 |

An object is `cXObject::ReconStream` (`0x213158`, **matched**, with `ReconHeader` and `ReconSlots` (`0x2137D8`) inlined or called as the game does), then one word from `DoStream`. The table is the stream at version 0x78 and later; the version tests are listed after it.

| Field | Meaning |
|---|---|
| 4 x i32 | Footprint: minimum x, minimum y, maximum x, maximum y |
| i32, i32 | Centre y, centre x |
| i32 | Level. 1 on every object |
| i16 | Always 1 |
| i16 count, i16 each | Attributes (scope 0) |
| i16 count, i16 each | Semi-global attributes (scope 2) |
| i16 count, i16 each | Static attributes (scope 0x40) |
| 8 x i16 | Temps |
| i32, i32, i8 | A 72-bit set of variable keys |
| i16 per key set | The variables, lowest key first |
| i32 | Stack frames. 1 on every object |
| i32 | Memory reserved for the stack. 512 on every object |
| frames | See below |
| i32, i32 | Relationships: -1, then 0 entries on every object |
| i16 count, (i16 0, i16 object ID) each | Object slots |
| i16 count, i16 each | Scope 0x1B's array. Empty on every object |
| 6 x i32, i16 | Multi-tile objects only: tile offsets, then the lead tile's ID |
| i32 | `ObjectModule`'s word for this ID: low 16 bits idle status, high 16 Sim flags |

Version tests in `ReconStream`, all **proven** by the match: the level is in from version 0x19; an i16 object ID comes after the level before version 0x2F; the misc flags follow the constant 1 at version 0x37 only; version 0 and below first stream 8 attributes and 0x20 temps. The semi-global attributes are in from 0x63 and the static ones from 0x76. An i16 that is always 0 follows the variables before 0x6A, and the object slots from version 5 (`ReconSlots`). Loading a new object reallocates an array the stream has more entries for; loading into an existing one reads the extra entries into a scratch buffer and keeps only as many as the object has. Loading a new object also clears variable 1 (facing) after the stream. At the end, an object with a sim instance and a non-zero colour index passes the index to the instance.

A stack frame (`StackElem::ReconStream`):

| Field | Meaning |
|---|---|
| i16 | Stack object |
| i16 | Tree ID |
| i16 | Node |
| i8, i8 | Local count, parameter count |
| i16 each | Parameters, then locals |
| i32 | Waiting flag |
| i16 | Whose trees: the owner's saved number from `objt` |

Multi-tile means `ObjDefinition +0x14` is non-zero. A multi-tile object of type 8 is a `cXPortal`, which
has more fields, but no house has one. `objt`'s six u16 are an i32 init tree version, an i32 main tree
version, an i16 saved number and an i16 type.

**Proven, on the 2,608 objects with a definition:** attribute counts all equal `ObjDefinition +0x74` (0
means 8), and 292 fail at `+0x72`. The semi-global and static lists fit the rules in
`docs/formats/bhav.md` except on 319 objects, where they're one shorter (one type's static list is 0
against 1). So the definitions gained an entry after these houses were saved. The game allocates by
the definition, then overlays what's saved, so the rest stay 0.

**Proven:** each object's one stack frame is at node 0 in its main tree, entry point 1 of its
`ObjFnData` (`docs/formats/bhav.md`), on 2,607 of 2,608, and no frame is at entry point 0, 2 or 3. The
exception is one Conch, saved on the semi-global main tree.

Variable 0xB is the object's own ID on all 2,611. Non-zero attributes are on 168 objects, semi-global
ones on 1,488 and static ones on 407. Temps are non-zero on 28. This is what's saved, not what a running
lot ends up with: 2,027 objects reset on load, as `docs/formats/bhav.md` explains.

Positions are in sixteenths of a tile, and a tile is a metre. Controllers such as `The Weather God`
sit at -16, -16, off the lot: 365 objects do, leaving 2,246 on lots.

Variable 1 is the direction, in eighths of a turn, from the code. It's 0 on 1,287 objects and 2, 4 or
6 on 1,322, so placed objects face the four compass directions. "Turning placed models" below has
which way that turns. Variable 0x1D is the room: -5 on the 365 objects off the lot, 0 elsewhere.

**House N is `lot_(N+1)`, counting the first house as 0**, and x and y are not swapped. HouseData's
row 0 is a placeholder, which fits. Objects land on set cells of their lot's grids at a mean of
0.822, and 24 of 28 lots are above 0.75. Pairing with other lots gives 0.40 to 0.50, and swapping x
and y gives 0.479. I found the offset after seeing the data, but the control supports it. Houses 12
and 18 are low, at 0.59 and 0.63, for reasons not found. What each of the three grids means is
in `### Arry`; this score picks the best-fitting grid per lot.

**The last house is the exception.** It reads as `lot_28` by position, but it looks like an older
`lot_27`: grid 1 agrees 0.908 with `lot_27` and 0.467 with `lot_28`. The tools still call it
`lot_28`, so don't pair that level with this house's objects.

The objects have no height. `placed.py lot` drops each onto the terrain's highest surface over its
one-metre cell, which is a stand-in for what the game does and will be wrong on steep ground.

### Neighbourhood: NGBH, NBRS and FAMI

`tools/neighborhood.py check` reads kind 1's 8 chunks. **Proven:** each ends on its exact last byte, and
one data word too few, a byte out of place, a chunk cut short and a byte added are all rejected. All
13 neighbors have a definition, their IDs differ, and all 7 family members are neighbors. `export`
writes them as JSON. Each chunk is u32 0, u32 version 0x82, the tag reversed, then a plain `ReconBuffer`
stream from offset 12, with every field below in file order. Text is either a zero, or 0xFFFE then
UTF-16 to a zero. Narrow text ends in a zero and is padded to even length with 0xCD.

`NGBH`, id 1, from `Neighborhood::DoStream`:

| Type | Meaning |
|---|---|
| i16 x 0x24 | Neighbourhood variables, `SetNeighborhoodVar` |
| text | Name: `Whiskerton` |
| i32 x 2 | `BitFlags` at +0x150 and +0x154: event flags. Both 0 |
| i8 x 0x80 | `GoalUnlock`, below |
| i16 count, i16 each | `PlanManager`: unlocked plans. One, plan 29 |
| i16 count, (i16, i32) each | `LotManager`, lots 1 to 27: flags 1 visited, 2 has a tiki; seconds at last exit |
| i16 | `WhereIsHomeTiki`: -1 on the disc |
| i16 count, i8 each | `LotManager`, transitions 1 up: 1 open, 4 used. `LotToLotTransition::UpdateAvailability` needs 1 and 2 both set before a route is offered for travel |
| (i32, i16, i8, i8) x 100 | `WeatherManager` events |
| i32 x 2, f32 x 4 | Weather state, from version 0x82 |
| i16 count, (i32, i32) each | `LotHelper`: dataset hash and a mask of lots, bit 0 for lot 1 |

**Proven:** `LotHelper` tells the game which datasets a lot's objects need. Taking each entry's dataset
as the `ResFile` row of that name, its lots match where such objects are placed on nearly every test,
and one lot out doesn't: `neighborhood.py check` prints both. 140 of 180 hashes name a `DATASETS` entry.
Lots 1 and 6 start visited, at 32,400 seconds, which is the game's 9:00.

**`GoalUnlock`. Proven**, from `GetUnlockIndex`. These are 128 bytes, indexed by type and number:

| Type | Number | Byte |
|---|---|---|
| 0 book | 1 to 6 | number - 1 |
| 1 page | book x 10 + page, page 1 to 3 | 6 + (book - 1) x 3 + page - 1 |
| 2 goal | book x 100 + page x 10 + goal, goal 1 to 4 | 0x18 + (book - 1) x 12 + (page - 1) x 4 + goal - 1 |
| 2 goal | 1000 up | number - 896 |
| 4 unlock | any | 0x60 + number / 8, as bit number % 8 |

A status is -1 unused, 0 locked, 1 open, 2 satisfied, 3 completed. `ClearGoalsAndUnlocks` starts goals
at 1. For an unlock, `GetStatus` gives the bit. All 34 literal goals in `CompleteGoal` nodes land on used
bytes, and none does with the types moved round. The last byte, 127, doubles as `DoStream`'s sign that
the data is current. `neighborhood.py export` writes `goals` as [type, number, byte, status].

`NBRS`, id 1, is a u32 count, 88, then an i32 present flag before each. 13 are present. A neighbor,
from `Neighbor::DoStream`:

| Type | Meaning |
|---|---|
| narrow text | Name, like `maid` |
| i32 | At +0x14. 0 on all |
| i32 | `Neighbor +0`, the person data version. Non-zero means data words follow. 7 have them |
| i16 x 0x31 | Neighbor data, at +0x6C. Word 0x2C is the Sim type, and 1 is a chimp |
| f32 x 16, twice | At +0x114 and +0x154: motives, by Decomp's reading. All are 0 or 20.0 |
| i16 | ID |
| i32 | GUID |
| relations | `RelMatrixImpl::DoStream`, as in `ObjM`. Empty on all |
| text | Chimps only. It's `Chimp` on 7 |

The game tests `IsChimp` for that text, which needs the Sim type set from the selector, so neighbors
with no data words can have it. All 4 with data words and that text have Sim type 1, and the 3 without it don't. The reader looks for the 0xFFFE instead: any other neighbor's next
word is a 0 or 1 flag.

`FAMI`, 6 chunks. IDs 0, 11, 12, 13 and 18, and 0x4001 for the player's family. `FamilyImpl::DoStream`:

| Type | Meaning |
|---|---|
| i32 | House number |
| i32 | Creation order |
| i32 | Funds |
| i32 | Pet points |
| i32 | House value |
| i32 | Friend count |
| i32 | Flags: 1 phone, 2 baby, 4 just moved in, 8 freeplay, 0x10 finished Create-a-Family |
| u32 count, i32 each | Members: neighbors' GUIDs |
| text | Name, `#house00`. Reading replaces it with the house's real name |
| i16 count | `InventoryItems`. 0 on all, so the tribe starts with nothing |
| i8 | Inventory's ID, 0 on all |
| i32 count, i32 each | 10 words, all 0. **Likely** the tokens ever collected |
| i16 x 0x19 | Player's family only |

**For a port:** the tribe's stock starts empty, so token column 12 gives -1. **Likely** column 16 gives 0.
Column 15 is `GetHarvestTool`: `DoesSimHaveTool` for the tool in columns 3 and 4, looking through the
inventory for the best token of that kind, and 0 if there's none. So it also starts at 0. If column 3 is
0, no tool is needed and the call says yes without setting a tool. **Proven** from the code.

`HOUS`, kind 0, 28 chunks in lot order: u32 0, a version, the tag, then the house's narrow name.
**Proven:** `House::DoStream` reads only that from version 0x5A, and every chunk ends on its last byte.
`neighborhood.py` reads them all. Some names are empty, and the rest are `The Girls' House`.

### Arry

**Proven** for the stream, and for bit 0x10 meaning "not routable". **Likely** for the mesh surface
bit. Other results are labelled below.

`tools/lotgrid.py check` decodes all 84 chunks (ids 8, 11 and 12 in each of 28 houses; there are no
other ids) and each ends on its exact last byte. A stream moved by one or two bytes, cut short, or
with one row too few is rejected on all 84. All 11,073 pad bytes are zero.

From `_c2DArray::DoStream`, reached through `ReadFromDisk` with a plain, uncompressed `ReconBuffer`:

| Type | Meaning |
|---|---|
| u32 | 0. A non-zero first word is a raw form, which no chunk uses |
| i32 | Rows: `GetXSize`, the game's tile X, `placed.py`'s y |
| i32 | Columns: `GetYSize`, the game's tile Y, `placed.py`'s x |
| i32 | Item size: 1, or 8 for walls |
| i32 | 1: packed |
| packets | Until rows x columns x item size bytes are out |

A packet is a u16. Its top bit means a run: one byte follows, repeated by the low 15 bits. Otherwise
the low 15 bits count literal bytes. If the position in the chunk is then odd, one pad byte follows.
Runs work on bytes, not items. Items are row after row.

| Id | Holds |
|---|---|
| 8 | u8 tile flags |
| 11 | u8 floor: 38 on 85,390 tiles, 0 on 6,939 (most on the border), 63 on 2,284, 32 on 19 |
| 12 | 8-byte `TileWallStorage` |

#### Tile flags

| Bit | Meaning | From | Status |
|---|---|---|---|
| 0x01 | Buildable: `IsBuildable` | Grid 0 at load | Code |
| 0x02 | Set on every tile off the array's border. `ComputeRooms` clears it along with 0x04 | All 94,632 tiles | Pattern proven; reader open |
| 0x04 | Outside: `IsOutside`. Set on every tile | All tiles | Code |
| 0x08 | Roofed: `HasRoof`. Never set on disc | `UpdateRoomStyles` | Code |
| 0x10 | **Not routable**, and `TestPlace`'s rule for Sims | Grid 1 at load | Proven |
| 0x20 | Not editable: `MayEditTile`, `IsPlaceable`. With 0x10, blocks non-Sims, except the object with GUID 0x437 | Grid 1 at load | Code |
| 0x40 | Read by `cXPerson::GatherInteractions`. On 32 tiles of `lot_08` | Disc | Open |
| 0x80 | No building or placing: `IsBuildable`, `IsPlaceable`, and `TestPlace`'s rule for chimps and boars | Grid 2 at load | Code |

**The three level grids are this array's flags.** Load replaces those bits on every tile, with the
same logic in the PS2 code at 0x1C4E30 and Wii `cFixedWorld::Load`, so grid 1 alone decides bit 0x10
when a lot loads. `lotgrid.load_flags` does the same.

The bytes back this up. Flags on disc agree with their own lot's grids 0, 1 and 2 at 0.994, 0.977
and 0.974. Other lots give about 0.88, 0.60 and 0.80, and swapping the axes 0.91, 0.66 and 0.84. 0x10
and 0x20 always move together. The rest looks stale, as if the disc's flags were saved from older
grids. **Likely**, not proven, that the grids win in play: Load skips them if the level's grids
aren't ready, and nothing here watched a running game. That the flags were plainly made from grids
is good evidence that they are ready.

#### Routing export

`lotgrid.py routing` writes everything `XRoute` reads from a lot, as JSON by lot: `columns` and `rows`,
`flags` as loaded and `floor` as hex rows, one byte a tile, `walls` as `[x, y, the 8 bytes in hex]` for
each tile that has any, and `wall_edges` as tile pairs. Objects and slots come from `objects.json` and
`slots.py`. **Proven:** the flags give exactly `walkable` on all 28 lots, and bit 0x01 instead matches
on none. Every lot has at most one wall edge, and one edge can't enclose anything, and no placed
object is type 8. So a whole lot is one room. **Proven**, by Decomp: `cFixedWorld::ComputeRooms`
(`0x1C64E8`) gives the border room 0 and floods from ID 0, starting at (1, 1), so an open lot is room 0.
Room IDs count from 0, and 0xFFFB is a diagonal tile holding two rooms, not outside.

#### Where a Sim can walk

`lotgrid.walkable(lot)` gives the tiles with bit 0x10 clear after load. The game tests this bit in
three places:

- `TILEROUTABLE`, for room routing: bit set means no. On PS2 it's `0x1CA948`. `bhav.md`'s Routing
  section says what else a route reads.
- `CollisionMap::IsLocationGood`, for placing: bit clear means yes. If it's set, the caller can ask
  for a mesh test. The same shape is on PS2 near 0x315850.
- `CollisionMap::IsMoveBlocked`, for each step of a move: a ghost ignores the bit. Otherwise a set
  bit blocks, unless the Sim is under direct player control. Then a ray goes down to the outer lot
  mesh, and the move is allowed if the surface it hits has bit 0x10 set. The same shape is on PS2
  near 0x316290. On Wii the function then blocks on a wall that isn't a door or gate.

So the tile answer is exact for autonomous Sims and too strict for the player, who can also stand on
routable mesh over tiles marked blocked. **Likely**, that mesh bit is bit 0x10 of a vertex's position
flags in the lot's model: 82% of vertices with it sit on walkable tiles, against 47% on the wrong
lot and a 42% base rate. I took the bit from the code's mask but tested it after seeing the data,
several other bits score well too, and the PS2 raycast's source of the word wasn't followed. Only
this score supports it.

The data agrees that walkable means walkable, though the code told me what to expect. 82.4% of
on-lot objects stand on walkable tiles, against 41% to 49% on wrong lots, 47.8% with axes swapped and
a 39.7% base rate. The others may be scenery beyond the paths, which wasn't checked. In 20 of 28 lots
the walkable tiles are one connected region. In the rest but `lot_06`, one region holds at least 93%
of them. `lot_06` has two, of 2,814 and 323 tiles.

Not in the tile answer:

- **Objects.** Their footprints block at run time (`CCollisionGrid`). Not decoded here.
- **Scripts.** Wii `TryGenericSimCall` call 51 sets or clears bit 0x10 in a rectangle at an object,
  turned by its direction. Which trees use it, and its number on PS2, are **open**.

#### Walls

Byte 0 is the wall bits, read by `HasWalls`. Byte 1 is placement, bytes 2 and 3 styles, and 4 to 7
patterns (`TileWalls`, from the code). Bit 1 is the edge toward the previous row and bit 2 toward the
previous column. Bits 4 and 8 are those edges seen from the other tile, and 0x10 and 0x20 are
diagonals.

**Proven:** lots have almost no walls. 18 lots (`lot_11` to `lot_28`) hold one edge, between (45, 6)
and (45, 7), and both tiles record it. No other tile has a wall bit, and none has a diagonal. Its
pattern, 0x2A, shows on both sides. So `wall_edges` returns one pair at most, and walls don't shape
the lots. **Likely** inert: the other bytes, non-zero on up to 899 tiles a lot with no wall bit, in
blocks like rows 2 to 22, columns 5 to 21 of `lot_02`. They look left over. **Open:** what the lone
edge is. Patterns stay under `WallTile`'s 95 rows, which fits but isn't a test.

#### Floors

**Open.** 32, 38 and 63 don't index `FloorTile`, which has 5 rows, so `IsGrassAt` is false for those
tiles if the PS2 code matches Wii. No walking code above reads this array.

#### The last house

**Disagreement with "House N is `lot_(N+1)`".** It holds for houses 0 to 26, but house 27 looks like
an older `lot_27`, not `lot_28`. Its flags match `lot_27`'s grid 1 at 0.908 and `lot_28`'s at 0.467,
and 85% of its objects are on `lot_27`'s walkable tiles, while `lot_28` isn't among the top four.
HouseData's rows 1 to 27 are used up by houses 0 to 26, leaving none for it. `read_arrays` still
names it `lot_28`, as `placed.py` does. `walkable` follows `lot_28`'s grid 1, so it's right for that
level, but don't pair that level with this house's objects.

### Stand-ins in `placed.py lot`

These make a lot look right and are **not decoded**:

- **Palm crowns.** `isPalmTreeLeaf` is one frond with its own rig. Scanning the whole disc image
  for its name and hash finds only archive tables and one preload list, and the executable has no
  such string, so how the game attaches leaves to `isPalmTreeTrunk` is **open**. The tool repeats
  the frond nine times at `treeanimate3`, 4.12 m up, lifted 20 degrees. The count and lift are guesses.

The port also blocks tiles under placed objects over 0.5 m tall. Which objects really block is
**open**.

### How ground is drawn

Lots do **not** blend ground textures by vertex alpha. That idea was tested first and failed: `lot_24`'s
ground has no vertex colour at all, and no ground texture but two has any alpha. What a lot has
instead is below.

**Proven, baked brightness.** The fourth byte of a normal is a brightness, 0 to 127, that scales a lit
vertex's RGB and leaves alpha alone. The VU1 routine at 0xD20 does `MULw.xyz vf11, vf11, vf10w` after
adding up the lights, and 1/127 is folded into the light colours first. On Wii,
`SetupTEVStageVertexIntensity` multiplies the rasterised colour by its alpha for the same flag. No
vertex on the disc is over 127. Where two sheets share a vertex they mostly agree on it (651 of 652 on
`lot_15`, 93 of 98 on `lot_01`, about half on `lot_24`), and the two values never add up to a constant,
so it isn't a weight between layers. `lot_01` shows its use: it reaches 127 over the play area and
falls away towards the edges.

**Proven, lit or not.** Bit 8 of the shader word at body + 7 picks where a vertex's colour comes from.
Set, VU1 lights the normal as above. Clear, it copies slot 4 to the GS untouched, as RGBA with 128 as
1.0. Wii tests the same bit. Over all 9,827 meshes on the disc, 7,693 lit ones have normals, 531 unlit
ones have slot 4, and none is unlit without it. 1,575 use multi-shaders, which this doesn't read. **Open:**
28 meshes are lit with no normals, all roof fringes and walls of the `connect_west` family and one
`am_lb_shsisal_sr`. None is on a lot.

**Proven, a second pass.** Most ground shaders have two passes. The second is `terrain_grass_noise_detail`
or similar with ALPHA 0x64, so `mix(first pass, second pass, FIX / 128)`, FIX being 12 to 32 on ground (96 on `new_sand`, which mixes in `floor_sand`).
UV source 4 goes through the pass's matrix (scale, then offset; see "UV sources" below). **Correction,
proven on Wii, likely on PS2:** Wii generates source 4 from the vertex position (`GX_TG_POS`), not the
mesh's UVs. So `uv * scale`, which the port uses, is likely wrong for this pass; position × 0.24 would
repeat the noise about every 4 units. Not changed this round. `placed.py lot` writes this pass as `occlusionTexture`
plus `extras`, because glTF has no such layer.

**Proven, draw order.** `UpdateShaderFlags` calls `IsAlphaShader`, which is `IsAlphaPass` on the first
pass: blend flag set, and field A, B or D of ALPHA reads the screen. `DrawNormal` draws other shaders at
once and sends these to the order table, keyed by the header's i16 at + 1, so alpha ground lands on
top of opaque ground. **Likely** the rest of the order is the file's: all but one lot mesh has priority 0,
and how the table orders ties wasn't read. `placed.py lot` writes `extras.draw_rank`: 0 for opaque,
then rising in file order.

That order matters because some sheets repeat the triangles of the sheet below them exactly (24 to
33% of `riverSand` and `rockMoss` on `lot_15`, 6 to 14% of `is3Path` and `isGroundGreen` on `lot_24`).
Their depths tie, so the order alone picks a winner. Godot sorts surfaces as it likes, which makes
mesh-shaped blocks. Reversing `draw_rank` changes 60,321 pixels of `lot_15`, so it does settle them.
Every such tie on the 7 lots below involves list 3, so none is ever drawn.

**Proven, depth, from the PS2 code.** `0x42ACC0` builds an 8-byte register table for each pass from
pass byte + 6, and `0x42B010` copies it into the GS state:

| Bit of + 6 | GS effect |
|---|---|
| 0x08 | `TEST`: set, ZTST is GEQUAL; clear, ALWAYS. ZTE is always on |
| 0x10 | `ZBUF`: clear sets ZMSK, so depth isn't written |
| 0x04 | `TEST`: alpha test GEQUAL against threshold x 128 |

Across the lots' shaders, 50 first passes are 0x18 and 12 of 14 second passes are 0x08: the first pass
tests and writes, and the detail pass tests the same vertices without writing. GEQUAL means larger Z
is nearer, and a tie goes to whatever is drawn later.

**Proven, depth buffer.** `0x419BC8` sets the only value the Z mode ever has, 1. That picks PSMZ24
storage, but the Z range the viewport code gets from `0x4338E8` is 65535. VU1 turns screen Z to an
integer with `FTOI4`, which multiplies by 16, so Z runs to about 2^20. The clamps at VU memory 2 and 3
are 1 and 16777215. **Likely:** that's a step of under 1 mm at 30 m, with near 1 to 1.5 and far 55 to 65
from `SimsCameraParameters`, whose constants `0x307D28` also has. No frame has been captured to check it.

**Proven, list 3 is the floor, and it's never drawn.** This is what the patches on lots were. Besides
loading, saving and freeing, the array holding list 3 is read in one place, `FindOuterLotInteresection`
(PS2 `0x18C1E8`), which raycasts onto it whenever its count isn't 0, and onto the instance list only
when it is. No draw code touches it, on Wii or at any of its PS2 sites, and the instance list doesn't
hold these submodels. So Sims stand on list 3, and standing 12 cm above the visible ground on `lot_24`
is what the game does. **Likely** nothing else reaches these submodels: a running game hasn't confirmed it.

The vertex bit 0x10 fits: list 3 has it on 32% to 77% of vertices, and the other sheets on 0%, on 8 of
the 11 lots with one. The exceptions are `lot_28` and `lot_29`, with a drawn sheet at 82%, and `lot_30`,
whose list 3 has none.

**Corrected.** This page said list 3 fades around the player. `ERLevel::Draw` (PS2 `0x188134`) does
have a fade, dropping alpha by 2 a second while the player's inside a submodel's bounds or the line
from the camera crosses them, and raising it by 3 a second otherwise. But it walks list 2, which is
empty on every level, so it does nothing on the disc. The port still fades list 3's node away. That
gives the same picture, as all 9,030 walkable tiles of the 9 list 3 lots with a grid are inside its
bounds.

What leaving it out does to seams, where a seam is two sheets lying within 25 cm of each other, using the 7 lots
with 10 m or more. Contrast is percent of local brightness across the seam, and the floor is the same
measure 4.5 m away, so texture alone scores about that:

| Lot | Seam m, every sheet | Without list 3 | Exact ties m^2 | Without | Contrast, every sheet | Without | Floor |
|---|---|---|---|---|---|---|---|
| `lot_02` | 45.5 | 0 | 1.7 | 0 | 54.4 | 15.4 | 19.2 |
| `lot_09` | 10.0 | 10.0 | 0 | 0 | 33.9 | 33.9 | 16.8 |
| `lot_15` | 889.5 | 7.5 | 388.3 | 0 | 35.9 | 14.4 | 18.6 |
| `lot_22` | 13.5 | 13.5 | 0 | 0 | 33.8 | 33.8 | 21.8 |
| `lot_24` | 512.5 | 39.5 | 143.1 | 0 | 28.1 | 22.6 | 24.2 |
| `lot_27` | 11.5 | 11.5 | 0 | 0 | 29.1 | 29.1 | 17.9 |
| `lot_28` | 45.5 | 0 | 1.7 | 0 | 54.4 | 15.4 | 19.2 |

Lots 09 and 27 have no list 3, and `lot_22`'s holds only placeholders, so nothing there changes: a
control. Taking away the biggest ground submodel instead also removes seams on some lots, since a
crossing needs two sheets, but it costs far more ground: 60 m^2 uncovered on `lot_02` against 0, 936
against 298 on `lot_15`, 1,264 against 104 on `lot_24`, where seams don't fall at all.

**Proven, depth precision isn't why ground looks patchy.** With every sheet shown, moving Godot's near and
far from 0.05 and 4000 to the game's 1 and 60 changes 0.03 to 0.09% of pixels on Forward+, and 1.5 to
2.2% on Compatibility. Turning the depth pre-pass off changes none. Patches stay in all of them.

**Proven, why brightness made seams look worse.** Sheets that cross have different baked brightness.
Showing them together, turning brightness off alone puts contrast back near its old level on all 7
lots (`lot_02` 54.4 to 25.4, `lot_24` 28.1 to 15.2), and turning off the detail pass or draw order
barely moves it. List 3 removes that on the lots that have it. Lots 09 and 22 keep their rise, 10
to 13 points on 10 to 14 m of cliff edge, which is the disc's own brightness.

**Likely, water shows where only list 3 has a surface.** That's 104 m^2 on `lot_24`, none of it
walkable, and 298 on `lot_15`, of which 160 is walkable. With scenery drawn, top-down renders show
ocean in all of it. `lot_15`'s strip is seabed about 10 m down, in the bay with the pirate ship, under
`lot15_transition` and `outer_ocean`. No ground is missing there, but a running game hasn't confirmed it.

**Why ground is in list 3.** It's the floor. Over walkable tiles it lies on the drawn ground, a median
of 0 to 1 cm above on every lot with textured list 3 and a grid. Away from them it climbs: 84% of
`lot_21`'s is over 1 m above the ground, 36% of `lot_24`'s and 13% of `lot_15`'s, while `lot_02`'s is 88%
within 5 cm. **Likely** the climbing parts just aren't meant to be walked.

**Likely:** the stone and moss on `lot_24`, both ground sheets, still cross each other along the built
features. That's 256 m in Blender, and it looks authored, but no screenshot has confirmed it.

**Proven, some lots face down.** All of `lot_02`, 28 and 29's flat ground has stored normals pointing
down, 100% by area, against 88 to 100% up on all 27 other lots. That is in the batch bytes. The strip
order says the same: counted from each restart, 71% of it agrees with the normals, as 85 to 93% does
on `lot_01`, 16 and 24. Levels place terrain with no transform, so nothing turns it over. `model.py`
winds triangles to match the normals, so the export is faithful. VU1 doesn't cull, or this ground
wouldn't draw. How they're lit is below: **likely** by the ambient alone.

#### How ground is lit

**Proven, VU1's lighting.** The whole routine is 34 bundles (overlay at `0xD18`):

- It loads four light colours (VU1 quadwords 47 to 50), each times quadword 56 times 1/127, and an
  ambient, quadword 46 times quadword 55 times 1/127.
- It loads a 3 x 4 matrix of light directions (51 to 53) and a clamp (4).
- Per vertex it takes four N.L at once, clamps each to 0 to 1 (`MAX` with 0, `MINI` with 1), and adds
  ambient + each colour x its N.L. It multiplies that by the brightness byte, clamps to quadword 4,
  and converts to an integer for the GS, which takes 128 as 1.0.

There's no flip and no abs: a face turned from a light gets nothing from it, and every face gets
the ambient.

**Proven, the lights' source.** `world/LevelLightingSequence` holds three sequences, `DarkCave`,
`Default` and `TempleInterior`. Each is a VECTOR of 11 `Level::LightingEntry`, 0x50 bytes, keyed by the
hour (0, 4, 4.5, 5, 6, 7, 12, 17, 18, 19, 20). `tools/lighting.py` reads them, with controls.

| Offset | Meaning |
|---|---|
| 0x00 | Hour |
| 0x04, 0x08 | Ambient colour, intensity |
| 0x10, 0x14, 0x18 | Fog colour and two floats, **likely** |
| 0x1C, 0x20 | Sun elevation and yaw, degrees |
| 0x24, 0x28 | Sun colour, intensity |
| 0x2C to 0x38 | The same for the moon |
| 0x3C, 0x40 | Sky light colour, intensity |
| 0x44, 0x48 | Sky ambient colour, intensity |

`ERLevel::InterpolateLevelLighting` blends the two entries round the hour linearly.
`OutsideLightsUpdate` makes the sun's direction (cos e cos y, cos e sin y, sin e) on Wii and PS2 alike,
with the level's own yaw offset added to y. Daytime elevations are below 0, so this is the way light
travels. `CalcSkyLights` turns the sky light and sky ambient into one directional light along it, and
an ambient. Wii's `EIStaticSubModel::Draw`, `ISimsObjectModel::DoLightingCalculation` and
`EMidLotInstance` use that set. Wii's `UpdateLightingEquation` puts the GX light at -3.4 million times
the direction, so towards the sun. `Default` at 12:00 is sun elevation -64, yaw 34; sky
(1.0, 1.0, 0.6) x 1.0; sky ambient (0.72, 0.72, 1.0) x 0.72.

**Proven, PS2 hands VU1 the way towards each light.** The renderer's light upload (EE `0x41F0B0`,
in the renderer vtable at `0x4040B4`) sends 8 quadwords: the light set's ambient, then the four
directions, transposed into x, y and z rows with every component negated (`neg.s`), then the four
colours. VU1's main program (overlay 3, `0x438` to `0x4B8`) copies them to quadwords 46, 51 to 53
and 47 to 50, which is exactly where the lighting routine reads them. So, with the light set storing
the way light travels, VU1 dots each normal with the way to the sun.

**Proven, so down-facing ground gets the ambient alone.** On `lot_02`, 28 and 29 the sun's N.L is
negative, clamped to 0, and the ground shows at ambient x brightness.

**Proven, the scale.** The upload at `0x41EE38` (next in the vtable) fills quadwords 55 and 56 with
two colours x 128.0 (`0x43000000`), w = 128. So light 1.0 at brightness 127 is 128, the GS's 1.0.
**Likely** both colours are 1 outdoors: they look like per-object or per-room multipliers, and the
callers go through the vtable. **Open:** the clamp in quadword 4, which no microcode writes and no
static data holds.

**What the port does.** `terrain.gdshader` is unchanged: 127 is the texture's own colour, with
Godot's sun. `beach.gd -- --game-light` uses `terrain_game_light.gdshader` instead. That applies the
equation above with `Default` at 9:00, from the stored normal, in display values, with 1.0 = 128 and
a cap of 255/128. It also lights scenery, placed objects and the skydome this way, since they carry
the same brightness and lit flag and Wii's `ISimsObjectModel::DoLightingCalculation` reads the same
light set. The game-light renders of `lot_02` go nearly black where the ground faces down. The Sim
stays on Godot's lights.

**Proven, the skydome is lit.** Its shader `skydome_gradient` is opaque (no blend flag) and lit, so
VU1 lights it like ground. The default port draws it unlit; `--game-light` lights it.

**Proven, the sea's second pass is its colour.** `ocean`, `outer_ocean` and `outer_ocean_light` add
their caustics (FIX 14) and then `water_ocean` (FIX 19), both on the mesh's own UVs. `placed.py lot`
writes an additive second pass in `emissiveTexture` (factor 0) with `extras.gs_blend2`, and the port
draws it as a second additive pass.

**`fogPlane`, decoded.** On lots 11, 12, 18 and 22, `lot_fog` and `lot_mist` have two passes.
- **Pass 1 (0x4A)** keeps the screen's colour. The GS still writes the source alpha, the fog shape's
  texture alpha times the vertex alpha, into the frame buffer.
- **Pass 2** reads that as Ad:
  - `lot_fog` (0x58) adds Cs × Ad;
  - `lot_mist` (0x54) mixes by it.
- **Its texture** is on UV source 5: the mesh's UVs, scrolled at (0.06, 0.03) for `lot_fog` and at (0.05, 0.05)
  with scale (0.4, 1) for `lot_mist`.

`placed.py lot` writes that second pass as `extras.gs_blend2` with `uv_scale`, `uv_offset` and
`uv_scroll`. The port draws both passes as one material: the first texture's alpha weights the second,
scrolling texture. **Proven** in the formula, **likely** in the look: the frame buffer alpha before
pass 1 doesn't matter here, but whether the GS's FBA or alpha test changes the written alpha wasn't read.

#### What shows where list 3 was the only ground

**Proven, nothing else is there.** Projecting every drawn submodel and every scenery object onto
the 1 m grid:

- `lot_24` has 110 m2 where only list 3 has ground, none walkable, at 13 to 20 m. Below it, 106 m2
  has only `outer_ocean_light`, 13 to 20 m down.
- `lot_15` has 284 m2, 162 walkable: seabed at about -10 m. Above it are `outer_ocean`,
  `oceanSparkle` and `lot15_transition` near sea level, and nothing below.
- The `skydome` model is a whole sphere, -619 to +619 m, so its lower half is under everything.

**Proven, the sea is light added over the sky.** A shader's first pass ALPHA register, decoded as
(A - B) x C + D:

| Register | Formula | Models |
|---|---|---|
| 0x68 | Cs x FIX + Cd | `ocean`, `outer_ocean`, `outer_ocean_light` (FIX 14, then 19), `ripples` (96), `feetPortalGlow`, the `waves` sheets |
| 0x44 | (Cs - Cd) x As + Cd | the `transition` sheets, `oceanEdge`, `caveWater`, bush billboards and others |
| 0x4A | (0 - 0) x As + Cd | `oceanSparkle`'s first pass, `fogPlane` |

So where list 3 isn't drawn, the game shows the skydome's lower half with faint caustics over it.
Through `lot_24`'s moss-edge holes, that's the sea seen from 15 m up. Over `lot_15`'s seabed, it's
the shallow sand of `lot15_transition`, mixed by its alpha, then the sea.

`placed.py lot` writes each blending material's first pass as `extras.gs_blend` (`alpha`, `fix`).
The port draws 0x68 additively at FIX / 128. It draws 0x44 as alpha blending where its old name
rule made it additive; everything else is as before.

**Proven, the clear colour.** `ELiveMode::Draw` clears the screen to 0.9 x the light grid's
ambient + 0.1 x its directional light (`ERLevel::GetSunLight`, constant `0x3F666666`). That the grid's
outdoor lights are the sky set above is **likely**. Nothing here shows it: the skydome covers every
direction.

**Open:** whether the game's camera ever looks into these spots. `ENCamera` and `BSplineVolume` in
the level files aren't decoded. A pass's second texture isn't drawn by the port, so
`outer_ocean`'s second caustics layer (FIX 19) is missing.

**What this did to the patches: it didn't remove them.** Seven of lots 1 to 28 have ten metres or more of
seam where sheets lie on each other (`lot_02`, 09, 15, 22, 24, 27, 28). All seven still do. Seam
contrast, as a share of local brightness, rose on six of them (`lot_24` from 17% to 28%, `lot_02` from
29% to 54%) and fell on `lot_27`; absolute contrast fell on most, but only because the ground got
darker. The four lots with exact ties (`lot_02`, 15, 24, 28) now settle them as the game does. The seam
test finds only sheets lying on each other, not plain painted edges like `lot_01`'s sand and grass.

#### `SHDR`

From `ERShader::CopyShedData`. Offsets count from just after the body's size word. Kind 1 at file offset
8 is a multi-shader, a list of day and night shaders; `read_shader` skips those.

| Offset | Type | Meaning |
|---|---|---|
| 0 | u8 | Pass count |
| 1 | i16 | Order table priority |
| 3 | u32 | Flags. Bits 0x200 to 0x4000 look like a lighting model; 0x2000 is the default. Open |
| 7 | u32 | Bit 8: lit |
| 0xB | f32 x 8 | Two colours. Open |
| 0x2B | 16 bytes | Open |
| 0x3B | pass x count | 0x30 bytes each |

A pass:

| Offset | Type | Meaning | Status |
|---|---|---|---|
| 0 | u32 | Texture hash | Proven |
| 4 | u16 | Flags: 0x40 blends. 0x08, 0x10 and 0x80 are open | 0x40 proven |
| 6 | u8 | Depth and alpha test, above | Proven |
| 7 | f32 | Alpha test threshold | Likely |
| 0xB | f32 | -1.4 on some; a mipmap bias? | Open |
| 0xF | u8 | The GS ALPHA register | Proven |
| 0x10 | u8 | ALPHA's FIX, 128 being 1.0 | Proven |
| 0x12 | u8 | UV source, below | Proven |
| 0x18 | f32 x 2 | UV scroll speed | Proven |
| 0x20 | f32 x 2 | UV scale | Proven |
| 0x28 | f32 x 2 | UV offset | Proven |

**UV sources, proven.** On Wii, `ERShader::CopyShedData` copies a pass to memory, 0x38 bytes:
- file 6 → memory 0xE;
- the source at 0x12 → 0x1A;
- scroll, scale and offset at 0x18, 0x20 and 0x28 → 0x20, 0x28 and 0x30.

The PS2 code reads the same offsets with the same stride.

- **At load** (`ERShader::DoLoad` on Wii, 0x4479E4 on PS2), a pass with a nonzero scroll speed gets bit 0x40 of
  byte 6, and source 0 becomes 5, source 1 becomes 6. No shader on the disc has that bit or source 1 stored. 4 passes
  store 5; 41 store 0 with a speed, such as `rainstreaksModerate`, and become 5.
- **Each frame,** `EShader::Update(dt)` adds dt × speed to the pass's position for bit 0x40, wrapped into
  [−1, 1] (**likely** dt in seconds).
- **The matrix,** built for every pass by Wii's `ENgcRenderer::SetShader` and PS2's 0x42B9F8:
  `Translate(position)` (or identity), `PreTranslate(offset)`, `PreScale(scale)`. With `EMat4`'s row
  vectors that is `uv × scale + offset + position`. PS2 source 4 can also turn it by 45° when pass byte 0x13
  is set (its constant 0x3F350481 is cos 45°).
- **What reads it,** Wii's `SetupTextureCoordinateGeneration`, by memory byte 0x1A:
  - **4:** from the position (`GX_TG_POS`), through the matrix.
  - **5:** from UV set 0, through the matrix.
  - **6:** from UV set 1, through the matrix.
  - **1:** UV set 1, untransformed.
  - **2 and 3:** UV set 0, untransformed.
  - **Others:** a default case, not read.
- **PS2:** it passes mode 0, 2 and 3 for sources 4, 5 and 6 to the draw. That those modes mean the same
  sets is likely; the VU side wasn't read. Source 3 is still a reflection by its shaders' names, so its
  environment mapping is elsewhere.

ALPHA is four two-bit fields, `(A - B) * C + D`, the GS's own. `IsAlphaPass` reads it as such, and
`SetupFinalBlendMode` switches on it: 0x44 is ordinary alpha, 0x54 uses the screen's alpha, 0x64 mixes
by FIX and 0x68 adds by FIX. The loader caps FIX at 0x7F only for 0x68, and sets 0x2A when the blend
flag is clear.

### Purple terrain

Seven lots (`lot_02`, 04, 15, 16, 22, 23, 30) hold 354 batches on the shaders `lambert1` and `phong1`,
which are Maya's defaults and point at the 16x16 purple texture `missingshader`. This is on the disc,
not a decoding fault. They are type 0x16, unlit, and their slot 4 reaches the GS as RGBA.

**Proven they aren't a faded overlay.** A fade would run to 0 at a patch's edge. All of `lot_16` is
exactly 91, and all of `lot_23` and `lot_30` exactly 128. Under 4% of edge vertices are 0 on any lot, and
edges average brighter than the middle on three of the four lots where the value varies. The bytes are
grey with alpha equal to the grey, so at 128 they'd be solid purple.

**Proven they're in the floor.** All 354 batches are in list 3 and none in the drawn sheets, so they're
floor data and never drawn. That fits what they are: their pass byte + 6 is 0, so no depth test or
write, the shaders' two header colours have alpha 0, and their pass flags include 0x80, which elsewhere
is mostly on `ico_*` UI shaders with the same placeholder. `placed.py lot` leaves them out. **Open:**
what their grey slot 4 values mean, if anything. `PLAYTEST.md` step 15 looks for them.

`global_transparent`, on 19 batches, is settled: ALPHA 0x68 with FIX 0 is `source * 0 + screen`, so it
changes nothing on screen. `placed.py lot` leaves that out too.

## QUICKDAT.ARC

**Proven:** all 7 images end exactly where their directories say, in all languages. Every pointer
word lands inside the image, tables are sorted, and all row names read.

A quickdata file is an `XImage` (`ReloadXImage`): a memory image whose pointers are offsets, with a
list of where the pointers are. That list is what makes these tables readable without knowing their
struct layout. Each `EXPORT_DIRECTORY` is 6 words: 0x18, image offset, image size, fixups offset,
fixups size, base (0). The first directory's image offset also marks the end of the directories, so
`(offset - 24) / 24` is the language count: 21, or 0 for `world`. Directory k is language k.

Fixups, read as words, by low 2 bits (`applyFixups`):

| Bits | Meaning |
|---|---|
| 0 | One pointer at this offset |
| 1 | Run: `word >> 2` pointers, starting at the offset in the next word |
| 2 | Two pointers at `word & ~3` |
| 3 | Three pointers at `word & ~3` |

A language image loads right after the main image, rounded up to 4. It's an array of pointers to
UTF-16 strings, and main-image pointers past the end land in that array. Language 0 and 1 are
English-like, then 2 French, 3 German, 4 Italian, 5 Spanish, 6 Dutch, 7 Danish, 8 Swedish, 9
Norwegian, 10 Finnish. Language 20 is `TEMP` placeholders, and 12 and 16 are blank here. Which of 0
and 1 is US English is open; tools use 0.

Image: u32 1, name pointer, u32 table count, 12 bytes of 0, then 20-byte table entries: name, rows,
row-name array (0 if rows have no names), count, stride. Lookups are binary searches with `strcmp`,
so tables and row names are sorted. A `VECTOR<T>` is one pointer, with its count in the word before
the data.

| File | Tables |
|---|---|
| `CreateASim` | QDLightSet, Sim::BodyPartTypeInfoTableTSC6, Sim::CostumesTSC6, Sim::NPC, Sim::SimPartsTSC6 |
| `SimsObjects` | 25, including ObjDefinition (1,335), ResFile (698), Plans, Ingredient, FoodResult, ClothingItems, AnimRef, TokenCatalogData |
| `SimsTiles` | FenceData, FloorTile, WallTile and their sets |
| `urbzui` | HouseData (28), goals, UI strings |
| `SimsCareers` | Career (11), WStringSet |
| `SimsUI` | LanguageNames, Shift_JISMapping |
| `world` | WorldData, weather, lighting, fog, rain, wind |

`gamedata.py dump <iso> tables` lists all of them. Dumps mark pointers: `'text'`, `L'wide text'`, or
`@offset`. A number is shown as a float if it would make sense as one, so some integers and hashes
print as floats. Known hashes print as names.

### CreateASim

The structs in `src/game/cas/SimBodyPart.h` and `CasSimDescription.h` fit these tables exactly.

`Sim::SimPartsTSC6` has rows `female` and `male`, each 18 vectors. Slots 0 to 12 are clothing set
lists by body part database index: head, facialFeature, hair, glasses, torso, lowerBody, shoes, hat,
necklaceEarring, armAccessory, belt, addOnUpperBody, addOnLowerBody. Slots 13 to 16 are tattoos by
location and 17 is skins, matching `CasSimTextureInfo` at +0x34 and +0x44.

A clothing set is `BodyPartGeometryTSC6`: name, model hashes, texture variation names, flags, hit
points per state, armour. **Proven:** all 1,416 model ids resolve to names, and all 987 torso and leg
`{model}_{variation}_1` textures exist. 457 clothing sets in all; `dump <iso> clothing` lists them.

`Sim::BodyPartTypeInfoTableTSC6` is one row, `CasSimTypeInfo`: a vector of 16 `BodyPartTypeInfo`
(`dump <iso> bodyparts`), type codes `am` and `af`, then `rfl`, `game`, `icon`, body types `normal`,
`skinny`, `ultraskinny`, and skin hit points 50. These are the tables seen in RAM.

| Part | Model codes and styles, with damage states |
|---|---|
| torso | `ti`: `fl` 2, `mr` 2 |
| sleeves | `slti`: `ln` 2, `sr` 2 |
| lowerBody | `lb`: `ln` 2, `cp` 2, `sr` 2 |
| shoes | `sh`: `norm`, `d1`, `d2` |
| hair | `hh`, `hb`, `ha1`, `ha2`, `ha3`: `sh`, `shm`, `ln`, `lnm`, `fl`, `flm` |
| hat | `ht`: `norm`, `back` |
| facialFeature | `ff`: `norm`, `sh`, `fb`, `lb`, `bb` |
| armAccessory | `bc`: `left`, `right`, `both` |

### Which torso, sleeve and leg styles go together

This closes that open question.

- **Sleeves have no clothing list of their own.** `SimBodyPartSleeves::GetBodyPartDBIndex` is 4, the
  torso. A torso set's models are always, in order: `ti_X_fl`, `ti_X_mr`, `slti_X_ln`, `slti_X_sr`
  (**proven** on all 210 models in torso sets, with `-` where one is missing).
- **Sleeves copy the torso:** same set, style, texture and damage state (`Validate`), with model
  index 2 + style. So torso `fl` always pairs with sleeve `ln`, and `mr` with `sr`. That's the
  observed Ranger outfit: `ti_ranger_fl`, `slti_ranger_ln`.
- **Set flag 0x40 means sleeveless:** sleeves switch to the nude set.
- **Legs are free.** `lb` model index is the style, and nothing ties it to the torso. Style is a
  choice per set; a missing model (id 0) means that style isn't available, and required parts reject
  it.
- **Belts** are hidden when torso style 0 has flag 0x1000, or style 1 has 0x2000.
- **Hair** set flags: bits 1 to 5 mean generic for style 1 to 5 (from the header comment), and
  `generic` models fill the gaps: `af_hh_bob_sh` uses `af_hh_generic_shm` for the next style.

`Sim::CostumesTSC6`: 9 rows (chef, default, doctor, exec, mechanic, musician, naked, ranger, teacher),
each with two vectors of 13 set names, one per part: male, then female, picked by Sim flag 0 which
also picks `am`. An empty name leaves the part alone; `ChangeToCostume` looks the name up and sets
it. So `ranger` is torso, lowerBody and shoes `ranger` and the rest `none`. `default` also sets hair
(`short`, `wavy`) and facial hair.

`Sim::NPC`: 30 rows with flag words, two hashes (some are `npc_*` resource names) and a display name.

### SimsObjects

- **ObjDefinition**, 196 bytes, is this game's OBJD. **Proven:** the GUID is at +0x1C. It starts with
  version 138. Other fields are open; PC field lists are a good lead.
- **ResFile**, 72 bytes, is one object's old `.iff` as a row: 14 vector pointers and a name hash at
  +0x0C. **Proven:** the hash equals the row name's `CalcId` on 694 of 698, and those 694 are the 694
  Edith tree sets, one to one. 597 also have a dataset of that name. `0x53545223` in its data is
  `STR#`. Vector +0 holds ObjDefinition pointers; the others are open.
- **ObjDefinition::ResData**: what an object looks like, below. Rows are named after objects, like `Fire - Test`.
- **Models for objects. Proven.** `ObjDefinition +0xC0` points to the object's
  `ObjDefinition::ResData` row, and that row starts with a `VECTOR<ObjAnimDef>`, 0x20 bytes each:

  | Offset | Meaning |
  |---|---|
  | 0 | Model hash |
  | 4 | Effect attachment ID |
  | 8 | Animation hash, like `o_isTreeBananaPose` |
  | 0xC | Search shader hash |
  | 0x10 | Shader hash |
  | 0x14 | Light |
  | 0x18 | Graphic, s32 |

  `ISimsObjectModel::GetAnimDef` takes the object's variable 0 and picks the entry with that graphic,
  or the first if none matches. If the first entry's graphic is -1, the variable is an index. So
  `source_tree_banana` is `isBananaTreeTrunkFruitFull`, `FruitSome` and `isBananaTreeTrunk` for graphics
  0, 1 and 2. 1,993 of 2,000 entries name a model or rig. Word 1 finds 1, word 2 finds 24, and strides
  of 0x1C and 0x24 find 657 and 665. 719 definitions have no row. Of a multi-tile object's definitions,
  one has a row, so one model is drawn for the whole object. It's usually the lead's, but not
  always: on the quicksand pillar (`lot_12`) and the steam vent (`lot_19`) another tile owns it, and
  that tile is the one drawn. `placed.py check` asserts every visible object on a lot is drawn by
  itself or by a tile of its object.

- **Turning placed models. Proven**, from Wii code, with the data agreeing:

  - **Model class.** `ISimsObjectModel`'s factory picks it from the first ObjAnimDef. Byte 5 set
    makes a wall object, byte 6 a counter-top, and the model `Boxwood_Hedge` a shrub. Otherwise a
    single-tile object gets `ISimsObjectModel` and a multi-tile one `ISimsMultiTileObjectModel`.
    No placed object is a wall, counter-top or shrub, so those two are all the lots need.
  - **The matrix.** Both `SetObjOrient`s call `ApplyMatrix` with an angle of direction × π/4. It
    builds scale, then `PostRotateZ`, then `PostTranslate`, then `EMat4::SwapXY`, which swaps the
    x and y columns. `RotateZ` turns x towards y, with row vectors.
  - **Where the model stands.** A single-tile model stands on its tile. A multi-tile one stands on
    the tile whose definition has a non-zero half-word at `+0x3A`: 34 definitions, one per object,
    such as hitching posts, rope bridges and `lot26Rock`. With none, it stands in the middle of
    the box round all the object's tiles (`EIObjTileBoundRect::GetCenter`).
  - **What that means for the export.** `read_object` swaps positions already, as the house's x is
    the terrain's y. The model must also be mirrored across x = y and turned the other way. In our
    axes, that's the model's y negated, then a turn by 90° − direction × 45°. Neither the old
    turn's direction nor a turn without the mirror covers the tiles.
  - **Parts.** A part's definition gives its place from the lead at `+0x16`: x in the low byte, y
    in the high. Turned clockwise by the lead's direction in our axes, as `OffsetCoordsInDirection`'s
    steps go, this lands on 217 of 219 parts. The other way lands on 85. The diving platform on
    `lot_24` has two parts whose offsets, 0 and 4, don't fit. Its lead's own offset is 3, not 0, and
    its 8 definitions run 0 and 3 to 7 along x, plus 0x700 and -1, which is a longer platform than the
    3 tiles placed. **Proven**, this doesn't matter to the game: `ObjDefinition::GetSubIndex` packs
    `(y << 8) | x`, and its only caller is `ObjectFolder::GetSubTileSelector`, which builds new
    objects. A loaded object keeps its saved tile positions, and `cXMTObject::AssignOffsets` works its
    offsets out from them. **Likely** the definitions changed after `lot_24` was saved, as with
    `lot_28`.
  - **Checks.** With this rule, 44 of 50 multi-tile models cover all their tiles' middles, and 239 of
    269 tiles in all. The old export's rule managed 4 and 110. The 6 left are portals whose tiles are
    where Sims walk, not the model: the secret passage and its exit, the quicksand pillar (**likely**
    its tiles are where it falls), the steam vent, and the beach-cliff ruins. `placed.py check`
    runs both counts. Close-up renders agree: the rope bridge on `lot_11` spans its gorge, which it
    didn't before.
  - **Open:** dynamic multi-tile objects stand on their own tile (`IsDynamic`); none is placed.

  **Proven, an older reading missed 110 tall objects.** It found the ResData row by the `ResFile`
  name and took the first model among the row's words from 7 on. For banana, koa, okoume and date
  palm (91 objects) that's the right row, but its later words hold only `*_action_queue` and a rig,
  because the model is in the ObjAnimDef vector at word 0. Clam Rock's definition (19 objects)
  points at the row `source_marine_clams`, so no row has its own name.

  `ISimsObjectModel::IsVisible` fails when variable 0x22 is non-zero. All 278 `portal_basic` and 37
  `spawner_object` have it saved as 1, which hides their `placeholder_01` cubes. `zz_move_a__tron`, the
  28 gnomes, sets it in its `load` tree, and a cheat tree clears it. Of all 694 tree sets, 3 do that
  in `load` or `init`, and it's the only one placed.

  **Proven, a hidden object still blocks Sims.** `IsVisible`'s only caller is
  `ISimsObjectModel::VisibilityTest`, which is drawing. `CollisionMap::DoesCollideObject` (Wii
  `0x80213440`, PS2 `0x316410`, reached from `SAnimator2::CheckCollision` at `0x108BC8`) walks each
  tile's objects. It skips one that `CanIntersectPeople` lets through, one not `IsInWorld`, a person
  or a door. `CanIntersectPeople` reads only variable 8: with bit 0x04, bit 0x02 blocks; without it,
  bit 0x10 lets Sims through. `SetData` is a plain write, so setting 0x22 has no side effect. The
  gnome's `init` sets bit 0x800 of variable 8, which it already has, so its saved 0x4800 blocks. That
  makes one hidden blocker on each of the 28 lots, and no other hidden object blocks.

  The row's word 7 is `*_action_queue`, a shader and texture, not a model. Word 8 is a rig when the
  model has one. `placed.py` shows the saved state. **Open:** trees can change variables 0 and 0x22
  once they run.

  **Proven, no placed object goes missing for its rig.** Every visible object's model is in
  `MODELS.ARC`: 1,681 are drawn, and the rest are 347 hidden and 218 with no entries. `CHARACTE.ARC`
  holds rigs only, and the ResData row's word 8 names the object's rig.

  **Proven, an object's animation chooses what shows.** 1,562 drawn objects name an animation, and
  its first frame matters mostly through the visibility channel, a node's fourth field: 0 means no
  channel, otherwise an index into the float table, and a value of 0 hides that bone. One model often
  holds every variant. `isStalkVariations` is bamboo, sugarcane and corn on separate bones, and
  `source_plant_bamboo` and `source_plant_sugarcane` differ only by animation: the first keeps
  `bambooLeaves`, the second `isSugarCaneLeaves`. 1,133 drawn objects lose triangles, of 76 of 116
  types. No object's animation has a visibility track, only constants.

  Position matters on far fewer. 1,345 objects move under 1 mm. Banana (51) lowers its top 1.29 m, as
  it shares the palm's rig. Fish (131) swim up to 0.91 m from their stored pose. `resource_chicken`
  (19) is a feather pile: `o-chicken-feathers` moves the body bones 604 m away, which `pose.py` treats
  as hidden. A few portals and tools also move. **Likely:** the channel's meaning, read from the names
  above, as the game's code for it wasn't found.

  `placed.py lot --posed` bakes frame 0 into the mesh, using the entry for the object's saved
  graphic. Without it, output is unchanged. Baking is the simple choice: the port needs no skeleton,
  but a tree that changes graphic in play, such as losing its fruit, needs the next entry's bake.
  **Open:** animations that loop, like the fish's swim, stand still at frame 0, and scale channels,
  on 35 objects, aren't applied.

- **Routing slots.** `ResFile +0x28` is a vector of 8-byte entries, a pointer to a `VECTOR` of 0x48-byte
  slots and the set's ID. **Proven**, from `cXObject::Initialize`: `ObjDefinition +0x28` is the ID, 0
  means none, and from 1000 the set is in the semi-global row. If it isn't there `SlotLoader` loads
  nothing, so the object has no slots. That's 59 definitions: 54 name ID 1024, like the `hut_placement`
  and `wall_placement` helpers, and only `controller_dance` (28) and `scenery_earthquake_rock` (14) are
  placed. `ObjectModule` loads
  set 100 of the `global` row for global slots, 39 of them. A slot's low byte is its type: 0 object,
  1 sprite, 3 routing. A routing slot's number is its place among the routing slots of its set.
  `tools/slots.py export` writes them, 3,013 on 998 definitions, keyed by signed GUID like `objects.json`.
  All 113 `GotoRoutingSlot` nodes with a literal slot are in range of their own object, against 75
  with the next object's slots. Reading the ID at +0x2A loses 174 sets instead of 59.

  | Offset | Type | Meaning, from `RoutingSlot`'s accessors |
  |---|---|---|
  | 0 | u32 | Type, in the low byte. The rest is 0xFAFA padding |
  | 4 | f32 x 3 | Offset |
  | 0x10 | 12 bytes | Unused by routing slots |
  | 0x1C | i32 x 3 | Multipliers by vertical position. **Likely** standing, sitting, ground |
  | 0x28 | u32 | Flags, below |
  | 0x2C | i32 | Snap target slot, or -1 |
  | 0x30 | i32 x 3 | Minimum, maximum and optimal distance, in 1/16 tile |
  | 0x3C | f32 | Gradient |
  | 0x40 | i32 | Facing: 0 to 7 a direction, -1 away from the object, -2 towards it, -3 any |
  | 0x44 | i32 | Resolution |

  Flags: bits 0 to 7 allow each direction, and with none set the slot is on top of the object. 0x100
  any rotation, 0x200 absolute, 0x800 ignore rooms, 0x1000 snap to direction, 0x2000 random scoring,
  0x4000 failure trees allowed, 0x8000 different altitudes, 0x10000 use the average object location,
  0x20000 a TS2 routing slot. Bit 0x400 is a leftover: `SlotDescriptor::DoStream` turns it into facing
  -1 on slots older than version 9, as it does 0x200 into -3, and it multiplies distances before
  version 10 by 16. No slot on the disc sets 0x400, and one sets 0x200.

## Disagreements with docs/ASSET_FORMATS.md

- "Other models hold plain integers with no scale of their own": wrong. See "Model scale". The note
  that `isHamResource` is far too large goes with it.
- "For characters, 4096 units is one metre" is true but not special to characters.
- `tools/gltf.py` says 4096 units is a metre for everything; other models export at the wrong size.
- `DATASETS` is a bundle format, not behaviour data. Behaviour is `EDITHTRE`.
- The `SAMPLES` "first u32 mixed" isn't a version: entries are headerless, and the first bytes are
  sound data.
- The open items on the hash, `INDEX.IND`, submodel transforms and clothing pairing are closed.

## What could still be wrong

- All loader reading is from the Wii build. Where the bytes test it, it's fine. Effects at run time
  (rotation order, the grid meanings, the scale in the draw path) rest on the Wii code alone.
- 2,609 mid-lot objects have a rig and skip `PreScale` in `SetupModel`. I expect the rigged path to
  apply the model scale elsewhere, but didn't find it. Check before trusting their size.
- Bits 24-30 of the sample word are read as a rate index by shape, not by ear.

Open:
- In `Arry`: floor values, flags 0x02 and 0x40, the lone wall edge, the trees that change flag 0x10, and whether the mesh bit is vertex flag 0x10.
- Object height, the sense of direction, and how shared models pick a variant.
- What the `lambert1` and `phong1` meshes are for, and whether the game draws them.
- The light level behind a vertex's baked brightness. Pass flags 0x08, 0x10 and 0x80.
- Whether `lot_24`'s ragged ground edges match the running game. No saved screenshot shows a lot.
- How palm leaves attach, and which objects block a Sim.
- Scale for rigged mid-lot objects.
- ObjDefinition, ResFile and most `world` columns.
- The bodies of most BHAV primitives and some expression scopes; see [bhav.md](bhav.md).
- How the 16 neighbour motives map onto a Sim's, and which set is which.
- Kind 0 of `DEFAULT.NGH` holds `TATT`, `SIMI` and `HOUS` chunks. Kind 1 holds `NGBH`, `NBRS` and `FAMI`: `bhav.md`'s Neighbourhood section has them.
- Which of languages 0 and 1 is the US text. Sample word bit 31.
