# Weather

What `WeatherManager` (the one instance at `Globs::pWeatherManager`, 0x50A6A4) decides: which
weather comes next, how long each step lasts, and what damage the weather does to objects and
Sims. Motive 6 and the rain and wind levels it reads are in [bhav.md](bhav.md), "Motive 6 and
the weather"; the trip that plays the weather through hour by hour is in bhav.md, "Lot
transitions", and [plans.md](plans.md), "The order of a trip".

**Proven** means the PS2 function matches byte for byte, or is parked with complete logic and
only registers or scheduling wrong. **Read** means read on PS2 and not matched. **Likely** means
read on Wii only. **Open** means not read. Table values are from the disc's `world` quickdata
(`tools/gamedata.py`); they are what the code reads, quoted so a port can check its own reader.

| Function | PS2 | Status |
|---|---|---|
| `WeatherManager::AdvanceTime` | 0x353B28 | Proven, matched (round 11) |
| `WeatherManager::ChooseNewWeatherState` | 0x354468 | Proven, matched |
| `WeatherManager::GetDamageEvents` | 0x353740 | Proven, parked: 198 of 250 words aligned, registers |
| `LotManager::ApplyDamageOverTimeOnLotLoad` | 0x1FD1B8 | Read (bhav.md) |
| `WeatherManager::SetWeatherState` | 0x352ED8 | Open on PS2 |
| `WeatherManager::Update` | 0x353C48 | Likely (Wii) |
| `ApplyGlobalDamage`, `AddPossibleWeatherEvent`, `TriggerEarthquakeEffect`, `Init` | inlined or unnamed on PS2 | Likely (Wii) |

## The manager's tables

**Proven** for the offsets PS2 code reads; the table types are Wii's (`Init` fills each with
`ERQuickdata::GetTable<T>`):

| Offset | What |
|---|---|
| 0x00 | The `world` quickdata |
| 0x04 | Table `WeatherState` |
| 0x08 | Table `WindLevelRef` |
| 0x0C | Table `RainLevelRef` |
| 0x10, 0x14 | Tables `FogLevelRef`, `WeatherSounds` (not read here) |
| 0x18 | `WorldData`'s one row (`EGlobal::GetWorldData`) |
| 0x1C | 12 ints: per month, the sum of every state's weight (Wii's `Init` adds them up) |
| 0x4C | Flags; `AdvanceTime` clears bit 0 when the step changes |
| 0x50 | The weather's clock, a `GameTime` |

