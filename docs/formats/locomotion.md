# Locomotion: how fast a routing Sim moves

How a walking or running Sim's position and animation advance along a route. **Proven** means read from the PS2 code (SLUS_216.64) at the address given; **likely** means read on Wii (`ts2c`), where PS2 wasn't checked line by line. Wii gives the names. PS2's `SAnimator2` fields sit 8 bytes later than Wii's; the offsets below are PS2's.

## Units

- **Positions** are floats in sixteenths of a tile (the `FTilePt` fixed point: tile × 16). The animator keeps the Sim's route position at `+0xA8`, `+0xAC`.
- **Speeds** are sixteenths of a tile per second.
- **A clip's root travel is in tiles.** `setMovementVelocityFromAnimation` multiplies it by 16 to get the same units as a position.

So **1.8 tiles a second** means 1.8 of the clip's own length units a second.

## 1. Where the position comes from (proven)

**A speed, not the clip's root motion.** The route step moves the position by speed × dt in a straight line towards the next route point. It never reads the clip's root track.

- **`advanceAlongNode`** (Wii name; PS2 `0x106A10`) calls **`moveTowardsDestination`** (PS2 `0x106EA0`).
- **The speed** is `GetMovementVelocityFromStyle(style)` × `GetTrackScaleVelocityFactor()`. These are vtable slots 53 and 52 (`+0x1B0`, `+0x1A8`) of the Sim's animator vtable (the adult's is `0x4A8458`). The style is the animator's `+0x1B4`.
- **The step:** the distance to the next route point (an `FTilePt` from the route vector at `+0x98`, index `+0xA0`).
  - Under 1e-4: the Sim snaps to the point.
  - Otherwise it moves by speed × dt along the direction.
  - If that would overshoot, it lands on the point and the unused part of dt goes on to the next segment.
- **`sidestepAlongNode`** (PS2 `0x106860`) is the same, without acceleration.

