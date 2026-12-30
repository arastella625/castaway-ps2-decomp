# Plans and crafting

A plan is one thing a castaway can make. This page is what `Plan` and `PlanManager` do on PS2:
how plans load, what unlocks one, what one needs, and what making one does. Primitive 0x2F
(`NotifyPlans`), scope 0x43 and simulator calls 0x3B to 0x3F, which reach this code from a tree,
are in [bhav.md](bhav.md).

**Proven** below means the function matches the game byte for byte, or is parked with complete
logic and only registers wrong. **Likely** means it was read and not matched. Wii readings say so.

| Function | PS2 |
|---|---|
| `Plan::GetName`, `GetDescription` | 0x1B1C50, 0x1B1D28 |
| `Plan::GetLargeShaderSymbol`, `GetSmallShaderSymbol` | 0x1B1E00, 0x1B1F30 |
| `Plan::ChargeTheSimForThePlan` | 0x1B2060 |
| `Plan::DoesSimFillRequirement`, `GetRequirementShader`, `GetRequirementName` | 0x1B2258, 0x1B2410, 0x1B26A0 |
| `Plan::PutItemInInventory`, `GetToolUsed`, `ClayOrSandRequired` | 0x1B2B20, 0x1B2BA8, 0x1B2CD8 |
| `Plan::TryToUnlockPlan`, `IsMadeAtObject` | 0x1B2DA8, 0x1B3048 |
| `PlanManager`'s constructor, `LoadPlans` | 0x1B3138 (parked), 0x1B3338 |
| `GetPlan`, `GetAnyPlan`, `DoesPlanBelongInFilter` | 0x1B3600, 0x1B3738, 0x1B4C30 |
| `SendNotification` | 0x1B3998 |
| `IsPlanUnlocked`, `GetPlanByID`, `GetPlanByGUID`, `GetPlanByTokenID` | 0x1B3D90, 0x1B3E98, 0x1B3FF8, 0x1B4088 |
| `DoStream`, `Reset`, `LockEverything` | 0x1B4150, 0x1B42E0, 0x1B4398 (parked) |
| `UnlockPlan`, `UnlockGroupPlan`, `RelockPlan` | 0x1B4520, 0x1B47A0, 0x1B49C0 |
| `Update`, `ObjectPlanPlaced` | 0x1B4B58, 0x1DE388 |

## How plans load

**Proven** (`LoadPlans`). Every row of the `Plans` table in the objects quickdata is read in
order, 0x60 bytes a row. A row with ID 0, or with neither a GUID nor a token ID, is skipped. The
others each go in one of two lists, by whether **any** of the row's ways to unlock is kind 1:

- yes: the **unlocked** list, and the plan's flag is set;
- no: the **locked** list, and the flag is clear.

The manager has room for 400 plans. The lists keep the order plans were added in, and that is the
order the plan book shows. A plan that unlocks later goes to the **end** of the unlocked list.

`PlanManager` is made the first time something asks for it, and loads then. `Reset` empties both
lists and loads again.

## A row

The fields have no names in the game; these are ours. Every count below is a quickdata vector,
whose length is in the word before its first element.

| Offset | Type | What |
|---|---|---|
| 0x00 | s16 | ID. This is the "first word" simulator calls 0x3C and 0x3D return |
| 0x02 | s16 | Type: 1 object, 2 token, 3 clothing, 6 object and token. 4 and 5 exist too, below |
| 0x04 | s32 | GUID of the object it makes |
| 0x08 | s16 | Token ID it makes. For type 3, the clothing |
| 0x0C | ptr | Catalog entry: name `+4`, description `+8`, small shader `+0xC`, large shader `+0x10`, category `+0x14` |
| 0x10 | s16 | Group, for `UnlockGroupPlan`. A goal's number, or a book's or page's |
| 0x14 | 5 ptrs | The resource tokens it uses |
| 0x28 | u16s | How many of each resource |
| 0x2C | u8s | Each requirement's kind |
| 0x30 | u8s | Each requirement's type |
| 0x34 | u8s | Each requirement's level |
| 0x38, 0x3C | u8s | Motives shown in the catalog, and their values |
| 0x40, 0x44, 0x48 | u8s, s8s, s8s | Motives that building it changes, and the smallest and largest change |
| 0x4C | u16s | Each way to unlock it: the kind |
| 0x50 | s16s | The chance in percent, or the bonus for kind 9 |
| 0x54 | s32s | The notification's value |
| 0x58 | u16s | The skill or tool level for kinds 9, 11 and 12 |
| 0x5C | s16 | The skill it improves. Wii: 10 to 18 mean person data 9, 10, 11, 14, 16 and 17 among them |

