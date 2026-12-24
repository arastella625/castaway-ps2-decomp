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
- **`sidestepAlongNode`** (PS2 `0x106860`, section 15) is the same, without acceleration.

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
- `timeMultiplier` is `+0x1A8 × +0x1B0`. Both are 1.0 from the animator's constructor (`0x11D3D0`). `UpdateSetTimeMultiplier` (`0x1032D0`, **matched**) sets the first to the simulator's speed (`cSimulator::GetSpeedMultiplier`), or to 0 while the game is paused, stopped or stalled, or while a clip is loading and the follow mode isn't 1. What sets the second is open.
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

**Starting auto-run.** `StartAutoRun` (`0x120C50`, **matched**) stores the answer of
`AwarenessManager::AwarenessAutoRunCheck` (`0x121DA0`, **matched**, Wii's name) in the auto-run
word and, when it is 1, sets the Sim's variable 0x11 to 1 and returns 1. The check takes the
route's distance:

- under the player's control (awareness flag bit 0): a run from 4.0 m;
- otherwise only while simulator global 2 is set, and from 5.0 m.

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

**The clip for a turn on the spot** (`getTurnSkillID`, `0x11EB50`, **matched**), by the turn's size,
1 to 5. A negative size is the same clip with a flip flag set:

| Size | Follow stages 1 and 8, and animation states 9 to 14 (direct control) | Otherwise |
|---|---|---|
| 1 | `0x1D` | `0x0E` |
| 2 | `0x1D` | `0x08` |
| 3 | `0x1F` | `0x06` |
| 4 | `0x21` | `0x11` |
| 5 | `0x23` | `0x04` |

Wading swaps these as section 8 says. **Open:** the angle each size stands for, which the caller
(`handleTurnAnimation`, `0x10AE38`) decides.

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

`GetCurrentLocomotionState` (`0x102F98`, **matched**) sets the state from the Sim's height (`ESim` `0x484`),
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

**Proven, matched:** `ClearPathBetweenEndPoints` (`0x123120`), the quick test of a straight line. It
tests 11 points, 0.02 of the line's length apart, so it covers a fifth of the line, starting a tenth
before the fraction it is given (never before 0). The name list has this name and
`ClearPathBetweenEndPointsApproximateTest` (`0x1153A8`) the other way round.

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
- `FollowOneStep` and `EndFollow` are **matched** too.

**A clip's events**, by type (`eventHandler`, `0x10B530`; proven by reading, not matched: 42 of 111
words differ, though the logic is complete):

| Type | Does |
|---|---|
| 1 | A footstep |
| 5 | Plays the named sound from the Sim |
| 6 | Queues a number for the tree that started the clip (`DequeueAnimEvent` hands it over) |
| 7 | Rumble, from a row of the `RumbleDataElement` table |
| 10, 16, 17, 18 | Particles, from a named effects attachment |
| 13, 14, 15 | Nothing on PS2. **Likely** camera effects: the Wii's `HandleEffectNote` runs them |
| 19 to 22 | Inverse kinematics switches |

Type 0 does nothing, and type 9 only looks up the stack object and drops it.

**When the events fire** (`processEvents`, `0x10B348`, **matched**). The animator passes a window
of clip time in milliseconds: a start and a length, or a length below 0 for "to the end".

- A sound note (type 5) is due 400 ms before its time. One that would be due before 0 fires at 0,
  and `eventHandler` is told how many milliseconds early it is (a negative number) so the sound
  can start part way in.
- Played forwards, a note fires when `start <= time < start + length`, first note first.
- Played backwards (the mirrored flag), times count from the clip's end, `end = length - start`:
  a note fires when `end - length < time <= end`, last note first.
- The fifth argument sets bit 0x80 of the animator's flags (`0x6AC`) for the duration.

