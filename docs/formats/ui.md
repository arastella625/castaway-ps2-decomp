# UI: the interaction menu, the HUD and crafting

How the game places, sizes and fills the interaction menu: the Flash (Apt) movie
`tsc5_interaction_menu`, driven by `ActionMenu`. Read on PS2, with Wii for the names. Addresses
are PS2 unless they say Wii. **Proven** means read in the PS2 code, or matched; **likely** means
read on Wii only, or inferred from where something is used.

The short version for a port:

- **Where:** the game passes one point, in the movie's 640 × 448 stage units.
  - **In direct control:** the fixed point **(320, 254)**.
  - **Otherwise:** the **cursor's position**.
  - The game never projects the object to the screen, and never offsets or clamps the menu itself.
- **Scale:** Apt is told the stage is 640 × 448 and the PS2 renders at 640 × 448, so the stage
  is the whole screen, drawn 1:1. Nothing is scaled by item count.
- **Layout:** row height, which way the list grows, and how many rows show all belong to the
  movie's own ActionScript. The game passes only the point, the item count, the highlighted item
  and the movie's last choice, and serves the text through the variables below.

## Where the menu opens

**Proven, PS2: `ActionMenu::ShowMenu`** (`0x2C1E18`; Wii `ShowMenu__10ActionMenuFb`).

1. `x = 0x140` (320) and `y = 0xFE` (254).
2. If the `InteractorManager` is initialised (`0x178030`), it asks `GetPlayerInteractor(0, 0)`
   (`0x177F18`). Type 0 is the `DirectInteractor`, the analogue-stick direct control.
   - **There is one:** it's kept at `+0x1AC` and the point stays (320, 254).
   - **There isn't:** the point is `CURTarget::Instance()->GetPosition(&x, &y)` (`0x2802E0`).
3. `VisibilityCallfunction(true, count, x, y, refresh)` sends it to the movie (below).

**The cursor is in stage units. Proven:** `CURTarget::GetPosition`
(`0x2802E0`, matched) returns `+0x8C` and `+0x90`.
- **Bounds:** `CURTarget`'s constructor (`0x278BF0`) sets them at `+0x9C`/`+0xA0` = 0/`0x280` (x) and
  `+0xA4`/`+0xA8` = 0/`0x1C0` (y).
- **Clamping:** `ClampCursor` (`0x2801F0`) keeps the cursor inside them. `SetPosition` (`0x280180`)
  clamps it and passes it to the cursor's own movie as `cursorSetPos(x, y)`, formatted with `%d`.

So the cursor is 0 to 640 by 0 to 448, the same space as the menu's stage. The point is where
the cursor is when the menu opens, not where the object is. In direct control there's no cursor,
and the menu opens at (320, 254), a little below the middle of the stage.

Wii has extra statics for its pointer: `m_ActionMenuPosition_BottomX` = 0.834,
`m_ActionMenuPreviousObjectIcon_X` = 0.6 and `m_ActionMenuNextObjectIcon_X` = 0.805. Its
`ShowMenu` also gives the pointer a hit box:
`SetBoundingBox(0.834 − 0.65, 0.68 − 0.12 × n, 0.834, 0.68)`, with n = min(item count, 6), or 2
when `+0x1B8` is set. **Likely, Wii only,** in screen fractions. This suggests a list of up to 6
rows, each 0.12 of the screen high (about 54 of 448), growing up from 0.68 (about 305) and
spanning x 0.184 to 0.834 (about 118 to 534 of 640). PS2 has none of this: its menu doesn't need
a hit box.

## Scale: stage to screen

**Proven, PS2 and Wii.** `AptAuxPCEorGL_Initialize` (`0x301E90`) fills Apt's init callbacks.
- **The stage size:** `+0xA4` is `getStageWidth` (`0x344108`), returning 640.0, and `+0xA0` is
  `getStageHeight` (`0x344118`), returning 448.0. Wii stores its `getStageWidth__Fv` and
  `getStageHeight__Fv` in the same two slots, with the same values (`0x44200000`,
  `0x43E00000`).
- **The renderer:** PS2's renderer (`0x4A0728`, also used by the Apt glue) is set up at `0x419C38`
  with 640 at `+0x18` and `+0x2CC`, and 448 at `+0x1C` and `+0x2D0`.

So the stage is the screen, 1:1. Nothing in `ActionMenu` scales the movie or depends on the item
count. **For a port:** scale the 640 × 448 stage uniformly to the window, and map every point the
game passes the same way.

## What the game passes into the movie

Every call goes through `AptViewer::NewCallFunction` (`0x306610`, viewer at `0x52570C`), with
the arguments as strings. The `%d` format is `0x4CFC10`.

| Call | Arguments | When | Where |
|---|---|---|---|
| `imuShow` | x, y, count | The menu opens | `VisibilityCallfunction` `0x2DFB08`, called from `ShowMenu` |
| `imuRefresh` | count, then `"1"`, `"0"` | Straight after `imuShow` when count ≥ 3, with `+0x8C` = 1, the item names re-bound from 0 and the icon updated | the same |
| `imuRefresh` | count, `"0"`, `"0"` | `VisibilityCallfunction` with its refresh flag | the same |
| `imuRefresh` | count, selected, saved choice | `DoRefresh` (`0x2DFEF0`): when entering a submenu (0, 0), and on backing out (the selection and choice saved for that level) | `BackOutMenu` `0x2C1FE8`, `AcceptMenu` `0x2C2158` |
| `imuHide` | none | The menu closes | `VisibilityCallfunction` |
| `imuInput` | `"up"`, `"down"`, `"select"` or `"cancel"` | Controller events 0x33, 0x34 and so on, one per press | `Update` `0x2C2370` |
| `imuSetBackdrop` | `"1"` or `"0"` | `"0"` every time the menu is shown, refreshed or hidden. `"1"` from `H2DTarget::Update` (`0x29F940`) on a controller state change when the player's Sim allows it (likely) | `SetBackdrop` `0x2E04C8` |
| `imuShowCount` | none | The harvest count `+0x1CC` has changed | `Update` |
| `imuHideCount` | none | 4 seconds later | `Update` |
| `imuBlank` | none | In `Update` (`0x2C2720`), when `+0x1C4` is set and two checks just before it are both false (one is a virtual call on an object at `+0x138`/`+0x13C` of its vtable; what they test isn't read). `IMU_icon` is reset to `empty` and `+0x1C4` cleared with it | `Update` |
| `imuClearList` | none | The menu ends | `TerminateMenu` `0x2C28A0` |

**What the arguments mean:**
- **count** is `+0x88`, the number of items in the current menu or submenu, uncapped.
- **selected** is `+0x8C`.
- **The saved choice** is the `IMU_Choice` value the movie last reported at that level.
  `AcceptMenu` saves it at `+0x130[level]`, and `BackOutMenu` passes it back.

**The harvest count. Proven** (both functions matched):
- `ActionMenu::SetupHarvestCount` (`0x2E0520`) keeps a count only if it's 1 to 9,998. It's called
  by GenericSimCall 0x11 with t0.
- `Update` then calls `imuShowCount`, plays sound `0x5E91B4E5`, and starts a timer of 4.0 that
  drops 1/60 (`0x49FDC4`) each update. At 0 it calls `imuHideCount` and clears the count.

**There is no `imuScrollArrowEnable` or `imuObjectButtonEnable` on PS2:** neither string is in
the executable. The equivalents are variables the movie reads (below). `imuSetBackdrop` and the
rest are as listed.

### Variables the movie reads

**Proven, PS2: `ActionMenu::GetVariable`** (`0x2C29C8`) and **`GetLocalizable`** (`0x2C2D40`).
The movie asks for these by name. The constructor (around `0x2C1370`) registers them, and
registers the sound callbacks `IMU_SndOpen` to `IMU_SndRefresh`.

| Variable | Value |
|---|---|
| `IMU_exists` | `"loaded"` |
| `IMU_DirectControl` | `"1"` if `ShowMenu` found a direct-control interactor (`+0x1AC`), else `"0"` |
| `IMU_draw_one` | `"1"` if `+0x1A8`, else `"0"`. Set by the menu builder (`0x324D78`) when the object has 3 or more top-level entries and the caller asks for it. The list is then cut to its first interaction. Wii's equivalent is `Set2LineMoreEnable(true)`. See "How the item list is built and ordered" |
| `IMU_show_arrow_left` | `IMU_DirectControl`'s value if `+0x1BC` is set, else `"0"` |
| `IMU_show_arrow_right` | `IMU_DirectControl`'s value if `+0x1B8` is set, else `"0"` |
| `IMU_title` | The object's name (a Sim's own name for a person) |
| `IMU_MoreText` | The UI string `more` |
| `IMU_count` | The harvest count (`+0x1CC`) when above 0, else empty |
| `IMU_00` … | Item *NN*'s name in the current menu, or empty past the end |
| `IMU_icon` | A 2D object, not text; see "The icon box" |