## What unlocks a plan

**Proven** (`SendNotification`, `TryToUnlockPlan`).

### Notifications

Something happens, and `SendNotification(n, value, Sim)` is called. Primitive 0x2F is its only
caller. **It does nothing unless the Sim is the selected one (misc flag 2), or n is 3 or 6.**

| n | First | Then tries locked plans with |
|---|---|---|
| 1 | Unlocks plan `value` quietly, and stops | |
| 2 | | kind 5, value |
| 3 | A plan was made. Redoes the rooms' styles; `GoalUnlock::PlanMade(value)`; a plan of catalog category 1 is **locked again**, unless it's 0x66, 0x1D9 or 0x1DA | kind 4, value = the plan |
| 4 | `GoalUnlock::ResourceHarvested(value)` | kind 2, value = the resource |
| 5 | Object `value`, or stops if there's none | kind 3, value = the GUID of its **master** selector |
| 6 | `LotManager::EventHappened(value)`; events 3, 14, 5, 7 and 13 unlock goals 0xDD, 0x83, 0xE7, 0x1A5 and 0x85 | kind 6, value |
| 7 | `LotManager::LotEntered(value)` | kind 7, value = the lot |
| 8 | Object `value`, or stops if there's none | kind 8, value = its **own** GUID |
| 9, anything else | | kind 0 |
| 10 | `LotManager::TransitionUsed(value)` | kind 0 |
| 11 | `UnlockGroupPlan(value)` quietly, and stops | |

After the last column's step, sound `0x8335FCBB` plays **once** if any plan unlocked.

### Whether one plan unlocks

`TryToUnlockPlan(kind, value, Sim)`:

