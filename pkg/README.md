# Sims 2: Castaway (PS2) — reverse-engineering starter kit

Target: `SLUS_216.64` (US PS2, build string "PS2 The Sims 2 Console Build B.08.09.0").
The Wii build in ts2c is the **same build number** (B.08.09.0), which is why its symbols carry over so well.

## What's in here

| File | What it is |
|---|---|
| `castaway_ps2_names_ghidra.txt` | 7,737 PS2 function names to import into Ghidra: every CSV row except `review` and `low` |
| `castaway_ps2_names.csv` | 7,763 names, each with its tier (see below). 1,567 are already proven by `config/symbols.txt` |
| `wii_function_reference.csv` | All 27,483 named Wii functions: readable name, mangled name, source file, size, strings used. Your main lookup table — open in a spreadsheet and filter. Local only: `.gitignore` excludes it because it's built from unlicensed ts2c data and contains game strings. |
| `ApplyCastawayNames.java` | Ghidra script that applies the names |
| `ApplySymbols.java` | Headless Ghidra script that applies the decomp's proven names from `config/symbols.txt`; run it through `tools/gsync.py` (see below) |
| `DecompileFunctions.java` | Headless Ghidra script that writes the decompiler's C for a list of addresses, one file per function with its size and callers in the header; run it through `tools/gdec.py` (see below) |
| `cas_layouts.csv` | Recovered struct layouts for `CasSimDescription` and `SimBodyPart`, with the evidence for each field. Apply with `tools/ApplyClassLayouts.java` |
| `tools/` | The scripts that produced all of this (re-run them as matching improves). `tools/rejected_names.csv` lists names read by hand and found wrong, so a rerun doesn't propose them again |

## Confidence tiers

A tier says what the evidence was. Even a good one is a lead until a byte match, a vtable
slot or a caller proves it. `proven` and `header` are the only two that need no more checking.

### From symbols.txt

- **proven** (1,567): already in `config/symbols.txt` under this name. Small shared bodies
  are in that file but not all of them are here.
- **header** (33): a virtual declared in a header under `src/`, at the address
  `tools/verify_vtables.py -v` reads from the game's vtable. All 103 that could be checked
  when the list was made agreed with it.

### From propagate.py

These spread out from the proven names. The test hid a fifth of the proven functions at a
time and counted how many came back with the right name. "Harsher" hid four fifths of the
remaining ones as well, which is closer to naming a part of the game nobody has matched.
"Old list lacked it" counts only the names the previous list didn't already give.

| Tier | Rows | Evidence | Right | Harsher | Harsher, old list lacked it |
|---|---|---|---|---|---|
| **agree** | 1,624 | two or more of the kinds below | 1648/1655 | 4367/4411 | 1757/1799 |
| **slot** | 588 | position in a vtable lined up with a Wii one | 269/271 | 2156/2162 | 335/341 |
| **between** | 222 | as many unnamed functions between two named neighbours on both sides | 57/57 | 282/282 | 198/198 |
| **alike** | 701 | struct offsets, constants, strings and calls look most like one Wii function | 134/136 | 885/903 | 663/681 |
| **calls** | 356 | called in the same position by named functions | 155/159 | 709/741 | 430/460 |
| **local** | 473 | best line-up of unequal stretches between two named neighbours | 44/51 | 407/433 | 306/327 |
| all | 3,964 | | 2307/2329 (99.1%) | 8806/8932 (98.6%) | 3689/3806 (96.9%) |

Expect less than these figures say. The rules were tuned on the same test, and functions
somebody already matched are the easier ones. Reading 40 random unmatched names of 32 to 400
bytes against both builds found 38 right; both wrong ones were graphics code, where the two
consoles differ most. Names for graphics, audio and other console-specific code deserve a
second look, and the `ENgcRC` slots (around `0x3F70C0` to `0x436050`) have the right method
but the Wii's class name.

### From the first matching

The counts are what's left after checking the list against `config/symbols.txt`.

- **high** (216) — shares a string that appears in exactly one function on each platform, wins by a wide margin, similar size. Agreed with `config/symbols.txt` at all 133 addresses it names, though two others turned out wrong by hand and are gone.
- **medium** (70) — mutual best match on shared strings, but the evidence is weaker (common strings like `loaded`, `%d,%d`). Usually right.
- **vtable** (493) — named by slot position after aligning a PS2 vtable with the Wii one. Hold-out test: 38/38 correct, on a small sample.
- **vtorder** (936) — named by slot position in a table paired by table order and slot counts, with no named slot needed. Hold-out test: 45/45; sizes and call counts match the vtable tier and clearly beat a shuffled baseline. Same-length sibling classes could still be swapped, and those checks can't see that.
- **vtctor** (31) — named by slot position in a vtable that a named constructor or destructor points to, so the table's class is known exactly. Used as a cross-check on the other vtable tiers: of 1,500 slots both name, 1,477 agree. Of the 23 that differ, 4 were corrected here (the function is in exactly one vtable); in the rest the function is shared by several tables, which supports the base-class name already in the list.
- **matched** (2) — set by hand after the function was decompiled and its callers read.
- **propagated** (241) — no strings; inferred because a matched function calls it in the same position on both platforms. Checked against `config/symbols.txt`, 220 agreed and 13 didn't; those 13 are fixed, so expect about 1 in 18 of the rest to be wrong. Bookmarked so you can verify.
- **order** (184) — inferred from position between two named neighbours in the same source file. Hold-out test: 210/211; misses were close neighbours in the same class, so check these first if something looks off.
- **review** (16, CSV only) — good string match but very different size, nearly always a much larger PS2 function. Ghidra's boundaries didn't resolve these, so the cause is still open (inlining or merged functions).
- **low** (10, CSV only) — ambiguous. Of the old `low` names that could be checked, 118 of 208 were wrong. Leads, not answers.