So the arrows are the left and right object-cycling arrows, and they only show in direct control.

**What sets the arrow flags. Proven, PS2**, with Wii's names. Only three places write `+0x1B8` and `+0x1BC`:

- **Cleared:** the constructor (`0x2C142C`) and `TerminateMenu` (`0x2C28A0`) set both to 0.
- **`DirectInteractor::SetLeftArrow(b)`** (`0x176128`) and **`SetRightArrow(b)`** (`0x176150`) write `+0x1BC` and `+0x1B8` on the HUD's (`0x514C04`) action menu (`+0x90`), if there is one.
- **When the menu opens in direct control** (Wii `DirectInteractor::Update`, PS2 `0x14B4B4`), the objects list is `GetInteractionMenuObjectList` (`0x14B7D0`): the cursor-highlighted objects near the Sim. If the list isn't empty and the menu isn't locked, it sets **left off** and **right on if the list has 2 or more objects**.
- **When the player cycles** to another object, `ResetDisplayArrows` (`0x176178`) sets **left = the current object isn't the list's first**, and **right = it isn't the last**. There's no wrap-around: at either end, that side's arrow goes off. The flag rule is proven; that cycling stops at the ends rather than wrapping is likely, from Wii's `Update`, which falls back to the list's last or first object when it finds no next or previous one.

**The visible window. Proven:** `UpdateGetLocalizationItems(sel)` (`0x2DFE40`) binds the movie's
**12 text slots** to the names `IMU_` + `%0.2d` of **max(sel − 6, 0)** onward. So the movie always
holds 12 consecutive item names around the highlighted item: up to 6 before it, and the rest
after. It's called with the selection whenever that changes. Which of those 12 the movie draws,
and where, is in the movie.

**The numbers are absolute item numbers. Proven, PS2.**

- **How a slot is bound.** Slot k (0 to 11) is a buffer at `+0x174 + 4k`. It's filled with `IMU_` and `%0.2d` of start + k, where start = max(sel − 6, 0).
- **How a name is read.** When the movie asks for a name starting `IMU_`, `GetLocalizable` (`0x2C2D40`) reads the number after it with `atoi` (`0x3E0188`). That's an index into **the current menu level**, `+0xF0 + 4 × (+0x150)`, so a submenu's own items.
- **What it returns.** Below that menu's count, it's that item's label (item `+0x44`). Past the end it's empty.

| Selection | Slot 0 … slot 11 |
|---|---|
| 0 to 6 | `IMU_00` … `IMU_11` |
| 7 | `IMU_01` … `IMU_12` |
| 9 | `IMU_03` … `IMU_14` |
| n ≥ 6 | `IMU_`(n − 6) … `IMU_`(n + 5) |

So with 5 items and item 0 highlighted, slots 0 to 4 show the items and slots 5 to 11 are empty. Slot 6 holds the highlighted item once the selection is 6 or more. Before that, slot *sel* does.

### Variables the movie sets

**Proven, PS2: `ActionMenu::SetVariable`** (`0x2C2B00`). The movie owns the highlight.

- **`IMU_Highlight` = n:** if n is below the count, the selection `+0x8C` becomes n, the window is
  re-bound and the icon updated.
- **`IMU_Choice` = n:**
  - **n < 0:** `BackOutMenu` (`0x2C1FE8`).
  - **Otherwise:** n is kept at `+0x158`, or 0 if it's past the count, and `AcceptMenu`
    (`0x2C2158`) opens the selected item's submenu or runs it.

Both are ignored while `+0x164` is 0, or while a check at `0x2BB290` on `0x514F1C` is true.
`ShowMenu` and `DoRefresh` clear `+0x164`. What sets it again isn't read: likely the movie's
`IMU_RefreshCallback` once it has redrawn, so a port can accept input once a refresh is done.

## How the item list is built and ordered

The steps are **read on Wii** (`FlashPiMenu`, `ObjTestSim`, `ActionMenu::MenuItem`). PS2's builder makes the same calls in the same order (`0x324D78` and `0x3250B0` below), and the draw-one and sort steps are checked on PS2. Likely overall, with the PS2-checked parts marked.

**1. The interactions, in tree table order.** `CollectInteractionsForObject(object, list, max)` (PS2 `0x34B150`) asks `ObjTestSim::AppendInteractionsForMenu` once per tile of a multi-tile object. Each call walks the object's tree table **from entry 0 upward**, runs each entry's check tree (`RunMenuCheckTree`) and **appends** (`push_back`) every interaction that passes and isn't hidden. The interaction's name can be one the check tree made with MakeActionString. One extra goes first: when the target is another Sim and my current action's entry allows joining, an interaction built from that action is tried before entry 0. **So the list's order is the tree table's entry order**, tile by tile.

**2. Draw-one** (`AddObjectInteractionsToMenu`; **proven, PS2** `0x324D78` on).
- **Count:** with more than 2 interactions, it counts the menu's top-level entries, stopping at 3. Each interaction without a `/` counts as one. Each new group (the name before the first `/`, searched from the second character) counts as one, though only the first two groups are remembered.
- **3 or more, with the caller's flag set:** the list is collected again with a **maximum of 1**, and `IMU_draw_one` (Wii `Set2LineMoreEnable`) is set to 1.
- **Otherwise** it's 0.