1. Find the first of the plan's ways to unlock with this kind **and** this value. None is no.
2. Every **other** way must allow it:
   - If the **matched** way is kind 11, the Sim's person data `value` / 100 must be at least the other way's level. (**A bug in the game**: it means to test the other way's kind. Kind 11 is never sent as a notification, so this never runs, and a minimum skill has no effect.)
   - If the other way is kind 12, the tribe must have tool `value` at that way's level. The same slip: `value` is the matched way's, not the tool's.
3. The chance is the matched way's. Each other way of kind 9 adds its own chance for every point the Sim's person data `value` / 100 is above that way's level.
4. It unlocks when a random number from 0 to 99 is **at most** the chance. So 99 is certain, and 0 is still one in a hundred.

| Kind | Meaning |
|---|---|
| 1 | Unlocked from the start |
| 2 to 8 | A notification, above |
| 9 | Skill bonus to the chance |
| 11 | Minimum skill (never works) |
| 12 | Needs a tool |

### The rest

- **`UnlockPlan(id, _, quiet)`** moves the plan to the end of the unlocked list, sets its flag, and returns 1; 0 if it's unlocked already or there's none. It plays the sound unless quiet. The second argument is never read.
- **`UnlockGroupPlan(group, quiet)`** does that for every locked plan of a group, and returns whether any moved. This is how a finished goal gives plans.
- **`RelockPlan(id)`** moves it back to the locked list.
- **`GetPlanByID(id)`** looks in only the list the flag names. `GetPlanByGUID` looks in both, unlocked first. `GetPlanByTokenID` does too, but finds **type 2** only, so not type 6.
- **`IsPlanUnlocked(id)`** is the flag. Asking about an unknown ID adds it to the map, as locked.
- **Cheats** (simulator calls 0x3B, 0x3E and 0x3F): show every plan, ignore requirements, unlock everything. With "show all" on, every plan that exists counts as unlocked.

### In a save

`DoStream`: an s16 count, then that many s16 IDs, the unlocked plans in list order. Reading one
locks every plan and then unlocks those, so the book's order is kept.

## What a plan needs

**Proven** (`DoesSimFillRequirement`, `IsMadeAtObject`, `ChargeTheSimForThePlan`). A plan has two
kinds of needs: requirements, which are only tested, and resources, which are used up.

| Kind | Type | Filled when |
|---|---|---|
| 1 tool | 1 knife, 2 sword, 3 axe, 4 hammer, 5 chisel, 6 hoe | The tribe's inventory has that tool at the level or better |
| 2 skill | Person data index **plus one**: cooking 9, charisma 10, mechanical 11, creativity 14, body 16, logic 17 | The **player Sim's** person data / 100 is at least the level |
| 3 object | 1 workbench, 2 forge, 3 fire pit, 4 stove, 5 to 8 four special objects | The plans were opened at that object. A workbench must be the level or better |

A tree opens the plans at an object by number: 26 forge; 27, 28 and 29 workbenches of level 0, 1 and 2;
30 to 33 the special objects, whose GUIDs are `0x328C1154`, `0x1FFD5E86`, `0x3C387FB2` and
`0xECF8703A`. Any other number matches type 0, so fire pit (3) and stove (4) requirements are
**never** met through this function. How those are cooked at is **open**.

An out-of-range requirement is not filled, and neither is a tool with no tribe inventory. With
"ignore requirements" on, all are filled.

**Resources.** `ChargeTheSimForThePlan` checks that the tribe has enough of **every** resource, and
only then removes them all. It returns 0, having removed nothing, if any is short. With "ignore
requirements" on it returns 1 and removes nothing.

## What making one does

1. **The player picks it** in the crafting screen. **Likely** (`KFTTarget::SetVariable`, 0x2F0C30):
   - Types 1 and 5 go to the placing screen. The resources are used when the placing is **confirmed** (0x2F2560), so cancelling costs nothing.
   - Any other type uses its resources **at once** and closes the screen. The plan's ID is kept for the tree.
2. **The Sim makes it.** Trees do this. Scope 0x43 tells them how:
   - **In the inventory** (proven, `PutItemInInventory`): clothing always; types 2 and 6 unless the token is 0x13; anything else unless it has an object requirement.
   - **On the ground**: when it has any object requirement. Proven where `PutItemInInventory` inlines it.
   - **The tool in the hand** (proven, `GetToolUsed`): type 4, or token 0x35 or 0x71 to 0x77, is 6. Using clay or sand (tokens 0x7C and 0x70) is 5. Otherwise the greatest of the required tools: knife or sword 1, hammer 2, chisel 3, type 16 4. None is 4 for clothing, else 0.
   - **The motion**, Wii, **likely**: from that tool, 1 gives 6, 3 gives 1, 4 gives 5, 5 gives 3, 6 gives 4, 2 gives 1 or 9 at a forge, anything else 2.
3. **The tree sends notification 3** with the plan's ID, which counts for goals and other plans' unlocks, and locks a one-off plan again.

**Placing an object counts as making its plan for goals only** (proven, `ObjectPlanPlaced`, called by
the placing screen): `GoalUnlock::PlanMade` with the plan of that GUID, except for definition types
5, 8 and 14. It sends no notification 3, so it unlocks no plans.

## The lots that notifications open

**Proven** (`LotManager`, 0x1FC9F0 and around). `LotManager` has 27 lots and 71 ways between lots,
numbered from 1. A lot has a "visited" flag (1) and a "has a tiki" flag (2), and the time the
tribe last left it. A way has three flags: 1 and 2, which scope code asks for together or the
first alone, and 4, used.

| Notification 6, event | What it does |
|---|---|
| 3 | This lot has a tiki, and it's the home one |
| 4 | Closes ways 1 and 2 (clears flag 1), opens 3 and 4 |
| 5 | Opens 15, 16 |
| 6 | Opens 33, 34 |
| 7 | Opens 43, 44 |
| 8 | Opens 67 to 70 |
| 9 | Opens 11 to 14, 53 and 54; unlocks 4/0x11 and goal 0x20A |
| 10 | Ways 49 and 50, flags 1 and 2 |
| 11 | Ways 31 and 32, flag 2 only |
| 12 | Opens 29, 30 |
| 13 | Opens 71, and sets flag 1 one past the end (way 72, which nothing can ask about) |
| 14 | Unlocks 4/0x12 |
| 15 | This lot has a tiki |
| 16 | Ways 21 and 22, flags 1 and 2 |
| 17 | Ways 25 and 26, flags 1 and 2 |
| 1, 2, others | Nothing |

"Opens" is flag 1 set; 4/0x11 is kind 4, index 0x11 of `GoalUnlock`.

**What sends each event. Proven from the disc** (every NotifyPlans node, opcode 0x2F, with notification 6). The trees never write the number: they pass global constant table 0x130, titled **Plan Events**, by index (scope 0x1A, data `0x5800 + index`). Its labels name the events. Notification 6 is sent whoever the Sim is: `SendNotification` lets 3 and 6 through for any Sim.

| Event | Plan Events label | Sent by |
|---|---|---|
| 1 | Earthquake | `zz_move_a__tron` "Cheat - Special - Earthquake" |
| 2 | Hurricane | No tree |
| 3 | Home Tiki Lit | `home_tiki` "Interaction - Declare Home Lot" |
| 4 | Brambles Opened | `portal_brambles` "Interaction - Clear Brambles" |
| 5 | Raft Made | `crafting_sg` 0x2019 "Crafting - Finish", when its parameter 0 (the plan) is 0x6C |
| 6 | Rope Bridge Made | "Crafting - Finish" with plan 0x6F; `portal_ropebridge` "Interaction - Craft Bridge" |
| 7 | Canoe Made | "Crafting - Finish" with plan 0x6D |
| 8 | Ancient Staircase Opened | `portal_ancientstaircase_exterior` and `_interior` "Interaction - Inspect" |
| 9 | Forge Repaired | `crafting_sg` "Repair - Forge"; also `controller_weather` "Interaction - Trigger Weather" |
| 10 | Steam Vent Opened | `portal_steamvent` "Interaction - Inspect" |
| 11 | Quicksand Opened | `scenery_portal_quicksand_pillar` "Interaction - Inspect" |
| 12 | Secret Door Opened | `portal_secretdoor` "Interaction - Inspect" |
| 13 | Catamaran Made | "Crafting - Finish" with plan 0x6E |
| 14 | Radio Made | No tree |
| 15 | Tiki Made | `home_tiki` "Function - Main", for the Sim in temp 0 |
| 16 | Secret Passage Opened | `scenery_portal_secretpassage_rock` "Interaction - Inspect" |
| 17 | Skull Rock Opened | `portal_skullrock_jungle` "ct_portal_arrive" |

The table's order isn't the values' order: index 13 is 15 (Tiki Made) and index 14 is 14 (Radio Made). `zz_move_a__tron` "Cheat - Unlock - Events" passes the index in temp 0 (index 0x7F).

So **lot_05's raft route to lot_07 (ways 15 and 16) opens when a Sim finishes crafting plan 0x6C**: the tree sends notification 6 with event 5, `SendNotification` calls `LotManager::EventHappened(5)` (`0x1FC9F0`), and that sets bit 0 of the flags of ways 15 and 16. Nothing else opens it, apart from the unlock-everything cheat (`UnlockEverything`). The open flags are saved with the neighbourhood (`LotManager +0xDA`). `Reset` sets bit 0 only where table 0x200B, Default Locked State, is 0, so a way locked there waits for its event.

- **Notification 7** (`LotEntered`), the first time only: the lot is visited and its time is now. From lot 2 up, 4/8 and 4/10 unlock; from lot 8 up, goals 0x3F1 to 0x3F6.
- **Notification 10** (`TransitionUsed`): the way's flag 4. The way isn't opened by using it.
- **Time away** (`SetTimeSinceLastLotExit`): globals 0x25 and 0x26 (scope 6) become the whole **game** minutes and hours since the tribe left this lot, or -1 when over 32,767. A lot never visited counts from now, so 0. The clock is the simulator's date and time globals, so real time doesn't matter.

## Which plans a page shows

**Proven** (`DoesPlanBelongInFilter`). Filter 0 shows everything. When the plans were opened at an
object, only plans made at it pass, whatever the filter. Then, by catalog category when that's above 0:

| Filter | Categories | Filter | Categories | Filter | Categories |
|---|---|---|---|---|---|
| 1 | 11 to 16 | 10 | 5 | 18 | 19 |
| 2 | 17 to 23 | 11 | 6 | 19 | 24 |
| 3 | 1 | 12 | 8 | 20 | 17 |
| 4 | 11 | 13 | 7 | 21 | 18 |
| 5 | 16 | 14 | 9 | 22 | 20 |
| 6 | 12 | 15 | 10 | 23 | 22 |
| 7 | 13 | 16 | 2, 3 | 24 | 21 |
| 8 | 14 | 17 | 4 | 25 | 23 |
| 9 | 15 | | | | |

With no category:

- filter 1: type 5, and type 1 objects whose definition `+0x8A` isn't 0 or 9;
- filter 2: clothing;
- filter 3: types 2 and 6 whose token is a tool (token flag 1);
- filters 10 to 17: type 1 objects by the definition's room bits (`+0x50`). With `+0x8A` 0: filter 10 is bit 1, 11 is 0x80, 13 is 2, 14 is 0x10, 15 is 8, 16 is 0x40. With `+0x8A` 9: filter 12 is bits 3, filter 15 bits 0x30.

## Thought balloons

**Proven** (`Update`). The manager keeps a queue of plans to show in a thought balloon. Each stays
0x7D0, less 0x2A a call. What puts plans in the queue is **open**: nothing matched so far does.

## Cooking picks a dish by its ingredients

**Proven** (`IngredientManager::FindFoodResult`, 0x1FC400). Four ingredient IDs, 0 for none, are
compared with each row of the `FoodResult` table (0x48 bytes: the dish's ID at 0x00, up to four
pointers to `Ingredient` rows from 0x04). Order doesn't matter, and an ingredient given twice counts
once. The first row with the same set wins; no row with it means no dish. Its caller is
the code around 0x2A0F80, not read. A plan isn't involved.

## Going to another lot

**Proven** (`LotManager::CanSimGetToLot`, 0x24FD60). Nobody can travel to a lot that hasn't been
visited, whatever ways are open. For one that has, the lot graph is searched
(`LotToLotTransition::BuildTransitionList`, 0x1FDD30).

**Proven: matched byte for byte** (BuildTransitionList). It is a best-first search over the 27 lots,
and it only follows ways somebody has **already used** (flag bit 2), not every open way. The cost of
a step is below; the `(int)` drops the fraction, and each step is rounded on its own:

    1 + distance + (int)(energy + hours * 0.3)

- `energy` is the way's energy, less the body discount when the Sim's body skill reaches the way's
  minimum.
- `distance` is 0 when the lot reached has a number between the two ends of the trip. Otherwise it is
  how far its number is from the destination's.

The answer is the list of ways in order, with the energy, hygiene and hours added up. In that total
only, a way that takes no time counts as a quarter of an hour. So the map screen charges 15 minutes
for each free way, and a portal charges nothing.

For a port, in the order the code does it:

1. No neighbour with that ID: false, and the three totals aren't touched. Otherwise they start at 0.
2. One node for each lot, 1 to 27. The first lot goes on the open list with cost 0. Each lot's ways
   are tried in the order of their numbers.
3. Take the open lot with the lowest cost. The list is searched from its newest entry and only a
   strictly lower cost wins, so **of two equal lots the one added last goes first**. An empty list is
   false.
4. If it is the destination, walk back to the start, adding up the totals, turn the list round, end it
   with a 0, and return true. Asking for the lot you start on is true, with an empty list.
5. Otherwise mark it done, and for each used way out of it to a lot not done yet: work out
   `this lot's cost + the step`. A new lot goes on the list. One already on it takes the new cost and
   way only if the cost is strictly lower.

**The list holds the ways' numbers, 1 to 71, not lots.** So GenericSimCall 0x40, which gives its last
entry, gives the way a visitor comes onto this lot by, and the caller can look for the portal with that
number. The lot a way leads to is `GetTransitionEnd`.

`UpdateAvailability` runs first and marks which ways are open for a Sim other than the player's, but
the search doesn't read the mark. An open way nobody has used is never part of a route.

## The order of a trip

**Proven by reading on PS2**, unless a step says otherwise. Two state machines do the work:
`ELiveMode::Update` (0x268F80) on the old lot, and `ChangeHouseLoadHouse::Update` (0x267C28), which
has 27 numbered stages and runs one or more each frame.

On the old lot:

1. The portal's tree (or the map) runs LotTransition. It marks who is travelling (person data 0x2B,
   the lot left; 0x2E, the way) and sets EGlobal's transition flag. Nothing else happens at once.