**Footsteps** (`footstepEvent`, `0x11FD20`, and `playFootprint`, `0x107AF8`, both **matched**).
A type 1 note plays the sound `footstep_<ground>_<foot>_<step>` through
`cSoundPlayer::PerhapsPlayFootstep` (`0x1EF2E8`, Wii's name), from the Sim. Nothing plays while
the locomotion state is 1. The step is the note's text, except that notes `1` and `2` both
become `step`.

The ground is the low four bits of the ESim's word at `0x478` (Wii `+0x450`), through the Wii's
`GetSurfaceType`:

| Bits | Ground | Bits | Ground |
|---|---|---|---|
| 3 | `grass` | 8 | `stone` |
| 4 | `leaves` | 9 | `wood` |
| 5 | `mud` | 10 | `puddle` |
| 6 | `pebbles` | 12 | `slosh` |
| 7 | `sand` | other | `dirt` |

The foot: `paw` for a chimp, `hoof` for a boar, `shoe` for a service NPC; any other Sim is `shoe`
when the clothing set of its body part 0x20 differs from the part's nude set, else `bare`. A Sim
with no description plays nothing.

## 11. Stopping from a run

**Proven, read on PS2, not matched** (`handleRunStopAnimation`, `0x1094C0`; 5 of 103 words differ,
all in the order of four stores).

- The clip is `0x32` while the main track's position is in [0.25, 0.75), and `0x31` otherwise (the
  left foot is up); the Wii names that test `getIsLeftFootUp`. A wading Sim asks for `0x54` instead.
- It starts at its first frame and blends in over `BlendingTweakTool::kDefaultBlendTime`
  (`0x4A78A4`), 0.2 s. It plays at the time multiplier, with no scaling to the route speed.
- Bit 23 of the animator's flags (`0x6AC`) is set when it starts and stops a second start.

## 12. Ground height and awareness (proven)

- `GetSimTerrainOffset` (`0x10EA28`, **matched**): how far the ground lifts or lowers the Sim. In a social
  interaction it is the lower of the two Sims' offsets, so both stand at one height.
- `AwarenessManager::AwarenessCheck` (`0x121C38`, **matched**) turns a Sim towards what it notices.
  It runs only while the Sim is in the world with its model loaded, and never for the chimp or the
  boar. In a paused game it only goes on turning the head.

## 13. The animation state (proven)

`updateRenderAnimation` (`0x107400`) runs once per update. It picks the state (`setAnimationState`,
`0x11E718`; the state is at `+0xC4`), calls that state's handler, and then places the Sim. Both
functions are **matched**.

**The state**, first rule that applies. The follow stage is at `+0xA4`, the follow mode at `+0x9C`.

| When | State |
|---|---|
| Follow stage 6, 7, 8 | 15, 16, 17 |
| Following a route (mode 1), a chimp in a sitting clip | 18 |
| Following a route, stage 3 | 1 |
| Following a route, stage 1 | 2 |
| Following a route, stage 2 | 4 |
| Following a route, stage 4, or stage 5 while not yet facing the person's direction | 3 |
| State 10 already, and the person's idle state is 1 or 2 | 9, and the person's idle turns autonomous |
| State 10 otherwise | 10 |
| Not controlled by the simulator, object data 2 is not 0 | 8 |
| Not controlled by the simulator, object data 2 is 0 | 9, or unchanged when it is above 9 |
| No skill clip is running, or a track with flag 1 is | 0 |
| A skill clip runs on a track with flag 0x20 | 7 |
| Any other skill clip | 5 |

**The handlers:**

| State | Handler |
|---|---|
| 0, 8, 9 | `handleIdleAnimation` (`0x109D20`, **matched**) |
| 1 | `handleWalkRunAnimation` (`0x108238`) |
| 2, 3, 12, 15, 17 | `handleTurnAnimation` (`0x10AE38`) |
| 4 | `handleSidestepAnimation` (`0x107CE8`) |
| 5, 6, 16 | None: only the idle overlay stops |
| 7 | `handleSkillIdleAnimation` (`0x1099A8`, **matched**) |
| 10 | `handleImpatientIdleAnimation` (`0x10A618`) |
| 11 | `handleRunStopAnimation` (`0x1094C0`) |
| 13, 14 | `handleFreeMoveWalkRunAnimation` (`0x108DE0`) |
| 18 | `handleSitToIdleAnimation` |

Every handler but the idle ones (0, 7, 8, 9) and 18 stops the idle overlay first.