So an object with 3 or more top-level entries, when the caller asks for it, shows **only its first interaction** plus the movie's "more".

**3. One submenu per object.** Unless the caller says it's the only object, everything goes inside a submenu named after the object (`GetObjectMenuName`, PS2 `0x3495D8`). `AddMenu` reuses an existing child with the same name and object.

**4. Grouping: `CreateInteractionMenu`** (PS2 `0x3250B0`). Repeat until the list is empty:

1. **Take the first remaining interaction.** Its group is the text before its first `/`; with no `/`, it's the whole name.
2. **The group's colour** is the highest-priority text colour among the interactions in that group.
3. **With a `/`,** `AddMenu` opens the group as a submenu titled with that text.
4. **Sweep the list from the start:**
   - **Two slashes** (`Group/Sub/Item`): it opens a nested submenu `Sub`, adds **every** `Group/Sub/…` interaction to it in list order, removes them, closes it, and restarts the sweep.
   - **One slash in this group,** or no slash when the group itself has none: it's added as an item labelled with the text after the `/` (or the whole name) and removed.
5. **Close the group submenu.**

The resulting order:
- **Groups appear in the order of their first member.**
- **Within a group,** items keep tree table order, except that a nested submenu sits where its first member was and gathers all its members.
- **Ungrouped interactions all appear together,** at the place of the first one.

**Adding is appending.** `AddSubItem` walks to the end of the current submenu and inserts there, so item 0 of each menu is the first one added.

**5. The selected Sim last** (`SortSelectedSimToBottom`; called from `ShowMenu` on the root, PS2 `0x2C3120` with the root at `+0x90`).
- **What it does:** it finds the item whose object is the selected Sim and moves it to the **end** of the list.
- **Where it applies:** the root list, and recursively only the first item's submenu.
- **When it matters:** in a menu of several objects, where each object is a submenu, so the selected Sim's own entry ends up last.

**Item text.** Each label is wrapped in a colour tag for the movie, `<COLOR_FFrrggbb>` (format at PS2 `0x4D95F0`). The colour comes from the table at `0x4D9608`: colour 1 `1AAF2B` (green), 2 `F5F500` (yellow), 3 `911A12` (red), 4 `808080` (grey); colour 0 has no tag. On PS2 a coloured label also has its spaces replaced by `_` (`0x3252E8`). Likely the movie turns them back.

## The icon box

**Proven, PS2 (`ActionMenu::UpdateIcon`, `0x2C1D10`), with Wii's names.** `IMU_icon` shows the
selected item's picture through `UIObjectBase::Install2DObject`:

1. **The item has a texture ID** (`+0x4C`): `Install2DObject("IMU_icon", id, 0)` (`0x27A1D0`).
2. **Otherwise, a shader** (`+0x50`): `Install2DObject("IMU_icon", shader, 0)` (`0x27A268`).
3. **Otherwise, if one was shown** (`+0x154`): reset to `0x9F93FF74`, the texture `empty`.

**Where the picture comes from. Proven on PS2 and Wii.** The menu builder fills items `+0x4C`
and `+0x50` from **`GetShaderForObject(interaction->GetIconObject(), &shader)`** (`0x3260E8`;
`GetIconObject` is `Interaction +0x10`). It returns the texture ID and sets the shader:

- **No object:** 0.
- **A definition with GUID `0x7C4`:** `0xFE47C11A`, the texture `go_here`.
- **A Sim:** the selector's thumbnail shader (`ObjSelector::GetThumbnail`, `0x19E6C0`), and its
  resource ID (shader `+0x8`) as the texture ID.
- **A multi-tile object:** the first tile whose definition has a `ResData` row.
- **Anything else:** its definition's `ResData` row (definition `+0xC0`).

The texture ID is **word `+0x1C` of that `ResData` row**, a texture name hash. On the disc, 504
of the 616 rows name a texture there, 501 of them called `…_action_queue`. The other 112 are 0,
so those objects show no icon. For example:

| Object | ID | Texture |
|---|---|---|
| `resource_fruit_coconut` | `0x3747CE02` | `propCoconut_action_queue` |
| `source_tree_coconutpalm` | `0x0292BDC6` | `isCoconutPalmTreeFull_action_queue` |
| `resource_shell_clam` | `0x673C2D8F` | `isShellClam_action_queue` |
| `tool_spear_simple` | `0xB35C5F28` | `isPropSimpleSpear_action_queue` |

They are the same pictures the action queue shows: `ActionQueue::SetIconObject` (`0x1A6238`) and
`ActionQueue::Insert` call the same `GetShaderForObject`.

## The HUD in live mode

What's on screen while the game runs, and the values the game feeds it. **Proven** parts were read in PS2 code or found on the disc; the rest is labelled.

### Where the layouts are

**Proven.** Most HUD pieces are "screens" laid out by a table in the ELF, not by a movie.
- **The table:** arrays of pointers to strings that spell out an XML-like layout, starting at `0x496A60`. For example: `<scr><scid>MOT</scid><x>60</x><y>23</y> … <sw><swid>MOT_bar0</swid><x>20</x><y>-15</y><sf>s2c_comp_motivebar.swf</sf></sw> …</scr>`.
- **Tags:**
  - `scr` / `scid`: a screen and its three-letter ID, which is also its target class (`MOTTarget` and so on).
  - `c` / `cid`: a container.
  - `sw` / `swid` / `sf`: a placed movie and its file.
  - `s` / `sid`: a 2D or 3D picture slot.
  - `t` / `tid`: text, `stv` its source (`getloc:` a localizable name, `qd:` a quickdata string).
  - `gad`: a button.
  - `b`: a controller binding.
  - `x`, `y`, `w`, `h`: in the 640 × 448 stage, relative to the parent. `v` is visible at start.
- **The 19 screens:** AQU, TUH, BBH, CRD, FCM, G2D, H2D, ITB, LSM, M2M, MDI, MOT, RMD, SSH, TRC, WAF, PPC and KNL, plus one with no ID.

The HUD's own movie is **`tsc6_hud`**. It's the only movie on the disc that defines `hudMeter`, `hudTod` and `hudMoon`, the functions `MODTarget::UpdateMood` calls (below). Its other functions are `hudShow`, `hudHide`, `hudShowButtons`, `hudHideButtons`, `hudSetAlpha` and `hudResetWarning`; what calls them isn't read.

| Piece | Screen or movie | Files (for `screens.py`) |
|---|---|---|
| Motives | `MOT` screen, at (60, 23), hidden at start | `tsc5_comp_sidepanel_bkg`, `s2c_comp_motivebar` ×8, one icon movie per motive (table below) |
| Mood, time of day, moon, clouds, warning | `tsc6_hud` | `tsc6_hud` |
| Game speed | `H2D` screen: three movies at (128, 344), all hidden at start | `s2c_comp_hud_pause`, `s2c_comp_hud_ff`, `s2c_comp_hud_sff` |
| Wants and the aspiration meter | `WAF` screen, at (580, 23) | `tsc5_comp_sidepanel_bkg`, `tsc5_aspiration_meter`, `s2c_comp_wants_bkgd`, `s2c_comp_wantsfears_slotmachine`, `s2c_comp_wantsfears_bkgd_gold`. Not read further |
| Relationships | `RSPTarget`, from `H2DTarget::Update` | `tsc5_rsp_relationships_sidebar`. Not read further |
| Modal dialog | `G2D` screen | `tsc5_comp_dialogbox` |
| Modeless message | `MDI` screen, likely | `tsc5_comp_dialogbox` |
| Thought balloon (Dialog type 5) | `ITB` screen, likely | Picture slots only |