2. After that tick's simulation, `ELiveMode::Update` sees the flag. It saves the house into the
   neighbourhood file in memory (`SaveHouse`, 0x2063A8), then saves the neighbourhood, and starts the
   loading screen.
3. The old house is unloaded, and the time is stamped as that lot's exit time. The call graph proves
   the stamp; **likely** for its place in the order.

On the new lot, by stage:

| Stage | What happens |
|---|---|
| 0 | The weather is suspended, the game mode becomes 3 and the UI stops updating |
| 1 to 3 | Datasets load, the interactor and camera reset, and unused resources are freed |
| 4 | `SetCurrentHouse`, then **`LotManager::LotEntered`**: the lot counts as visited before it exists |
| 5 | The new house is made current |
| 6 to 9 | Music and sounds stop, and the old family is taken off the house |
| 10 | **The lot loads** (`Neighborhood::LoadHouse`). Its load trees run here: the scenario makes the Sim, out of the world, and queues the portal's Arrive |
| 11 to 15 | Waits for the loader |
| 16 | `EHouse::Init` |
| 17 to 20 | The camera's window, then two house updates |
| 21 | `House::EnterLiveMode`, then `GiveBasicItems` |
| 22 | The game mode and the sounds resume |
| 23 | The simulator gets its mode and resumes, and global 0x18 is set to 0 |
| 24 | **The weather resumes**, at the time the trip began. The camera resets, the screen draws again, and the Sim who travelled becomes the selected one |
| 25 | **`PerformLotToLotTransition`**: the weather plays through the trip's hours one at a time, the clock moves on, and the new lot's objects take the damage for the time since it was last left |
| 26 | The HUD is told, and the state ends |