**Placing the Sim.** Nothing is placed while a clip is still loading. The drawn position
(`+0xD4`) is the route position (`+0xA8`) with a height added when `enable_uneven_terrain` is on:

- The ground is looked for from the last drawn height, down to 1000 below. When nothing is found,
  the height added is 0.
- With `enable_ik` on and `disable_additional_raycasting` off it is `GetSimTerrainOffset`
  (section 12); otherwise it is 16 × the ground's height.
- A Sim in a container that sits on the water (bit 7 of the container's object data 0x2A) is
  drawn at height 0.

## 14. Idles (proven)

The person's idle state decides which clip plays (`SelectAlgorithmicIdle`, `0x103E60`, and
`handleIdleAnimation`, `0x109D20`, both **matched**):

| Idle state | Standard clip |
|---|---|
| −1 | None |
| 0 | A random idle |
| 1 | 1 |
| 2 | 2 |
| 3 | A random idle. Once the wait passes `MiscTweakTool::kImpatientWaitTime` (`0x4A7918`, 3 s), `handleIdleAnimation` plays 0x42 |
| 4 | 0x4D |

- `handleIdleAnimation` picks again when the running idle ends, or at the moment the wait passes
  that limit. Only state 3 counts the wait; the other states set it back to 0.
- **A low motive replaces the idle** when its clip is wanted (bit 20 of the animator's flags,
  `0x6AC`): clip 0x3C for motive 5, 0x3A for 9, 0x3E for 7, 0x3F for 8, 0x40 for 14, 0x3D for 15,
  and 3 for any other. It starts only once it has loaded. `handleSkillIdleAnimation` does the same
  on the skill's track.
- An idle that follows a turn blends in over `BlendingTweakTool::kTurnToIdleBlendTime`
  (`0x4A78B0`), 0.3 s.

**At the end of a route** (`endFollowDone`, `0x104BB8`, **matched**) the Sim is put on the route's
last point but one, or on its own tile when the route has fewer than two points. An idle starts
unless the Sim is in a portal or a main clip is still valid. It blends in over
`kDefaultBlendTime`, but with no blend for the chimp, the boar and a wading Sim.

## 15. Sidesteps and free-move collision (proven)

**Sidestep** (`followSidestepUpdate`, `0x104E20`, **matched**). The styles 5, 6 and 7 are the
parts of one step, by the clip's position on its track:

- 5 becomes 6 past `kSidestepStartMotionTrackPos` (`0x4A78E8`, 0.25), 6 becomes 7 past
  `kSidestepStopMotionTrackPos` (`0x4A78EC`, 0.7), and 7 becomes 5 again when the clip is back at or
  before the first one.
- When the play rate times the time multiplier is 2 or more, the style is always 6.
- Styles 5 and 7 have speed 0, so the Sim only moves in the middle part.

**Collision while the player steers** (`CheckCollision`, `0x108BC8`, **matched**). It works in
tiles, with x and y swapped against the animator's, and a Sim radius of 0.06 (`s_simRadius`,
`0x4A78F4`). When the first test hits, the move ends at the hit:

1. The environment, and after a hit the environment again for the shortened move.
2. The objects, but never for a ghost. After a hit, the environment and then the objects again.

## 16. Which clip a primitive names, and its events (proven)

`resolveSkillForPrimitive` has one version for the Animate primitive (`0x1038D8`) and one for Idle
(`0x1036E8`), both **matched**. The clip's number is the operand's, or the value of the parameter
that the operand names; then the object is the stack object instead of the controlling one. The
operand's source picks the table: 0 the object's own, 1 the global one, 2 the person's stock
clips, 3 the miscellaneous ones. A parameter out of range is error 8, and source 0 without an
object is error 0x17.

**The event clock** (`UpdateProcessSkillEvents`, `0x103370`, **matched**): each update adds
1000 × dt × the time multiplier × |the track's speed| milliseconds. The main clip keeps the
fraction for the next update; the effects overlay drops it. A looping clip that passes its end
starts its events again from 0. When the overlay's track is gone, all its remaining
events fire at once.