### Motives (`MOTTarget`)

**Proven on PS2** (`0x2AB808` to `0x2ABFD0`, helpers `0x2BE7A0` and `0x2BE978`), with Wii for the names.

**Bars and motives.** `MapMotiveIDFromBar` (`0x2BE978`) gives each bar its motive:

| Bar | Motive | Icon movie | Its unlock |
|---|---|---|---|
| 0 | 14 social | `s2c_comp_social` | 14 |
| 1 | 9 bladder | `s2c_comp_bladder` | 11 |
| 2 | 8 hygiene | `s2c_comp_hygene` | 12 |
| 3 | 7 hunger | `s2c_comp_hunger` | 10 |
| 4 | 15 fun | `s2c_comp_fun` | 13 |
| 5 | 5 energy | `s2c_comp_energy` | 8 |
| 6 | 6 comfort | `s2c_comp_comfort` | 9 |
| 7 | 13 room | `s2c_comp_room` | 15 |

In the layout, icon k is at (0, 38k) and bar k at (20, 38k − 15), inside a container at (−26, 5).

**Value to bar** (`ReadMotiveBar`, `0x2BE7A0`). For the selected Sim:
- The **level** is `round((motive + 100) × 0.05)`, rounding .5 down, clamped to 0 to 10. So −100 is 0, 0 is 5 and 100 is 10.
- The **trend** is set only when the motive has moved 4 or more since the value last kept, which is then updated: 1 if it went up, 2 if down, otherwise 0.

**What's drawn** (`MOTTarget::Update`):
- **Pacing:** each bar is redrawn at most every fifth update, unless something forces a redraw.
- **Catching up:** a bar shown at a different level moves one step towards the new level each time it's redrawn. When the gap is 4 or more, or the motives were just shown, it jumps straight there.
- **Frame:** the bar movie goes to the frame label `a` + (group + shown level), with the group:
  - **0** while the trend is up (`a0` to `a10`);
  - **11** while it's down or the bar is catching up (`a11` to `a21`);
  - **22** when steady (`a22` to `a32`).
  - `s2c_comp_motivebar` has exactly these 33 labels. The groups' looks (arrows, colours) are the movie's, so which is which is likely.
- **Icon:** the motive's icon movie goes to `a1` when the shown level is below 2 and `a0` otherwise. Each icon movie has just those two labels, so `a1` is likely the warning look.

**Locked motives aren't drawn** (`ShowMotives`, `0x2AB9F0`):
- **Hidden:** for each bar whose motive `UISimulatorSupport::IsMotiveUnlocked` (`0x2E9248`) says is locked, the icon and bar are made invisible.
- **Packed:** the unlocked ones are packed at the bottom, 38 apart. With n unlocked, the first is at y = 304 − 38n and the last at 266, which is where bar 7's layout puts it.
- **Background:** `MOT_bkg` is resized to fit, getting 114 + 38n and 279 − 38n, likely its height and y.
- **In the opening:** the panel shows only what the tutorial has unlocked. Hunger appears at step 10 (see bhav.md, "The opening on the beach").

A locked motive is held at 0 by `SimMotives`. If it were drawn, it would be a half bar, level 5.

### Mood, time and moon (`MODTarget::UpdateMood`, `0x2F6068`)

**Proven on PS2.** Each value is sent to `tsc6_hud` only when it changes, by calling a function in the movie with the number as a string (`AptViewer::NewCallFunction` on the viewer at `_globals +0x16C`).