Then live mode ticks again. The Sim's queued Arrive idles one tick, **stands the Sim on the portal's
routing slot 1**, and charges the energy and hygiene. "Where Arrive puts the Sim" in
[bhav.md](bhav.md) has the slots.

For a port, the parts that are easy to get wrong:

- The load trees see the clock from **before** the trip. So does `SetTimeSinceLastLotExit`, which fills
  globals 0x25 and 0x26 during the load: the time away leaves out the trip itself.
- The damage for the time away is meant to see the clock from **after** the trip and land on the
  lot **entered**, but on a retail disc it **never lands at all**: `GetDamageEvents` returns at its
  first test for every stretch. [weather.md](weather.md), "Damage for the time away", has the proof.
- The clock moves before the Sim is on a tile, and the needs are charged after.

The first load into live mode (new game, saved game or free play) is another state,
`LiveModeInitState::Update` (0x266BC0), with 33 stages. It calls `PerformLotToLotTransition` with no way
(0), and only when the load type is 4, the map.

## Basic tools come back

**Proven** (`InventoryItems::GiveBasicItems`, 0x1FB320). When global 10 is 2 or more, the tribe gets
one each of tokens 15, 2 and 1 if it has none. Who calls it is open.

## Open

- Plan types 4 and 5. Type 5 looks up its plan ID in a table of 39 entries at 0x499DD0 (24 bytes each), which the placing screen reads.
- What makes a plan with a fire pit or stove requirement, types 3 and 4.
- What notifications 2, 5 and 8 stand for. Their senders are trees, so the trees' names would say. (6 is a Plan Event, above.)
- The third list in `PlanManager` (0x4B78), which only its constructor touches.