A `WeatherState` row is 0xC bytes: `+0` its steps (a `VECTOR` of 0x24-byte `WeatherSequence`
entries, listed in bhav.md), `+4` a `VECTOR<int>` of 12 month weights, `+8` a number (0 to 3,
the row's own index on the disc).

## Choosing the next weather

**Proven, matched** (`ChooseNewWeatherState`). When the last step of a state runs out,
`AdvanceTime` calls this:

1. Nothing happens without the quickdata or the state table.
2. The month is the weather clock's month less `GameTime::EpochMonth` (0x4B6726), and 0 if
   that is negative.
3. The draw is `rand() % total`, where total is that month's sum at `+0x1C`.
4. The states are walked in table order (sorted by name), adding each one's weight for the
   month; the first whose running sum is above the draw is set with
   `SetWeatherState(name, 0, false)`, from its first step.

So each state's weight is its chance in thousandths, because every month's weights add up to
1,000 on the disc:

| Month (from the epoch) | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `clear` | 765 | 785 | 815 | 835 | 840 | 845 | 845 | 830 | 815 | 745 | 715 | 695 |
| `rainy` | 215 | 195 | 165 | 145 | 140 | 135 | 135 | 150 | 165 | 235 | 265 | 285 |
| `hurricane` | 10 | 10 | 10 | 10 | 10 | 10 | 10 | 10 | 10 | 10 | 10 | 10 |
| `stormy` | 10 | 10 | 10 | 10 | 10 | 10 | 10 | 10 | 10 | 10 | 10 | 10 |

A clear spell lasts 6 hours ± half an hour (bhav.md has every state's steps). A state can follow itself: clear after clear is the common case.

The loop's test is the table's row count, not the index against it, so it ends only when the
draw falls under the running sum. Since the totals are the sums of the same weights, it
always does; a port with its own tables must keep that true.

## Weather events

**Likely** (Wii `AddPossibleWeatherEvent`, `AddWeatherEvent`, `TriggerEarthquakeEffect`; on PS2
the list's count is at `+0x434`, Wii `+0x430`). The manager keeps the last 100 changes of
weather in a ring, oldest first, each 8 bytes:

| Offset | What |
|---|---|
| 0 | When, a `GameTime` |
| 4 | Type, `u16`: 0 the wind level changed, 1 only the rain level, 2 an earthquake |
| 6 | The wind level then, `u8` |
| 7 | The rain level then, `u8` |

An event is added when the wind or rain level differs from the newest event's, and on an
earthquake: a type 2 event at the quake, then a type 0 event with the levels as they are. The
save writes the ring as 100 × (s32, s16, s8, s8) (see [world.md](world.md)).

Wind level names (`ms_szWindLevelNames`, 0x49AF78) are Calm, Light, Moderate, Heavy and
VeryHeavy, 0 to 4; rain (`ms_szRainLevelNames`, 0x49AF90) None, Light, Moderate, Heavy and
VeryHeavy. A level of 5 or more is ignored (proven, `GetDamageEvents`).

## What the weather damages

**Proven** for the tables and the sums (`GetDamageEvents`); the meaning of each type comes
from the armour rules in bhav.md (`CalcArmorAgainstDamage`), which match. A damage event is
four `s16` amounts: three damage types and the skin. Each wind and rain level has a damage
per hour for each (`WindLevelRef +0x14`, `RainLevelRef +0`, each a `VECTOR<float>`):

| Level | Type 0 | Type 1 | Type 2 | Skin |
|---|---|---|---|---|
| Wind Calm | 0 | 0 | 0.0417 | 0 |
| Wind Light | 0.3 | 0 | 0.0417 | 0 |
| Wind Moderate | 0.6 | 0 | 0.0417 | 0 |
| Wind Heavy | 0.7 | 0 | 0.0417 | 0 |
| Wind VeryHeavy | 1.0 | 0 | 0.0417 | 0 |
| Rain None | 0 | 0 | 0 | 3.0 |
| Rain Light | 0 | 1.0 | 0 | 0 |
| Rain Moderate | 0 | 2.25 | 0 | 0 |
| Rain Heavy | 0 | 2.5 | 0 | 0 |
| Rain VeryHeavy | 0 | 2.75 | 0 | 0 |

So type 0 is wind, type 1 rain, type 2 a slow wear of a point a day whatever the weather, and
the skin takes 3 an hour when it isn't raining: the sun. Walls absorb wind and roofs rain and
sun, as bhav.md's armour rules say.

Each level (one per house, `Level::LevelData`, 0x20 bytes) scales these by its `+0x10`, a
`VECTOR<float>` of four. On the disc most levels have 1, 1, 1, 1; six have 0.75, 0.75, 1, 0.5;
two have 0, 0, 1, 0. Its flags at `+4`: bit 9 turns off wind and rain damage (set on the
first level only), bit 10 earthquake damage (set on none).

An earthquake's damage is `WorldData +4`, a `VECTOR<float>`: 100 of type 0 and nothing else,
each scaled by a random number from 0 to 1 (`Effects::Rand2f`, inlined). **Likely** (Wii
`TriggerEarthquakeEffect`): unless the manager's flags have bit 10, a quake sets bit 1 of
simulator global 0x2C, adds that random damage to the live accumulators below, and sets the
next live damage time to now plus `WorldData +8`, 120 seconds, so it lands two minutes later.

**Likely** (Wii `Update`): a quake starts when `Rand2f` is below the level's `+0xC`: 0.01 on
every level but one, which has 0.3. How often that is tested isn't read. The levels' `+8` is
86,400 (a day) on all but that same level, which has 43,200; what reads it isn't known.

### Damage while on a lot

**Likely** (Wii `Update` and `ApplyGlobalDamage`). On the lot being played, once the clock
passes the next damage time (`+0xEC` on Wii), the hours since then (at least 1) are counted
and the next time set an hour on. Unless the flags' bit 9 is set, or there is no simulator or
house, each hour:

1. For each of the four amounts, the rate is the level's scale times (the current rain row's
   damage plus the current wind row's). The skin's amount counts only while the clock is
   between two times at `+0x444` and `+0x448` (likely sunrise and sunset).
2. The rate is added to an accumulator (`+0xF0` on Wii). At 1 or more its whole part becomes
   the event's amount and is taken off the accumulator.
3. If any amount is above 0, `cSimulator::ApplyGlobalDamage` passes the event on.

This is the damage a port sees in play. Note the `>= 1` here against the `> 1` below.

### Damage for the time away: never applied

**Proven** by the matched caller's registers and `GetDamageEvents`' first test, which is in
the 198 aligned words. `ApplyDamageOverTimeOnLotLoad` (bhav.md) cuts the time since a lot was
left into stretches by the events, and passes each one to `GetDamageEvents(event, start, end,
house, list)` with `start` before `end`. What `GetDamageEvents` would do:

1. Nothing without an event, with a level of 5 or more, without the quickdata, or without
   level data for the house.
2. Types 0 and 1 (unless bit 9): hours = (end − start) / 3600, and each amount's rate per
   hour is (wind damage × scale) + (rain damage × scale). Type 2 (unless bit 10): one hour, and
   for the first three amounts whose earthquake damage exists, rate = `Rand2f` × that damage.
3. For each hour, each rate is added to an accumulator (cleared once per stretch); above 1 its
   floor becomes that hour's amount and is taken off. An hour with any amount adds one event
   to the list.

**But its first test returns when `end >= start`**, so with the times the caller passes it
always returns at once, and no damage is ever added for the time away. The same is true on
Wii: it calls `GameTime::operator>=(end, start)` and returns when it holds. With the times the
other way round the hours would be negative and give nothing either, except an earthquake's.
The armour and the per-object call in `ApplyDamageOverTimeOnLotLoad` therefore never see a
positive total on a retail disc.

A port that copies the game leaves this out; a port that wants what was plainly meant can run
steps 2 and 3 for each stretch.

## Open

- `SetWeatherState` (0x352ED8) and how it starts a step (random length within the variance).
- `Update` on PS2 (0x353C48): the damage clock, the quake test and the step changes.
- The times at Wii `+0x444` and `+0x448`, and what `LevelData +8` is for.