| Function | Value |
|---|---|
| `hudTod(n)` | **The time of day in 5-minute steps**, 0 to 287: (hour × 60 + minute) / 5, modulo 288 (`0x2F5CB0`). On a lot the hour and minute are the simulator's globals 0 and 5. Without one they are the weather manager's own clock plus `GameTime`'s epoch (`0x4B672A`, `0x4B672C`), but only while it forces rain and isn't suspended; otherwise 0. Matched |
| `hudMeter(n)` | `MODTarget +0xA8`, which `0x2FB390` sets from (the selected Sim's motive 3 + 100) × 0.5, so the mood as 0 to 100. Also stored as the UIDB int `MoodMeter`. What `0x2FB390` does on the way (rounding, smoothing) isn't read |
| `hudMoon(n)` | The word at `+0x470` of the object at `0x50A6A4`. What it counts isn't read |

The movie reads `HUD_meter`, `HUD_tod`, `HUD_moon`, `HUD_cloudy`, `HUD_warning_icon` and `HUD_warning_text` too. `MODTarget::SetWarning` is called from `MOTTarget::Update`, so the warning is likely a low motive.

### Game speed (`0x2A0408`, called by `H2DTarget::UpdateSpeedControls`, `0x2A0578`)

**Proven on PS2, and matched** (`H2DTarget::ShowSpeedIcon`, our name; Wii has no such function by
name). It hides the previous state's movie and shows the new one. It does nothing while a modal
dialog has been asked for but isn't up yet:
- 1 `H2D_fastforward_swf`;
- 2 `H2D_veryfastforward_swf`;
- 3 `H2D_pause_swf`;
- 0 none.

All three sit at (128, 344).

**Who passes the state. Proven, PS2:** H2DTarget's speed input step (`0x2A0578`). It turns its speed request (HUD `+0x224`) into an icon, and when the request changes, writes it to the simulator's speed `+0x58` (bhav.md, "Game speed"):

| Request | Game speed | Icon state |
|---|---|---|
| −4 (controller command 0x27) | Paused | 3, `H2D_pause_swf` |
| −2 (command 0x28 held, fast-forward allowed) | 5× | 1, `H2D_fastforward_swf` |
| −3 (no family member awake and visible) | 30× | 2, `H2D_veryfastforward_swf` |
| 0 | 1× | None |

- **0.5× (−1)** is never requested here, so it has no icon.
- **Refreshing:** passing the state already shown just restarts a 6-update countdown (`+0x250`). When it runs out, `H2DTarget::Update` passes 0, so the icon goes when the request stops coming.

### Text markup (`AptParagraph::Build`, `0x3045D8`)

**Proven on PS2.** When text is laid out, it's split into word tokens at whitespace (space, 9 to 13), `|`, `<` and `>`. A token that starts with a tag name is a tag. The tags are `<COLOR_`, `<FONT_`, `<BUTTON_`, `<WT>`, `<PULSE_`, `<ROCK_`, `<ROTATE_`, `<BLINK_`, `<PARTICLE_`, `<RUMBLE_`, `<WAVE_`, `<OUTLINE_`, `<SEARCHLIGHT_`, `<BULGE_`, `<TIPSY>` and `<REVEAL_`.

**`<BUTTON_xx>`** must be exactly 11 characters. `xx` is two hex digits, below 0x23. It becomes an inline picture, the shader from a 35-entry table at `+4 × xx` in the UI object at `0x492F38` (filled by `0x278530`), its width from a float table at `+0x118`.

- **The table depends on a controller set** at `+0x1A8`: 3 is the GameCube buttons (`Button_NGC_*`) and 2 Xbox (`Button_XBX_*`).
- **The PS2 uses set 0.** The constructor (`0x27FC58`) sets `+0x1A8` to 0, and nothing else writes it.
- **The pictures:** each name is both a shader in `SHADERS.ARC` and a texture in `TEXTURES.ARC`. Matched by `name_hash`.
- **Widths:** all 28 except 05, 08 and 0D, which are 48.

| `xx` | PS2 picture (shader) | The button |
|---|---|---|
| 00 | `Xs` | Cross |
| 01 | `triangles` | Triangle |
| 02 | `cntr_PS2_Lanl` | Left stick |
| 03 | `cntr_PS2_Dpad` | D-pad |
| 04 | `cntr_PS2_Ranl` | Right stick |
| 05 | `cntr_PS2_strt` | Start |
| 06 | `squares` | Square |
| 07 | `Os` | Circle |
| 08 | `cntr_PS2_slct` | Select |
| 09 | `L2` | L2 |
| 0A | `R2` | R2 |
| 0B | `L1` | L1 |
| 0C | `R1` | R1 |
| 0D | `cntr_PS2_slct` | Select again |
| 0E | `L2` | L2 again |
| 0F to 22 | `empty` | Nothing |

Set 1 is the same with 00 Circle, 01 Cross, 06 Triangle and 07 Square, a swapped layout the PS2 doesn't use. The tutorial's wording fits set 0: "press `<BUTTON_00>`" to act, `<BUTTON_05>` for the menu, `<BUTTON_06>` for the motives, "hold `<BUTTON_0C>`" to fast-forward.

**`<COLOR_AARRGGBB>`** must be exactly 16 characters, four pairs of hex digits each divided by 255.
- **It colours one word:** the tag token is unlinked, and the colour goes to the next token only.
- There's no closing form, and no line or span scope. Each coloured word needs its own tag, as in step 3's "`<COLOR_FF0B0077> Moneywell's\r\n<COLOR_FF0B0077> Big_Book_of_Survival!`".

**Underscores.** Nothing in the game's code swaps `_` for a space.
- **One word:** the splitter doesn't break at `_`, so "Big_Book_of_Survival!" is one token, and one `<COLOR_>` colours all of it.
- **Drawn as a space:** the `frankfur` font has no glyph for `_` (`systemfont` does). A code with no glyph advances the pen by the font's `space` and draws nothing (media.md, Fonts). Likely, since which font a screen's text uses isn't read; `frankfur` is the one with the full character set.

**Text size** (`0x440560`, `FlashBigFile` code; proven, PS2). Setting a text item's size S:
- **The target size** is S × the global at `0x5A82F4`. The aspect is scaled by the ratio of `0x5A82F4` to `0x5A82F0`.
- **Both globals are 1.0.** The engine's static initializer (`0x44F64C`) sets them and nothing else writes them. **So the target pixel size is just S.**
- **The font size:** it then picks the font's nearest size, an exact match if there is one, else preferring a larger size up to twice the target. It records the target (`+0x4C`) and the chosen size (`+0x54`).
- **For `frankfur`:** it has only size 24, so it's always the one chosen, and text at size 12, 13, 15 or 25 is frankfur's 24-pixel glyphs scaled by S / 24. That the draw scales by target over chosen is likely; the draw itself isn't read.

### Dialogs

- **Modal** (Dialog types 0, 3 and 4):
  - `UIDialog::SpawnDialog` (`0x2BB5B8`) calls `G2DTarget::SpawnDialog`. Proven.
  - The `G2D` layout: `tsc5_comp_dialogbox.swf` full screen.
  - Title `G2D_title` at (240, 120), 310 wide, font 14, colour `0x45479E`.
  - Message `G2D_body` at (170, 145), font 12, colour `0x424242`.
  - Up to three buttons `G2D_button0` to `2`, 128 × 36, 36 apart, labelled `G2D_sel0` to `2`.
  - An icon at (144, 160), 48 × 48.
- **Modeless** (types 1 and 2): the **`MDI` screen**. Proven on PS2, with Wii for the names.
  - **The path:** `H2DTarget::SpawnModelessDialog` (`0x2BBBC8`) passes the dialog to the target at HUD `+0xA8`. On Wii that's `MDITarget::SpawnModelessDialog`, and the PS2 function it calls (`0x2AA430`) sits in MDITarget's code.
  - **The record:** it copies the dialog's **message** (`+0x2C`) and **title** (`+0x30`), the two icon shaders (`+0x40`, `+0x48`), and whether it has no timeout (dialog `+0x18` = −1, type 2). It doesn't add one whose title and message are both the same as a queued one's.
  - **Not copied:** the line SetDialog builds from `+3` (`+0x34`) for types 1 and 2. **So `+3`'s line is never shown for a modeless message.**
  - **Art:** `tsc5_comp_dialogbox.swf` (`MDI_swf` at (0, 0) in the screen), in its mode 1. `MDITarget::GetVariable` (`0x2AA078`) answers the movie: `MDI_swf_Type` "1", **`MDI_swf_boxWidth` 468**, `MDI_swf_boxHeight1` the field `+0x90`, `boxHeight2` and `boxHeight3` "0".
  - **The movie** (`initBox` in its ActionScript): for type 1 it draws a `PANE_LARGE` gadget of boxWidth × boxHeight1 at its own origin, and a `PANE_MED_CONTRAST` one 16 smaller each way at (8, 8).
  - **Where and how big** (the show step, `0x2AA5F8`; proven for the stores, the arithmetic partly likely):
    - **Position:** the whole `MDI` screen is moved to **x = 97**. Its y stays the layout's 0, so the box's top-left is (97, 0) and it spans x 97 to 565.
    - **Height:** `+0x90` is recomputed on every show. It's about max(message height + 22 if there's a title, 48) + 42, rounded to an even number. The message is laid out at size 12 in a 412-wide area. The 128 set when the screen loads is only a starting value.
  - **Pieces**, as the show step places them (the layout's own values are overridden):
    - the step starts from x 24 and width 428, then (`0x2AA910` to `0x2AA940`) adds 16 to both x values and takes 16 off both widths before anything is laid out or stored;
    - `MDI_title` and `MDI_body` both get **font size 12**, **412 wide**;
    - the title at **(40, 24)**; the body at **(40, 24)**, or **(40, 46)** under a title;
    - the icon frame and icon (`MDI_icon_bg_shdr` 48 × 48, `MDI_icon_shdr` 32 × 32) are placed from the same numbers. Their exact x and y aren't pinned.
  - **Show and hide:** tweens of 250 (`MDI_show_callback`, `MDI_hide_callback`).
  - **Messages close themselves. Proven, PS2** (`MDITarget::Update`, `0x2AA1E0`):
    - **The timer:** on show, the shown message gets a time in ms: max(a value from its laid-out paragraph × its height, **3,600**) × 0.9. It's × 0.2 instead when the dialog asked to go first (dialog `+0x28`; such messages are also queued at the front). Then × 1 for both modeless types, **capped at 14,400**, or a flat 500 while global `0x5150F0` is set.
    - **Counting down:** each update takes the frame's real time × 1,000 off. The count stops while the UI object at `0x514F1C` has `+0x88` set (likely a full-screen menu up).
    - **At zero:** the message is deleted and the next queued one is shown, or the screen hides.
    - **So every modeless message is gone within 3.2 to 14.4 seconds of showing** unless something keeps adding it. GenericSimCall 0x2C only closes them sooner. Opening the inventory or another screen doesn't close them; it may pause the count.
  - **Not used:** the `HUD_modeless_dialog_title`, `_text` and `_continue_text` names belong to `HUDTarget`. No movie on the disc reads them, so the port shouldn't rely on them.
- **Thought balloon** (type 5): `SpawnIntroThoughtBalloon` (`0x2BBB68`), likely the `ITB` screen.

### The action queue

- **Source:** the Sim's `ActionQueue` sends each visible action to `H2DTarget::AddAction` (`ActionQueue::AddActionToHUD`, Wii names). Each action carries its text and an icon shader, the object's `*_action_queue` texture (see "The icon box" above). Likely.
- **The target:** `H2DTarget::AddAction` (`0x2BBC60`) passes it to the `ACTTarget` at HUD **`+0xA0`** (Wii `+0xBC`). Its `AddAction` is `0x295E50`. Proven.
- **The screen is `AQU`**, from the layout table. Proven:
  - `AQU_queue_container` at **(146, 375)**, 350 × 40, hidden at start;
  - 18 items `AQU_item0` to `17`, each a 38 × 38 frame (`AQU_frameN`) and a 32 × 32 icon (`AQU_shdrN`), **with no positions of their own**;
  - `AQU_SelectorIcon`, the text `<BUTTON_00>`.
- **Slot positions** (`ReOrderActionQueue`, PS2 `0x296530`; proven):
  - each record in the list gets a slot, and the slot's x and y are the floats at **`ACTTarget +0x88 + 8 × slot`** and `+0x8C + 8 × slot`, truncated to whole numbers;
  - slots run 0 to 8, and everything past the ninth shares slot 8;
  - slot 0 gets the frame shader `0x3EF13377`, the others `0xDD35680E`.
- **Cancelling isn't done here.** The player cancels with a button, not by picking an icon. ACTTarget's cancel cursor is never set, so its cancel mode never opens. See bhav.md, "How the player cancels an action".
- **Who fills the table isn't found.** The base constructor (`0x296958`) zeroes `+0x88` to `+0x9C`, and nothing in ACTTarget's code (PS2 `0x294000` to `0x298800`, `0x2B8E38` on; Wii `ACTTarget` methods) stores into it.
- **A RAM read settles it.** With a few actions queued, in live mode:
  1. Read the word at **`0x00514C04`**: the HUD (`H2DTarget`).
  2. Read the word at **HUD + `0xA0`**: the `ACTTarget`.
  3. Read **18 floats from ACTTarget + `0x88`**: (x, y) for slots 0 to 8, in the 640 × 448 stage.
  - Also note ACTTarget + `0xE0`, the list head. Each record's `+0x14` and `+0x18` are the placed x and y, and `+0x48` is the next record. Comparing them with the table checks the reading.

## The crafting screen (`KFTTarget`)

The `KFT` screen (screen ID `0x48`), on PS2. `KFTTarget` is the screen, `KFTInteractorManager` its
placement mode, `UISimulatorSupport::FireMarshall` the limit on building. **Matched** means the
source in this repo compiles to the game's bytes; "read" is the PS2 code, unmatched. Both count as
proven. Field names are in `src/game/ui/targets/tsc6/KFTTarget.h`.

The short version for a port:

1. A tree asks for a station (CustomUI 4). The game lists every **unlocked** plan made there.
2. The screen shows, for each plan, what it needs and how much of it the tribe has.
3. **Accept** does one of two things. Most things are paid for **at once**, and the screen closes.
   An object or a hut is **placed first and paid for a second after it's put down**.
4. The tree gets the plan's number back and does the rest (the animation, the time, the item).

### Opening it

- **From a tree.** Primitive CustomUI 4 (`0x23A168`, read): temp 0 is the station, 1 to 8, which
  the game turns into bench **`0x1A` to `0x21`**, in order.
- **`H2DTarget::AutolaunchCrafting(bench)`** (`0x2A0898`, matched) then looks at every plan for that
  bench, locked or not:

  | The bench's plans | What opens | GameData `+0xBC` |
  |---|---|---|
  | none | nothing: the error sound `0x3804219F`, and the primitive is false | unchanged |
  | all clothing (kinds `0x12` to `0x19`) | flow state `0x2D`, the clothing picker | 2 |
  | one kind, not clothing | this screen, straight away | 3 |
  | two kinds or more | flow state `0x2C`, the plans picker | 1 |

  - That `0x2C` is `PLNTarget` and `0x2D` `CLPTarget` is **likely**.
  - It also pauses the simulator (`IncPause(false)`, so sounds go on). The screen's destructor releases it.
- **From the plans picker.** The picker passes the screen a **mode**. The 15-row table at `0x4D5CC8`
  gives each mode's header, a PDA string:

  | Mode | Header | Mode | Header |
  |---|---|---|---|
  | `0x02` | `header_clothing_plan` | `0x0B` | `header_bed_plan` |
  | `0x03` | `header_tool_plan` | `0x0C` | `header_lighting_plan` |
  | `0x04` | `header_shelter` | `0x0D` | `header_surface_plan` |
  | `0x06` | `header_walls` | `0x0E` | `header_plumbing_plan` |
  | `0x07` | `header_doors` | `0x0F` | `header_leisure` |
  | `0x08` | `header_windows` | `0x10` | `header_other_plan` |
  | `0x09` | `header_roofs` | `0x11` | `header_firepits_stoves` |
  | `0x0A` | `header_seating_plan` | | |

  The title is `header_crafting`, then " - " and the mode's header if it has one
  (`GetLocalizable`, matched). A bench's mode has none.
- **It remembers.** The last mode and highlighted plan are kept in statics. Opening the same mode
  again starts on the same plan. (Read.)

### What it lists

- **Which plans** (`PopulateRecordsForMode`, `0x2F1D90`, matched): every plan
  `PlanManager::GetPlan(mode, after, bench)` returns that `IsPlanUnlocked` accepts. A bench's mode
  asks with mode 0 and the bench. Locked plans aren't shown at all, not even greyed.
- **Each record** (`AddRecord`, `0x2F1EA8`, matched): up to **5 resources**, up to **3
  requirements** (a place, a tool, a skill) and up to **3 motives**, with the name, description and icons.
  - A resource has how many the plan needs, and how many the **tribe's** inventory holds, not the
    Sim's. With the ignore-requirements cheat or author mode on, the held count is set to the needed one.
    A resource that needs 0 is left out.
  - A resource's icon is its small picture, else its large one, else the blank `0xD59C7BB5`.
  - A requirement with a level above 0 has it after the name, as `<name>: <level>`.
  - A motive shows the number the plan's catalog entry gives. Unused motive rows are −1.
- **Can it be made** (`IsCraftingRequirementsMet`, `0x2FA2F8`, matched): every resource has held ≥
  needed, **and** every requirement is met. The cheat skips the resources, not the requirements.

### What the movie reads and sets

Matched (`GetVariable` `0x2F1118`, `SetVariable` `0x2F0C30`, `GetLocalizable` `0x2F15E0`).

| Variable read | Value |
|---|---|
| `KFT_exists` | `loaded` |
| `KFT_TotInv` | how many plans |
| `KFT_SelectedCell` | the highlighted plan's index |
| `KFT_NewInv` | the indices of new plans, each followed by a comma |
| `KFT_UnavInv` | the indices that can't be made, as two digits and a comma each |
| `KFT_EnableBuildCallout` | 1 if the highlighted plan can be made |
| `KFT_ResourceBoxCount`, `KFT_MotiveBoxCount` | how many of the five and three are used |
| `KFT_ResourceColor<n>` | 0 not enough, 1 enough, 2 no resource there |
| `KFT_PTSColor<n>` | 0 not met, 1 met, 2 no requirement there |
| `KFT_Circle` | 1 while command `0xA` is down |
| `KFT_Display3D` | 0 always |
| `KFT_ScreenTitle`, `KFT_PlanName`, `KFT_PlanDescription` | text |
| `KFT_ResourceName<n>`, `KFT_PTSName<n>`, `KFT_MotiveValue<n>` | text |
| `KFT_ResourceValue<n>` | text, held/needed, such as `3/5` |

| Variable set | What happens |
|---|---|
| `KFT_Hi` | highlights that plan, if there is one |
| `KFT_Accept`, `KFT_Cancel` | below; Cancel closes the screen |
| `KFT_ShadToItem` `slot,plan` | puts the plan's small icon in `KFT_item<nn>`, one of **20** slots, or a blank one |
| `KFT_HideCallback` | the movie has finished hiding: placement starts |
| `KFT_Pause`, `KFT_ShowCallback`, `KFT_ScrollCB`, `KFT_ShadMax` | nothing |

### Accepting a plan

Matched (`SetVariable`).

1. **It can't be made:** the error sound `0x3804219F`, and nothing else.
2. **It can:** the plan's number goes into `KFTTarget::m_planCrafted` (`0x499DCC`). Then, by the
   plan's kind (`Plan +0x2`):
   - **Kind 5 (a hut) anywhere, or kind 1 away from a bench:** it's placed (below). It must pass
     the fire code and, for a hut, `EMemoryMeterWin::TestPlacementCostOK`; otherwise it's the error sound.
   - **Anything else:** `Plan::ChargeTheSimForThePlan` at once, the sound `0xD0776A23`, and the
     screen closes.
3. **Closing** (`end_dialog`, matched) sends the opener `KFTNotifyComplete`, **`0` for made and `1`
   for cancelled**.
4. **What the tree gets** (read, `0x23A400`): **temp 0 is the plan's number**, and the primitive is
   **false when that's 0**. Opening the screen clears the number, so cancelling gives 0.

`ChargeTheSimForThePlan` (`0x1B2060`, read) checks the tribe's inventory for every resource, then
removes them. It's free with the ignore-requirements cheat.

### Placing it

Matched (`KFTInteractorManager`).

1. The movie hides (`kftHide`), then sets `KFT_HideCallback`. GameData's build/buy flag goes to 1,
   the build/buy HUD shows and the screen's browse sound is off.
2. A plan in the 39-row hut table at `0x499DD0` uses the hut placer, any other the object placer.
   - **The object placer** (`EnterPlaceMode`, `0x2F2668`) gets the plan's GUID.
   - **The hut placer** (`EnterHutPlacementMode`, `0x2F2848`) gets the table row's blueprint and GUID.
     With no row it gets blueprint `0x57F67D7A` and GUID `0xB54AF253`.
   - The build/buy HUD shows the plan's small icon with a price of 0.
3. The placers' events (`PlaceModeCallback`, `0x2F2AB8`, and `HutPlaceModeCallback`, `0x2FA648`):

   | Event | What happens |
   |---|---|
   | 0, placed | the sound `0x3A8DE294`, the fire code is worked out again, a **1-second** timer starts |
   | 4 or 8, cancelled | back to the screen, nothing charged |
   | 7 | steps the hut's see-through setting 0, 1, 2, 0 |

   The object placer also tells the plan manager the object was placed
   (`PlanManager::ObjectPlanPlaced`). In author mode, a part of a hut (the hut, a door, window,
   structure, roof or gate) runs its own tree `0x1FC` too.

4. When the timer ends, `ExitInteractionMode(true)` (`0x2F2560`, matched) **charges the plan's
   resources**, rebuilds the list, and shows the screen again (`kftShow`, sound `0x76D81C2A`).
   **So placing doesn't close the screen**, and a placement cancelled before then costs nothing.

### The fire code

Matched (`UISimulatorSupport::FireMarshall`), and the buy and build screen (`PCTTarget`) has one too.

- **The value** runs from 0 to 1: the larger of **how full the object memory is** and **the mean of
  the wall meter and the fence meter**. With the `enable_build_past_fire_code` cheat, full object
  memory counts as 0.97.
- **At 1 or more** nothing more can be placed, and the third warning shows.
- **The warnings:** over **0.8** the `firecode_text_2` dialog, once; over **0.95** `firecode_text_3`,
  once. A screen opened with the value already over a line doesn't warn for it.
- **After both**, still over 0.95 when the screen closes: HUD `+0x94` is set to 1. What that does is open.

A PC port has no such memory limit, so it can leave this out.

### Open

- What the tree does with the plan's number: which tree turns it into an item, how long it takes,
  and which skill goes up. `Plan` has functions for each (`GetTimeToMake`, `GetSkillToImprove`,
  `PutItemInHand` and so on).
- What sets a record's "new" flag for `KFT_NewInv`.
- The hut table's last three numbers, beyond being what `TestPlacementCostOK` is asked about.
- What kinds of plan there are besides 1, 5 and the clothing ones.

## The build and buy catalog (`PCTTarget`)

Matched unless a line says otherwise. The catalog movie's functions are `catShow` and `catHide`.

### What's in it

- **Tabs** are 20-byte rows: type, category, subcategory mask (0 takes all) and icon. The types are
  1 objects, 2 fences, 3 wallpapers, 4 floors and 5 huts. The tools tab at `0x4CF078` has 10 rows.
- **The grid** is six cells to a row. A cell holds its type, a GUID or number, its icon, whether
  it's disabled, and what it sells (`cCellInfo`, 24 bytes).
- **Changing tab** (`on_tab_changed`, `0x2BFC08`) empties the grid and fills it for the tab's type.
- **Names** sort without a leading quotation mark (`0x2BF420`). Equal prices sort by name.
- **The preview** turns an object or hut in 3D (`CAT_ObjDisp3D`). The rest show their icon
  (`CAT_ObjDisp2D`).
- **Affording it** (`can_afford_selection`, `0x2B2288`): funds at or above the price, and the cell
  not disabled. The `enable_free_items` cheat affords anything, a disabled cell included.
- **Placing** (`on_PCT_EnterPlaceMode`, `0x2B1C88`) needs the fire code's leave as well as the funds.
- **The last places used** are kept in four statics at `0x499850` (tool, object tab, wallpaper tab,
  floor tab) and cleared by `InitializeStaticData` (`0x2BF940`).

### The tools

`enter_tool_mode` (`0x2B2380`) starts a type's removing tool with nothing in hand. For objects
that's the hand, which can start where the place tool's cursor was.

| Tool | Building, HUD mode | Removing, HUD mode | With nothing chosen |
|---|---|---|---|
| Fence (`0x2B3658`) | 3 | 6 | style 1, the plain wall |
| Wallpaper (`0x2B3FA0`) | 5 | 8 | the first in the set |
| Floor (`0x2B4590`) | 4 | 7 | the first in the set |
| Hut (`0x2B3DB8`) | 1 | 1 | |
| Hand | | 2 | |

Each tool is told how many the family can pay for: funds divided by the price, rounded down. A
price of 0, or the free-items cheat, gives `0x7FFFFFFF` (`0x176768` matched for floors; the other
two read).

**What a tool reports.** Every tool calls back with a state:

| State | Fence, wallpaper, floor | Object, hut |
|---|---|---|
| 0 | built or removed: the funds change | placed: the funds drop by the price |
| 4 | done: back to the catalog | the same |
| 5 | the next removing tool: fence, then wallpaper, then floor, then fence | |
| 6 | the price moved: the HUD is updated | |
| 7 | opens the catalog again, for a fence at its first tab | opens the catalog again |
| 8 | backed out: the catalog when that building mode is on, else the tools tab | the same; always the catalog for a hut |
| 9 | picked a style up from the lot: the HUD changes to building, with its price and icon | |
| 10 | undo | undo |

- **After placing an object or hut** the hand takes over where the cursor was. The code for staying
  in the place tool to place another is there, but its flag is always false.
- **Undo** (`on_undo`, `0x2B5010`) works the fire code and the lot's figures out again and refreshes
  the HUD. The tools undo their own work.
- **Sounds:** object or hut placed `0x80E1A9CD`; fence built `0xADC9A334`, wallpaper `0x37E66560`,
  floor `0xF0FF6936`; anything removed `0x590D3A50`; leaving a tool `0x048AE94F`.

### What it costs

Matched: `calc_wall_value` (`0x2B3C58`), `calc_wallpaper_value` (`0x2B41C0`),
`calc_floor_tile_value` (`0x2B4A30`).

- **Building:** count × the price of one. A fence count can be negative, and its size is used.
- **Removing pays back the whole price** of each piece, by its own style's price. The code multiplies
  by 1.0 there, so a lower rate was possible but isn't used.
- **The plain wall** (style 1) costs 1 a section. A style that isn't in the fence set costs 0.
- **Floors:** taking up the floor whose shader is at `PCTTarget +0x344` pays nothing. Likely the bare
  ground. What sets that field isn't read.

### The price on the HUD (`BBHTarget`)

Matched (`MakeBBHPriceInfoString`, `0x2978E0`), by the HUD's mode:

| Mode | Text |
|---|---|
| 3, 4, 5 | `<each> x <count> = <total>`, the total coloured when the funds don't cover it |
| 6, 7, 8 | the total |
| 0, 1, 2, 9 | the total, and only when the price given says there's a thing to price |

The same modes name the tool (`GetCurrentToolName`, `0x297A18`, matched), from the PDA string table:

| Mode | String | Mode | String |
|---|---|---|---|
| 0 | `cat_mode_place` | 5 | `cat_tool_wallpaper` |
| 1 | `cat_mode_place_hut` | 6 | `cat_tool_wall_remove` |
| 2 | `cat_mode_grab` | 7 | `cat_tool_floor_remove` |
| 3 | `cat_tool_wall` | 8 | `cat_tool_wallpaper_remove` |
| 4 | `cat_tool_floor` | 9 | `cat_tool_object_clone` |

- **The box behind the price** (`ReflowPriceWidgets`, `0x297630`, matched) is stretched to the text,
  measured at size 14. With h half the text's width plus 8, the middle is 2h wide at x = h + 94, and
  the end cap is at 2h + 102.
- **When the HUD changes** between having a price to show and not (`SetCurrentPriceAndShaderID`, `0x2974B8`,
  matched), the icons whose state differs play `close`. Going back to nothing also plays the sound
  `0x80E1A9CD`.

### Selling and deleting

- **What an object sells for** (`GetObjectValue`, `0x2E8C28`): its current value, or **half** for
  something from a plaza shop.
- **Picking one up** (`PickedUpObject`, `0x2C0060`): an object the player didn't place, that isn't
  being sold, shows a value of 0 and no piggy bank.
- **The sell dialog:** button 0 sells. Button 1 stores it in the family's inventory, with the sound
  `0x7CE9A7A3`, or shows `inv_full_dlg_text_shp` when that's full. Anything else does nothing.
- **The delete dialog:** button 0 deletes, with the same sound.

### What the hands are doing

`get_interactor_state` (`0x2B4B90`): 0 no tool, 1 the hand, 2 holding an object, 3 and 4 fence,
5 and 6 floor, 7 and 8 wallpaper. The even ones are halfway through something: an object in hand, a
corner set, or a whole room previewed.

## The inventory screen (`NV5Target`)

Matched, the placing and grabbing part (`NV5InteractorManager`).

- **Placing an item** (`EnterPlaceMode`, `0x2CD2C8`) uses the place tool at a price of 0.
- **Once placed** (`PlaceModeCallback`, `0x2CD4C0`) the object takes the item's saved state and the
  item leaves the inventory. Grabbing then goes on, unless something blocks build and buy mode.
- **Grabbing** (`GrabModeCallback`, `0x2CD778`): an object picked up shows its value and icon.
  Giving it up opens the sell dialog, where button 0 sells and button 2 puts it in the inventory.
- **Eating and taking in hand** both run the Sim's own tree `0x20A0` with the item's ID as the second
  parameter. The first is 1 to eat and 0 to hold.

## The sticks, as a movie sees them (`UIAnalog`)

Matched (`GetVariable`, `0x2783D8`). A movie reads `LeftAnalog_X`, `LeftAnalog_Y`, `RightAnalog_X`
and `RightAnalog_Y`. Each is a float as text (`%f`) through the movie's current button filter.
`UIAnalog_exists` is `loaded`.

## Not read

- **Inside the movie:** row height, which way the list grows, how many of the 12 names show, where
  the title, count and icon sit, and how the movie offsets the box from the point it's given and
  keeps it on screen. These are in `tsc5_interaction_menu`'s ActionScript and timeline. The
  game's code doesn't do any of them.
- **HUD:** the bar groups' looks; `hudMoon`'s value; the action queue's slot table (see its RAM
  read); where `tsc5_comp_dialogbox` puts its box; the `WAF` and `RSP` panels.