## Refreshing the names

After a round of matching, `tools/propagate.py` turns the new proven names into new anchors.
It needs the game, the ts2c checkout and the Wii function list, and everything it writes
except the final pair stays outside the repo: `features.json` holds game strings.

```bash
W=<a folder outside the repo>
python tools/verify_vtables.py -v > $W/vtcheck.txt        # wherever the compilers run
python -I pkg/tools/code_features.py <SLUS_216.64> <ts2c folder> <function list> config/symbols.txt $W/features.json
python pkg/tools/propagate.py $W/features.json <wii_funcs.json> config/symbols.txt pkg/castaway_ps2_names.csv --holdout 5
python pkg/tools/propagate.py $W/features.json <wii_funcs.json> config/symbols.txt pkg/castaway_ps2_names.csv \
    --vtcheck $W/vtcheck.txt --rejected pkg/tools/rejected_names.csv --publish pkg/castaway_ps2_names
```

Run the hold-out first and publish only if the tiers still hold up; `--holdout -5` is the
harsher version and `--misses` prints what went wrong. The function list is Ghidra's, as CSV
or JSON. Some of its entries are linker scraps, a lone stack adjustment in front of the
real function, and `code_features.py` moves those to the real start.

## Setup (about 20 minutes)

1. Install **Ghidra** (NationalSecurityAgency GitHub releases) and the 64-bit JDK it requires: `application.java.min` in `Ghidra/application.properties` says which (**JDK 25** for Ghidra 12.2).
2. Download **ghidra-emotionengine-reloaded** (github.com/chaoticgd/ghidra-emotionengine-reloaded/releases). Pick the zip built for *your exact Ghidra version* — the filename says which.
3. In Ghidra: **File → Install Extensions → +**, choose that zip, restart Ghidra.
4. New project → **File → Import File** → `SLUS_216.64`. It should be detected as MIPS-R5900 / Emotion Engine. Accept the defaults.
5. Open it, say **Yes** to auto-analysis (defaults are fine). Takes a few minutes.
6. **Window → Script Manager → Manage Script Directories** (bundle icon) → add this folder. Find `ApplyCastawayNames` under category *Castaway*, run it, pick `castaway_ps2_names_ghidra.txt`.
7. **Window → Bookmarks**, filter by category "Castaway names" to walk through what was applied.

## Headless: decompiler drafts and name sync

Once the project exists, two wrappers run Ghidra without the GUI. Both read these
environment variables; the first two have no default because they are machine paths.

| Variable | Meaning | Default |
|---|---|---|
| `CASTAWAY_GHIDRA` | Ghidra install folder, the one with `support/analyzeHeadless` | `GHIDRA_INSTALL_DIR` if set, else required |
| `CASTAWAY_GHIDRA_PROJECTS` | Folder holding the project | required |
| `CASTAWAY_GHIDRA_PROJECT` | Project name | `Castaway` |
| `CASTAWAY_GHIDRA_PROGRAM` | Program name inside the project | `SLUS_216.64` |
| `CASTAWAY_GHIDRA_OUT` | Where drafts, lists and logs go | `<projects>/castaway_drafts` |

```bash
python pkg/tools/gdec.py 0x20F258 GetTileWidth__8cXObject   # decompiled C per function; names resolve via symbols.txt and the names CSV
python pkg/tools/gsync.py --dry-run                         # push config/symbols.txt names into the project; drop --dry-run to apply
```

`gdec.py` opens the project read-only with analysis off and reuses a draft already in the
output folder (`--force` redoes it, `--quiet` prints only paths); a run with new addresses
takes ten to twenty seconds however many you pass, so batch them. `gsync.py` demangles the
GCC 2.95 names to `Class::Name`, prefers `symbols.txt` over the CSV's propagated names and
never overwrites a name set by hand in Ghidra; rerun it after each round of matching and
then refresh your own backup of the project. Both refuse to run while the project is open
in the GUI. Drafts recover the logic, not the register ranks that decide a match, and they
are derived from the executable: `tools/check_repo.py` rejects them by their header line, so
keep the output folder outside the repo.

## Suggested first area: Create-a-Sim

CAS has the most string evidence, so the most anchors: `SimBodyPart::*`, `CasSimDescription::*`, `CasUtils::*`, `CharacterImageMaker::*` all matched. Open one of the `SimBodyPart::IsValid*` functions next to the same function in ts2c's `asm/code/game/cas/unity.cpp.s` and compare. Name the unnamed functions they call, then re-export and iterate.

The core simulator (`game/simulator/*`) has almost no strings, so it'll be named mostly by working outward from matched callers — expect that to come later.
