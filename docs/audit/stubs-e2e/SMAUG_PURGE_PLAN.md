# SWRIPMUD Swarm Implementation Plan: Zero-Regression Purge of Legacy SMAUG / Merc / Diku Fantasy Leftovers

## Goal Description

Safely remove **48** legacy SMAUG / Merc / Diku fantasy conversion leftovers identified in [STUB_FINDINGS.jsonl](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/STUB_FINDINGS.jsonl) so the codebase is cleanly Star Wars–focused and subsequent remediation waves (`S1`–`S4`) concentrate strictly on Star Wars / SWRIP gameplay, OLC2, space, and E2E improvements—while guaranteeing **zero upstream or downstream regressions** across compilation, serialized world/player files, live Force power dispatch, active areas, and the 200-case ASan/UBSan E2E gate.

Pre-flight cross-referencing across all `54` files in `src/`, all `40` active `area/` files, [skills.dat](file:///d:/SWRIPMUD/system/skills.dat), [commands.dat](file:///d:/SWRIPMUD/system/commands.dat), [herbs.dat](file:///d:/SWRIPMUD/system/herbs.dat), and `tests/e2e/` established the exact split of the `59` legacy-bucket items:
- **48 findings** are safe for clean removal/retirement across **Waves R1–R4** (with strict enum/BitSet ABI pins and tolerant legacy loaders).
- **11 findings** have verified live Star Wars, active-area, or E2E test dependencies and are **explicitly excluded from removal** (reclassified to Star Wars feature/fix tracks).

---

## Locked Best-Judgement Decisions

| Decision Area | Locked Choice | Technical Rationale |
|---|---|---|
| **`do_grub` / `do_ogrub` (`STUB-078`, `STUB-079`)** | **KEEP** out of fantasy purge | Active staff search utility AND actively asserted by E2E cases `T1-F14-05` ([tier1_f10_18.py:1263](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f10_18.py#L1263)) and `T3-14` ([tier3_pairwise.py:1977](file:///d:/SWRIPMUD/tests/e2e/tiers/tier3_pairwise.py#L1977)). Removing it would break the E2E gate. |
| **15 dormant Force-compatible spells (`STUB-098`)** | **REMOVE** all 15 alongside the 28 D&D spells (`STUB-081`) = clean **43-spell purge** | `0` callers in `src/*.c` and `0` entries in [skills.dat](file:///d:/SWRIPMUD/system/skills.dat). Drives `static_scanners.py`'s `cpp_spell_missing_from_dat_count` from `51` down to **`0`**. Any new Force power added later can use `spell_smaug` declaratively in `skills.dat` without carrying 43 dead C handlers. |
| **5 Star Wars-named zero-usage `ITEM_*` types (`STUB-135`)** | **KEEP** `ITEM_LOCKPICK (49)`, `ITEM_FUEL (53)`, `ITEM_MAGNET (76)`, `ITEM_STUNGRENADE (95)`, `ITEM_TRACKINGDEVICE (97)`; **RETIRE ONLY the 18 pure fantasy** zero-usage `ITEM_*` types | Preserves future Star Wars item mechanics (`stungrenade`, `trackingdevice`, `lockpick`, `fuel`, `magnet`) while cleanly removing fantasy relics (`6, 7, 14, 16, 30, 31, 32, 33, 40, 41, 42, 43, 50, 51, 54, 55, 56, 58`). |

---

## Explicit Preservation List (Do NOT Remove)

1. **11 Reclassified Findings (Live Dependencies Verified on Disk):**
   - **Live Force engine & Guild 7 spells (`5`):** `STUB-086` (`spell_create_mob`), `STUB-087` (`spell_blindness`/`spell_sleep`), `STUB-096` (5 Tongues `spell_smaug`), `STUB-099` (`spell_dispel_magic` -> `dispel force`), `STUB-106` (`spell_obj_inv`). Also preserve `spell_smaug` (51 active Force powers), `spell_cause_critical_no_fighting` (`choke`), `spell_attack`, `spell_affect`, `spell_affectchar`, `spell_area_attack`, `spell_create_obj`.
   - **Active Star Wars / gameplay commands & items (`4`):** `STUB-080` (`do_steal`), `STUB-090` (`do_recall`), `STUB-100` (`do_study` + 4 active `ITEM_BOOK (35)` Star Wars lore/Sith objects: `area/darkhand #613` and `area/kuatcity.are #23035–#23037`), `STUB-123` (`wear_obj` `ITEM_LIGHT`).
   - **Active E2E-tested staff tool (`2`):** `STUB-078`, `STUB-079` (`src/grub.c`).
2. **Active World Objects & Exits Verified Across All 40 Active Areas:**
   - `ITEM_PEN (21)` (`1` active obj), `ITEM_BLOOD (27)` (`1` active obj + `makeobjs.c` combat splatter), `ITEM_BLOODSTAIN (28)` (`1` active obj + `makeobjs.c`), `ITEM_BOOK (35)` (`4` active objs), `ITEM_MAP (45)` (`1` active obj), `ITEM_PAPER (47)` (`4` active objs), `ITEM_GOVERNMENT (84)` (`8` active objs), `ITEM_SCOPE (87)` (`1` active obj), and **`EX_SWIM (BV04)`** (`6` active exits).

---

## Five Zero-Regression ABI & Safety Invariants

Every worker and verifier MUST enforce these invariants across every wave:

1. **Never shift persisted enum ordinals:** `area/*.are`, `player/*`, corpses, vendors, and `system/craft_recipes.dat` store `item_types`, `apply_types`, `wear_locations`, and `condition[]` indices as raw integers. Every retired constant uses explicit `= N` numeric pinning on the next surviving enum member (e.g., `/* 6-7: retired */ ITEM_TREASURE = 8,`), verified automatically via `abi_enum_diff.py` comparing pre-purge vs post-purge integer ordinals (`0` mismatches allowed).
2. **Never shift BitSet / bitmask indices:** `AFF_ICESHIELD (28)`, `APPLY_PALM (38)`, `EX_RES1..4`, `RANDIW_PROG`, `SPEECHIW_PROG`, and retired `ATCK_*`/`DFND_*` bits keep explicit bit positions (`BVxx` or `= N`) on all surviving constants; retired entries are hidden from builder/OLC UI and stripped of dead runtime handlers.
3. **Tolerant legacy `db.c`/`save.c` readers:** Never hard-abort if an archived pfile, area, or skill file contains a retired keyword (`Mobthac0`, `Rent`, `Components`, or an affect `sn >= TYPE_HERB`); parse-and-ignore cleanly (or log once) without crashing or shifting fields.
4. **Atomic 4-way symbol removal:** Any retired `do_*` or `spell_*` must be removed atomically within the same wave across `src/*.c`, `src/mud.h`, `src/tables.c`, `system/commands.dat` or `system/skills.dat`, and stale [help.are](file:///d:/SWRIPMUD/area/help.are) topics so `static_scanners.py` never observes dangling pointers or `reserved` commands.
5. **Sequential `Hub -> Parallel Disjoint Shards -> Verifier Gate` per wave:** Because `src/mud.h`, `src/tables.c`, `system/*.dat`, and `area/help.are` are shared across modules, each wave runs a single **`Hub`** owner first, then **disjoint `.c` shards in parallel** (`0` file collisions), then a **`Verifier`** running the out-of-tree WSL ASan/UBSan build + ABI diff + targeted E2E before committing that wave atomically.

---

## Swarm Topology & Wave Pipeline

```mermaid
flowchart TD
    R0["Wave R0: baseline-verifier\nCapture abi_enum_baseline.json + baseline scanners\n+ 200-case E2E gate + runtime_stub_probe"]

    subgraph R1["Wave R1 (22 Findings): Dead Code, #if 0 & 90s Relics"]
        R1H["r1-hub\nmud.h, tables.c, commands.dat, help.are"] --> R1A["r1-core\ndb.c, save.c, const.c"] & R1B["r1-comms\ncomm.c, act_comm.c, act_info.c, comments.c, id.c"] & R1C["r1-world\nact_wiz.c, update.c, mud_prog.c, handler.c, special.c, act_move.c"]
        R1A & R1B & R1C --> V1["verify-r1\nWSL Build + ABI Diff + Static Scanners + E2E F01..F05,F13..F16"]
    end

    subgraph R2["Wave R2 (12 Findings): 43 Dormant Spells, 6 Inert Skills, Reagents & Mob Flags"]
        R2H["r2-hub\nmud.h, tables.c, skills.dat, help.are"] --> R2A["r2-magic-combat\nmagic.c, fight.c, skills.c, swskills.c, mud_prog.c"] & R2B["r2-db-builder\ndb.c, handler.c, build.c, olc2.c"]
        R2A & R2B --> V2["verify-r2\nWSL Build + ABI Diff + cpp_spell_missing_from_dat==0 + E2E F09,F10,F11"]
    end

    subgraph R3["Wave R3 (10 Findings): Herbs, Hunger/Thirst, Vampire Blood & 18 Fantasy ITEM_*"]
        R3H["r3-hub\nmud.h, tables.c, commands.dat, herbs.dat [DEL], help.are"] --> R3A["r3-misc-update\nmisc.c, update.c, save.c, db.c, skills.c, magic.c"] & R3B["r3-builders\nbuild.c, olc2.c, const.c, handler.c"] & R3C["r3-mprog\nmud_prog.c, mud_comm.c"]
        R3A & R3B & R3C --> V3["verify-r3\nWSL Build + ABI Diff + Scanners + E2E F02,F07,F08,F11,F14,F15"]
    end

    subgraph R4["Wave R4 (4 Findings): Docs, Stale System Files, Scanner Guards & Ledger Sync"]
        R4A["r4-docs-sys\ndoc/*, system/{log.txt,usage.txt,sysdata.dat}"]
        R4B["r4-scanners-ledger\ntests/e2e/static_scanners.py, docs/audit/stubs-e2e/*"]
    end

    R5["Wave R5: cert-verifier (Full Zero-Regression Gate)\nASan/UBSan Full Build + ABI Diff + All 5 Scanners\n+ 200/200 E2E Gate + 4 Persistence Suites + 40-Area Cold Boot"]

    R0 --> R1
    V1 --> R2
    V2 --> R3
    V3 --> R4A & R4B
    R4A & R4B --> R5
```

---

## Wave-by-Wave Execution Plan

### Wave R0 — Pre-Flight Baseline (`baseline-verifier`)
- Generate `docs/audit/stubs-e2e/scanners/abi_enum_diff.py` and capture `/var/tmp/swrip-smaug-purge-abi-baseline.json` (recording exact numeric values of every `item_types`, `apply_types`, `wear_locations`, `affected_by_types`, `exit_flags`, `attack_types`, `defense_types`, `condition_types`, `connection_types`, and `npc_race` index from `src/mud.h` and `src/const.c`).
- Run baseline checks in WSL (`static_scanners.py`, `run_e2e.py --tier all --mode gate`, `runtime_stub_probe.py`) to establish a clean pre-purge baseline (`200/200` PASS, `0` sanitizer errors).

---

### Wave R1 — Dead Code, `#if 0` Blocks, Orphan Helpers & 90s Relics (`22` Findings)
Zero enum-ordinal or active world-data risk.
1. **`r1-hub`** owns [mud.h](file:///d:/SWRIPMUD/src/mud.h), [tables.c](file:///d:/SWRIPMUD/src/tables.c), [commands.dat](file:///d:/SWRIPMUD/system/commands.dat), [help.are](file:///d:/SWRIPMUD/area/help.are):
   - Remove dead entity fields (`pc_data::special_skills[5]`, `pc_data::openedtourney`, `mob_index_data::mobthac0`, `char_data::mobthac0`, `obj_index_data::rent`) and undefined/stale prototypes (`attack_table[13]`, `requip_char`, `#if 0 reboot_check`, duplicate decls, phantom header comments) (`STUB-010`, `STUB-011`).
   - Remove `do_rip`/`send_rip_*` declarations, `tables.c` hooks, `commands.dat` `rip` entry, and stale `help.are` `RIP` topic (`STUB-033`).
   - Remove bypassed `CON_GET_MSP` and 9 unused `CON_*` states from `connection_types` (`mud.h`), keeping active `CON_*` login states unchanged (`STUB-031`).
2. **Parallel disjoint `.c` shards:**
   - **`r1-core`** ([db.c](file:///d:/SWRIPMUD/src/db.c), [save.c](file:///d:/SWRIPMUD/src/save.c), [const.c](file:///d:/SWRIPMUD/src/const.c)): Delete `tail_chain()` + 7 call sites, fake `"Initializing request pipe"` boot log, duplicate `"RANGES"` branch (`STUB-012`), dead `mobthac0`/`rent` copies (preserving tolerant read-skip in `db.c`/`save.c`), uncalled `write_char_mobile`/`read_char_mobile` (`STUB-014`), commented `attack_table[13]`, dead `AM..AA`/`SLOT(n)`/`#undef LI` macros, and duplicate `"stab"` (`STUB-015`).
   - **`r1-comms`** ([comm.c](file:///d:/SWRIPMUD/src/comm.c), [act_comm.c](file:///d:/SWRIPMUD/src/act_comm.c), [act_info.c](file:///d:/SWRIPMUD/src/act_info.c), [comments.c](file:///d:/SWRIPMUD/src/comments.c), [id.c](file:///d:/SWRIPMUD/src/id.c)): Remove dead `whocount.pl`/`daily.sh` `fork()`/`execl()` hooks (`STUB-030`), `nanny_get_msp()` while keeping `nanny_get_want_ripansi()` routing cleanly to `show_title()` (`STUB-031`), `do_rip`/`send_rip_*` (`STUB-033`), retired `pray`/`council`/`guild`/`order` from `channel_names[]` & `do_channels` (`STUB-028`, `STUB-127` fantasy half), stale `"cast identify"` in `do_ide` & dead commented blocks (`STUB-034`), `#ifdef NOTDEFD` in `comments.c` (`STUB-035` dead-block half), and unused IDENT buffer / commented `workaround()` in `id.c` (`STUB-036`).
   - **`r1-world`** ([act_wiz.c](file:///d:/SWRIPMUD/src/act_wiz.c), [update.c](file:///d:/SWRIPMUD/src/update.c), [mud_prog.c](file:///d:/SWRIPMUD/src/mud_prog.c), [handler.c](file:///d:/SWRIPMUD/src/handler.c), [special.c](file:///d:/SWRIPMUD/src/special.c), [act_move.c](file:///d:/SWRIPMUD/src/act_move.c)): Remove `#if 0 do_owhere` (`STUB-066`), `#if 0 reboot_check` & disabled tick comments (`STUB-067`), `#ifdef UNDEFD mob_act` (`STUB-068`), dead `#ifdef` MUDProg blocks (`STUB-069`), empty `name_stamp_stats()` (`STUB-070`), `affect_bit_name_obs()` (`STUB-071`), unfinished `xxxobxxx`/`mm` branches in `do_diagnose` (`STUB-072`), commented `spec_random_pop` (`STUB-094`), and dead `brief` / exit-trap comment in `move_char()` (`STUB-124`).
3. **`verify-r1`:** Run WSL ASan/UBSan build + `abi_enum_diff.py` + `static_scanners.py` + E2E Tiers for `F01..F05, F13..F16`. Commit Wave R1 atomically on pass.

---

### Wave R2 — 43 Dormant Spells, 6 Inert Skills, Spell Reagents & Dead Mob Flags (`12` Findings)
1. **`r2-hub`** owns [mud.h](file:///d:/SWRIPMUD/src/mud.h), [tables.c](file:///d:/SWRIPMUD/src/tables.c), [skills.dat](file:///d:/SWRIPMUD/system/skills.dat), [help.are](file:///d:/SWRIPMUD/area/help.are):
   - Remove all **43 dormant `spell_*` declarations** (`28` from `STUB-081` + `15` from `STUB-098`) and `spell_cause_critical` (`STUB-083`) from `mud.h` and `tables.c` (`skill_function`/`spell_function`/`spell_name`), plus orphaned `help.are` topics (`create water`, `curse`, `pass door`, `recharge`, `revive`). Keep all `34` active Force/engine `spell_*` bindings intact.
   - Remove `say_spell` / `personal_lookup` (`STUB-084`, `STUB-085`) and `learn_from_failure` (`STUB-089`) declarations.
   - Remove the `6` inert skill stanzas (`gemcutting`, `bite`, `claw`, `sting`, `tail`, `brew`) and their `gsn_*` externs (`STUB-095`), strip `Components V@43~` from `force blast wrath` & `restoration` (`STUB-110`), and pin `APPLY_BREW` numeric slot in `apply_types`!
   - Pin `AFF_ICESHIELD` bit `28` as reserved (`_AFF_RESERVED_28 = 28`), and pin surviving `ATCK_*` (`PUNCH`, `KICK`, `TRIP`, `BACKSTAB`) and `DFND_*` (`PARRY`, `DODGE`, `DISARM`, `GRIP`) bit indices explicitly in `mud.h` (`STUB-103`, `STUB-108`).
2. **Parallel disjoint `.c` shards:**
   - **`r2-magic-combat`** ([magic.c](file:///d:/SWRIPMUD/src/magic.c), [fight.c](file:///d:/SWRIPMUD/src/fight.c), [skills.c](file:///d:/SWRIPMUD/src/skills.c), [swskills.c](file:///d:/SWRIPMUD/src/swskills.c), [mud_prog.c](file:///d:/SWRIPMUD/src/mud_prog.c)):
     - Delete the 43 dormant `spell_*` definitions + `make_poly_mob()` from `magic.c`, make `spell_cause_critical` `static` (preserving `choke` caller `spell_cause_critical_no_fighting`), remove `process_spell_components()` (~150 dead lines), delete `say_spell()`/`personal_lookup()`/`do_sset`'s `"adept"` branch (`STUB-088`), delete `learn_from_failure()` + 35+ dead call sites, delete `death_cry()` + `mud_prog.c` call site (`STUB-091`), and clean unreachable `raw_kill()` legacy blocks (`STUB-093`).
   - **`r2-db-builder`** ([db.c](file:///d:/SWRIPMUD/src/db.c), [handler.c](file:///d:/SWRIPMUD/src/handler.c), [build.c](file:///d:/SWRIPMUD/src/build.c), [olc2.c](file:///d:/SWRIPMUD/src/olc2.c)):
     - Remove `ASSIGN_GSN` lookups for the `6` removed skills (`STUB-095`) while keeping `fread_skill()` tolerant of legacy `Components` lines; make `handler.c:affect_modify()` handle `APPLY_BREW` as a safe no-op; remove `AFF_ICESHIELD` runtime branch (`handler.c:320`) and builder flag exposure (`build.c:186`); hide the 28 dead `ATCK_*` and 18 dead `DFND_*` flags from builder/OLC UI (`build.c`/`olc2.c`) while preserving `db.c` load tolerance.
3. **`verify-r2`:** Run WSL ASan/UBSan build + `abi_enum_diff.py` + `static_scanners.py` (confirming `cpp_spell_missing_from_dat_count == 0`!) + E2E Tiers for `F09`, `F10`, `F11`. Commit Wave R2 atomically on pass.

---

### Wave R3 — Pipeweed/Herbs, Hunger/Thirst, Vampire Blood & 18 Fantasy `ITEM_*` (`10` Findings)
1. **`r3-hub`** owns [mud.h](file:///d:/SWRIPMUD/src/mud.h), [tables.c](file:///d:/SWRIPMUD/src/tables.c), [commands.dat](file:///d:/SWRIPMUD/system/commands.dat), [herbs.dat](file:///d:/SWRIPMUD/system/herbs.dat) (`DELETE`), [help.are](file:///d:/SWRIPMUD/area/help.are):
   - Delete `system/herbs.dat`, remove `herb_table`/`load_herbs`/`save_herb_table`/`do_smoke`/`do_tamp` declarations & bindings (`tables.c`, `commands.dat`, `help.are`) (`STUB-113`, `STUB-132`).
   - Retire **only the 18 verified zero-usage fantasy `ITEM_*` types** (`6, 7, 14, 16, 30, 31, 32, 33, 40, 41, 42, 43, 50, 51, 54, 55, 56, 58`) by pinning explicit `= N` values on the next live constant in `item_types` (`STUB-135`). Preserve `ITEM_PEN=21`, `ITEM_BLOOD=27`, `ITEM_BLOODSTAIN=28`, `ITEM_BOOK=35`, `ITEM_MAP=45`, `ITEM_PAPER=47`, `ITEM_LOCKPICK=49`, `ITEM_FUEL=53`, `ITEM_MAGNET=76`, `ITEM_GOVERNMENT=84`, `ITEM_SCOPE=87`, `ITEM_STUNGRENADE=95`, `ITEM_TRACKINGDEVICE=97`.
   - Remove `EX_RES1..EX_RES4` (`STUB-019` — **preserve `EX_SWIM`!**), `RANDIW_PROG`/`SPEECHIW_PROG` (`STUB-076`), `norecall` `help.are` entry (`STUB-075`), and pin `APPLY_PALM` ordinal `38` (`STUB-077`).
2. **Parallel disjoint `.c` shards:**
   - **`r3-misc-update`** ([misc.c](file:///d:/SWRIPMUD/src/misc.c), [update.c](file:///d:/SWRIPMUD/src/update.c), [save.c](file:///d:/SWRIPMUD/src/save.c), [db.c](file:///d:/SWRIPMUD/src/db.c), [skills.c](file:///d:/SWRIPMUD/src/skills.c), [magic.c](file:///d:/SWRIPMUD/src/magic.c)):
     - Delete `do_smoke`, `do_tamp`, `ITEM_PIPE` `actiondesc()`, `herb_lookup()`, `load_herbs()`, and `save_herb_table()`; add tolerant `fread_char()` ignore guard for any legacy affect `sn >= TYPE_HERB`.
     - Remove half-disabled `COND_FULL`/`COND_THIRST` branches in `update.c:gain_condition()` and `misc.c:do_eat`/`do_drink` while keeping `COND_DRUNK`, `COND_BLEEDING`, and `condition[MAX_CONDS]` pfile layout intact (`STUB-074`, `STUB-131`).
     - Remove vampire `ITEM_BLOOD` search in `misc.c:do_drink` (keeping `limbo.are #17/#18` objects!), fix copy-paste `ITEM_DROID_CORPSE` duplicate in `do_fill` (`STUB-116`), and replace `do_fill` `ITEM_MONEY` `"You can't do that... yet."` with `"You can't fill that."` (`STUB-132`).
   - **`r3-builders`** ([build.c](file:///d:/SWRIPMUD/src/build.c), [olc2.c](file:///d:/SWRIPMUD/src/olc2.c), [const.c](file:///d:/SWRIPMUD/src/const.c), [handler.c](file:///d:/SWRIPMUD/src/handler.c)):
     - Replace the 18 retired `o_types[]` strings with `"_reserved_N"` (rejected on OLC/builder set, bounds-safe on read), remove `g_olc_item_value_info` entries for retired types, remove `EX_RES1..4` & `APPLY_PALM` from builder tables (`handler.c` keeps `APPLY_PALM` as safe no-op on load), and prune the `31` dummy `r60..r90` tail slots in `const.c:npc_race[]` while keeping `0..59` pinned (`STUB-009`).
   - **`r3-mprog`** ([mud_prog.c](file:///d:/SWRIPMUD/src/mud_prog.c), [mud_comm.c](file:///d:/SWRIPMUD/src/mud_comm.c)):
     - Remove dead `norecall($n)` `ifcheck` stub (`STUB-075`) and `RANDIW_PROG`/`SPEECHIW_PROG` switch/name remnants (`STUB-076`).
3. **`verify-r3`:** Run WSL ASan/UBSan build + `abi_enum_diff.py` + `static_scanners.py` + E2E Tiers for `F02, F07, F08, F11, F14, F15`. Commit Wave R3 atomically on pass.

---

### Wave R4 — Merc/SMAUG Docs, Legacy System Files, Scanner Guards & Audit Ledger Sync (`4` Findings)
- **`r4-docs-sys`** (`doc/*`, `system/log.txt`, `system/usage.txt`, `system/sysdata.dat`): Archive/remove obsolete 1993–1997 Merc 2.1 / SMAUG 1.0 docs (`STUB-197`) while keeping `doc/license.*`, `doc/swripwin.txt`, and `doc/mudprogs/*`; clean year-2000 `system/log.txt`, `system/usage.txt`, and retired `Muse`/`Think` lines in `sysdata.dat` (`STUB-198`, keeping `fread_sysdata()` tolerant).
- **`r4-scanners-ledger`** ([static_scanners.py](file:///d:/SWRIPMUD/tests/e2e/static_scanners.py), `docs/audit/stubs-e2e/*`): Add `RETIRED_FANTASY_SYMBOLS` regression check and `cpp_spell_missing_from_dat_count == 0` enforcement to `static_scanners.py`, and update [STUB_FINDINGS.jsonl](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/STUB_FINDINGS.jsonl), [COMPLETION_ROADMAP.md](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/COMPLETION_ROADMAP.md), and [README.md](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/README.md) with verified Wave R1–R4 closure receipts.

---

## Verification Plan (Wave R5 — Full Zero-Regression Certification)

Run via **`cert-verifier`** after Wave R4 before closing the swarm:

1. **Out-of-Tree WSL GCC 15.2 ASan/UBSan Strict Build (0 New Warnings):**
   ```powershell
   wsl -- bash -lc 'set -euo pipefail; WORK=/var/tmp/swrip-smaug-purge-cert; rm -rf "$WORK" && mkdir -p "$WORK"; cp -a /mnt/d/SWRIPMUD/{src,area,system,space,planets,clans,boards,gods,player,bin} "$WORK"/; cd "$WORK/src" && make clean && make -j2'
   ```
2. **Automated Enum & BitSet ABI Diff (`0` Shifted Ordinals):**
   Run `docs/audit/stubs-e2e/scanners/abi_enum_diff.py` comparing `/var/tmp/swrip-smaug-purge-abi-baseline.json` against post-purge `src/mud.h` and `src/const.c`.
   *Expected:* `0` ordinal shifts across `item_types`, `apply_types`, `wear_locations`, `affected_by_types`, `exit_flags`, `attack_types`, `defense_types`, `condition_types`, `connection_types`, and `npc_race[0..59]`.
3. **All 5 Static Scanners + `RETIRED_FANTASY_SYMBOLS` Guard:**
   ```powershell
   wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/static_scanners.py --repo /mnt/d/SWRIPMUD --mode post-remediation --check all
   ```
   *Expected:* `all_passed: true`, `0` violations, `cpp_spell_missing_from_dat_count == 0`, `0` dangling `do_*`/`spell_*`/`commands.dat`/`skills.dat` references.
4. **Full 200-Case ASan/UBSan/LSan E2E Gate (All 4 Tiers):**
   ```powershell
   wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/run_e2e.py --tier all --mode gate --json-out /var/tmp/swrip-smaug-purge-e2e.json
   ```
   *Expected:* Exit `0`, `200/200` PASS, `0` skips, `0` ASan/UBSan/LSan errors, `0` leaked bytes.
5. **All 4 Persistence Recovery Suites (`tests/persistence/*`):**
   Run `bounty_recovery_test.py`, `home_recovery_test.py`, `clan_roster_test.py`, and `clone_save_test.py` in WSL.
   *Expected:* `4/4` PASS, `0` sanitizer errors.
6. **40-Area Cold-Boot & Live Command/Force Probe:**
   ```powershell
   wsl -- python3 /mnt/d/SWRIPMUD/docs/audit/stubs-e2e/scanners/runtime_stub_probe.py
   ```
   *Expected:* `40/40` areas booted, `0` boot bugs, `0` `assign_gsn_failures`, `clean_exit: true`, `sanitizer_clean: true`, `0` leaked bytes, and zero regressions on live Star Wars commands & Force powers (`dispel force`, `choke`, `blindness`, `sleep`, `cure light`, `force spray`, `drink`, `eat`, `fill`, `study`, `steal`, `grub`).

---

## Swarm Coordinator Execution Contract

- **Model & Workspace:** Leave `model` unset on all `swarm{action:"add"}` calls; use `workspace:"inherit"` with strict `Hub -> Parallel Disjoint Shards -> Verifier` serialization (`0` overlapping edits per phase). Add `monitor` and keep `.system_generated/swarm/plan.json` updated.
- **Per-Wave Atomic Commits:** Commit each wave (`R1`..`R4`) only after its `verify-rX` worker confirms clean WSL build + ABI diff + static scanners + targeted E2E, making rollback of any wave trivial.
- **No Skipped Gates:** Do not start Wave `R(k+1)` until `verify-rk` posts `[done] PASS`.