**Corrected in round 10:** the function first matched here (`0x123AA0`, with run 64 and style 9 folded into walk) is `BoarAnimator`'s, and `0x4A7B18` is the boar's vtable. The six animator vtables are proven by `verify_vtables.py`: `SAnimator2` `0x4A86A8` (slots 26 and 53 pure), `AdultSimAnimator` `0x4A8458`, the female `0x4A8208` (its destructor calls the adult's), the male `0x4A7FB8`, the chimp `0x4A7D68`, the boar `0x4A7B18`. Each overrides the same slots as its Wii class.

**The adult Sim's speeds** (`AdultSimAnimator::GetMovementVelocityFromStyle`, PS2 `0x121728`, **matched**). They are the tweak values, read from data, not constants; the table gives their initial values in the PS2 executable:

| Style | Value | Speed | Tiles a second |
|---|---|---|---|
| 0 walk, anything above 9 | `MiscTweakTool::kSimMoveWalkVelocity` (`0x4A7928`) | 28.8 | **1.8** |
| 1, 2 run | `MiscTweakTool::kSimMoveRunVelocity` (`0x4A792C`) | 60.8 | **3.8** |
| 3, 4 | the speed measured from that style's clip (`+0x154`, `+0x158`) | | — |
| 5, 7 | | 0 | 0 |
| 6 sidestep | `DirectControlTweakTool::kRoutingSidestepVelocity` (`0x4A78E4`) | 24.0 | 1.5 |
| 8 free-move walk | `DirectControlTweakTool::kFreeMoveWalkVelocity` (`0x4A78D8`) | 28.8 | 1.8 |
| 9 free-move run | `DirectControlTweakTool::kFreeMoveRunVelocity` (`0x4A78D4`) | 60.8 | 3.8 |

- These agree with the Wii's tuning.
- `GetTrackScaleVelocityFactor` (PS2 `0x11D238`, **matched**) always returns 1.
- **The boar** (`BoarAnimator::GetMovementVelocityFromStyle`, `0x123AA0`, **matched**) uses constants: 28.8 for 0, 8, 9 and above, 64 (4 tiles a second) for 1 and 2, the clip speeds for 3 and 4, 0 for 5 and 7, 24 for 6. The chimp's (`0x122B78`) wasn't read.

## 2. The clip's playback rate (proven)

**The walk and run clips are sped up or slowed down to fit the route speed, so the feet don't slide.**

**The clip's own speed** is measured once per style by `setMovementVelocityFromAnimation` (PS2 `0x1060B8`), and cached by a bit in `+0xE0`:

```
duration    = (N - 1) / rate                      (rate: the clip's +0x70; N: its frame count, +0x18)
time        = duration * (N - 2) / (N - 1)        (= (N - 2) / rate, the time to frame N - 2)
travel      = root position's forward (y) component at frame N - 2
clipSpeed   = travel * 16 / time                  only if travel > 0.2 (kMinWalkAnimDistance, 0x491E90)
```

It's stored at `+0x140` (walk), `+0x144` (run), `+0x148`/`+0x14C` (the same two when `+0x7B4` is set), `+0x154` (style 3) or `+0x158` (style 4).

**`handleWalkRunAnimation`** (PS2 around `0x108A60`) then sets the track speed (`EAnimController::SetTrackSpeed`, `0x3F3E30`):

```
walk (style 0):  rate = GetMovementVelocityFromStyle(0) / clipSpeed[+0x140] * speedRatio[+0x1BC] * 1 * timeMultiplier
run (1, 2):      rate = GetMovementVelocityFromStyle(style) / clipSpeed[+0x144] * speedRatio * 1 * timeMultiplier
```

- `speedRatio` is the current speed ÷ the style's full speed, which `moveTowardsDestination` writes while the Sim is in route state 3.
- `timeMultiplier` is `+0x1A8 × +0x1B0`. Both are 1.0 from the animator's constructor (`0x11D3D0`). **Likely** they're the game-speed setting (Wii's `UpdateSetTimeMultiplier` reads `cSimulator::GetSpeedMultiplier`).
- **Nothing in the move or rate path reads motives, mood or terrain.** The speed depends only on the style.
- The style comes from the Sim's object data 0x11 (see 4), which trees can set.

## 3. Time base (proven)

- **The route step's dt** is the global float at `0x49FDC4`, multiplied by the time multiplier.
- That global starts at 1/60 and is rewritten each frame from the measured frame time (`0x1BF0E4` converts milliseconds; `0x3E3014` multiplies a count by a constant). **So movement is in real seconds**, whatever the frame rate.
- **A clip's length at game speed** is (N − 1) / (its stored rate at `+0x70`), before the playback rate above.

Whether the Port's 2.233 s for `af_walk_base` is that length depends on its N and stored rate. I couldn't check it from the code alone: the clip data isn't read here. If 2.233 s and 1.5 tiles are right, the game plays the walk clip at about 28.8 / (16 × 1.5 / 2.233) ≈ 2.7×. That's quick enough that the clip's stored rate is worth a second look.

## 4. Walk/run switch, acceleration and stopping

**Likely, from Wii**, with the PS2 constants checked where noted.

**Walk/run switch** (`UpdateWalkRunAnimation`):

- The Sim uses the style in its object data 0x11 only when the destination is more than `GetWalkToRunDistance` (16 = 1 tile) away and the rest of the route more than `GetRunToWalkDistance` (32 = 2 tiles).
- Near the end it drops back to style 0, walk.
- Between walk and run, the two clips are blended by track intensity: (speed − walk) / (run − walk) (`GetWalkRunIntensityRatio`).

**Acceleration** (`getUseSpeed`, inlined in PS2's `0x106EA0`). The time to reach full speed, `a`, is per style, each divided by the time multiplier. **Proven, PS2 constants:**

| Style | `a` |
|---|---|
| 1 | 1.0 s |
| 2 | 0.3 s |
| Others, including walk | 0.1 s |

- Speeding up: speed rises by full speed / `a` per second, up to full speed.
- Slowing down: from above full speed it falls at half that rate.

**Stopping** at the end of the route (the last two points):

- The Sim starts braking within 0.5 × speed × `a` of the destination.
- Walking brakes over 1.44 sixteenths (under a tenth of a tile), so a walk stops almost dead.
- A style-1 run brakes over 30.4 sixteenths (1.9 tiles; 2 tiles for the boar, whose run is 64).
- With object data 9 set, it's instead `max(sqrt(distance / brakingDistance), 0.3)` × speed.

**walk speed = 28.8 sixteenths of a tile per second = 1.8 tiles (clip length units) a second, constant once up to speed after 0.1 s, with the walk clip played at 1.8 ÷ (its own measured tiles a second); run = 3.8 tiles a second (60.8; the boar runs at 4.0).**

## 5. Doorways: portal mode (proven)

**Proven by `SAnimator2::UpdatePortalMode` (`0x1054F0`), matched in round 10.** It runs once,
then sets a done word (animator `0x66C`) that `EndFollow` (`0x1046E0`) clears. It keeps a small state
in the signed byte at animator `0x664`:

- When the Sim has at least two routes stacked (`cXPerson::mRoutes`, 168-byte `XRoute`s) and
  the tile path it walks (`0x98`, a vector of `FTilePt`) has more than two points, the
  next-to-last point is made a `CTilePt` on the Sim's level and tested with
  `Room::IsTileInRoom` against the Sim's current room (`cXPerson` `0x5E4`). With no such room
  nothing changes.
- Tile outside the room: state 1 (the path leaves through a door).
- Tile inside the room, or no qualifying path: state 1 becomes 2, and unless bit 0 of the
  animator's flags (`0x6AC`) is set it calls `UpdateNPCAutoRun` (`0x11EEE8`, section 6).
  Any other state, 2 included, resets to 0, so state 2 lasts one run.

For the port: the Sim is "in a doorway" from the moment its path's last leg leaves the room
until it is back inside, and that is when a non-player Sim may start running.

## 6. Auto-run and low-motive walks (proven)

**A non-player Sim runs outdoors and walks indoors.** `UpdateNPCAutoRun` (`0x11EEE8`, **matched**)
acts only while the auto-run word (animator `0x670`) is set and the Sim has no low-motive walk
(`0x665` is 0). Its test, the Wii's `UpdateNPCAutoRunState`, is inlined:

- Room 0 is outdoors: the style becomes 1, run, unless it is already 1 or 2.
- Any other room: the style becomes 0, walk.

When the style changed, it measures the clip speeds again, picks the clip and swaps it onto
track 2 over `BlendingTweakTool::kWalkRunBlendTime` (0.1 s). The new clip starts at the old
one's position, so the gait changes in step instead of restarting.

**The clip** (`getWalkRunSkillID`, `0x11ECF0`, **matched**) is an index into the Sim's standard clips:

| Case | Index |
|---|---|
| Ghost, styles 1, 2 and 9 | `0x49` |
| Ghost, other styles | `0x4A` |
| Styles 1, 2 and 9 | `0x15`, run |
| Style 3 | `0x12` |
| Style 4 | `0x3B` |
| Otherwise, low motive 5 | `0x12` |
| Otherwise, low motive 9 | `0x3B` |
| Otherwise | `0x14`, walk |

`0x12` and `0x3B` fall back to `0x14` while their clip isn't loaded.

A clip marked as scaled plays at `MiscTweakTool::kTrackScale`, 0.485.

**The low-motive walk** (`shouldUseLowMotiveWalk`, `0x120A60`, **matched**): the lower of motives 5
and 9, if it is under `kLowMotiveValue` (−85). Never for a Sim that wades or carries something
under direct control, a chimp or a boar. The clips load only when wanted, for a route
(`LoadSMOptionalMotionAnims`, `0x11F518`) or for direct control (`LoadDCOptionalMotionAnims`,
`0x11F618`); loading one set drops the other.

## 7. Turning (proven)

`GetTurnRate` (`0x1063A0`, **matched**), in radians a second, first match wins:

| Case | Rate |
|---|---|
| Follow stage 3, or portal state 2 | `0x6C0` with smooth routes on, else 2π |
| Animation state 12, direct control standing | `0x4A78DC` (a tuning value) |
| States 13 and 14, direct control moving | `0x4A78E0` (a tuning value) |
| Pet | 3.770; 11.310 in follow stage 1 with smooth routes off |
| Chimp | 3.016 |
| Boar | 3.770 |
| Anyone else | 6.912 |

`UpdateSimDirection` has three bodies. The boar's and chimp's store the facing, wrapped into
(−π, π]. The base one (`0x11F7E8`, **matched**) does that only while the Sim wades.

## 8. Wading (proven)

`GetLocomotionAnimIndex` (`0x1210E8`, **matched**) swaps the standard clips while the locomotion
state (`0x7B4`) is 1:

| Asked for | Plays |
|---|---|
| `0x0E` | `0x4F` |
| `0x08`, `0x1D` | `0x50` |
| `0x06`, `0x1F` | `0x51` |
| `0x11`, `0x21` | `0x52` |
| `0x04`, `0x23` | `0x53` |
| `0x31`, `0x32` | `0x57` |
| `0x12`, `0x14`, `0x3B` (the walks) | `0x55` |
| `0x15` (run) | `0x56` |
| Anything else | `0x54` |

`GetCurrentLocomotionState` (`0x102F98`) sets the state from the Sim's height (`ESim` `0x484`),
when `enable_uneven_terrain` is on:

- Below −1.75 the Sim starts to wade, and the "isWaterWake" particle starts.
- Above −1.55 it stops. The gap keeps a Sim at the water's edge from flickering.
- A chimp, a boar, and a Sim still at the origin never change.

## 9. Smoothing a route

**Proven, read on PS2, not matched.** `SmoothRouteInterpolator::SmoothRouteList` (`0x1232E0`) edits
the route in place, from the node being walked to onwards. Distances here are in tiles.

1. **`TrimNearPoints`** (`0x114A68`): two neighbouring points less than 0.1875 apart become one,
   halfway between. Away from the two ends of the route, that point is then moved as in step 2.
2. **`TrimNearLinearSegments`** (`0x114D48`), for each middle point of three:
   - It is dropped when the bend is under 6° and a quick test says the straight line is clear.
   - Otherwise it is dropped when the line is clear at every 0.25 of a tile.
   - Otherwise, if the bend is over 45°, it moves 0.1 of a tile along the bend's intermediate
     direction, provided the points half a tile that way and one tile further along the first leg are
     clear, and a simulated walk from there reaches the next point.
3. **`MomentumSmooth`** (`0x1154F0`) walks the rest of the route in simulation with a limited turn
   rate, and lists the nodes where that walk fails. Those legs aren't smoothed.

A point is clear when the static collision grid (`cXPerson::GetStaticCollisionGrid`, `0x1DDAC0`)
doesn't answer 1 for it. Smooth routes are off while wading, for style 2, and while bit 31
of the animator's flags is set (`DisableSmoothRoute`).

## 10. Follow modes and animation events (proven)

- `FollowOneStep` (`0x104568`) returns 2 while the route goes on, 1 once the Sim stands on its
  tile, and 0 if it couldn't be placed there; then it snaps to the grid.
- `EndFollow` (`0x1046E0`) returns 0 if the route was still being followed. It also ends auto-run:
  it clears object data 0x11 and the auto-run word.
- `DequeueAnimEvent` (`0x11D9A0`, **matched**) hands over the oldest clip event. The queue is a plain
  vector, so events are never dropped or reordered.
