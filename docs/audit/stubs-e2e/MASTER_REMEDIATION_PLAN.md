# SWRIPMUD Unified Master Remediation Plan (All 252 Findings, Swarm-Ready)

## Goal Description & Accounting Proof

This unified plan resolves **all `252 / 252` canonical findings (`STUB-001`..`STUB-252`)** from [STUB_FINDINGS.jsonl](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/STUB_FINDINGS.jsonl) in a single dependency-ordered, zero-regression swarm pipeline. It incorporates and supersedes [SMAUG_PURGE_PLAN.md](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/SMAUG_PURGE_PLAN.md) as **Wave M1** (`48` safe SMAUG/Merc/Diku fantasy removals) followed by **Waves M2–M8** (`204` Star Wars gameplay, SWRIP modernization, OLC2, craft, space/newspace, world-data, help, architectural, and E2E/scanner completions).

### Exact `252 / 252` Mathematical Partition (Zero Omissions, Zero Duplicates, Zero Deferrals)

| Wave | Scope Summary | Findings | Exact `STUB-xxx` Coverage |
|---|---|---:|---|
| **Wave M0** | Pre-flight ABI enum snapshot (`abi_enum_diff.py`), baseline scanners, 200-case E2E & runtime probe | `0` | Verification harness setup |
| **Wave M1.1** | Dead code, `#if 0`, orphan helpers & 90s terminal relics (0 ABI/world risk) | **22** | `STUB-010..012`, `014..015`, `028`, `030..031`, `033..036`, `066..072`, `094`, `124`, `127` |
| **Wave M1.2** | Purge 43 dormant spells (`28+15`), `spell_cause_critical` static, 6 inert skills, reagents & dead mob flags | **13** | `STUB-081`, `083..085`, `088..089`, `091`, `093`, `095`, `098`, `103`, `108`, `110` |
| **Wave M1.3** | Purge pipeweed/`herbs.dat`, `COND_FULL`/`COND_THIRST`, vampire `ITEM_BLOOD`, 18 fantasy `ITEM_*`, `EX_RES1..4`, stale docs/system | **13** | `STUB-009`, `019`, `074..077`, `113`, `116`, `131..132`, `135`, `197..198` |
| **Wave M2** | Core 23-sector terrain sync (`STUB-001` Critical), DB/save persistence, `boards.txt`, Telnet/GMCP/MSSP & staff tools (`grub`, `mapper`, Commando) | **31** | `STUB-001..008`, `013`, `018`, `020..027`, `029`, `032`, `048`, `065`, `073`, `078..079`, `114..115`, `120`, `123`, `128`, `133` |
| **Wave M3** | Star Wars Force powers (`dispel force`, `study`, `bind`, `disguise`), `steal`/`recall`, `aquest` (`AUD-220`), auction, bounties & clans | **30** | `STUB-080`, `082`, `086..087`, `090`, `092`, `096..097`, `099..102`, `104..107`, `109`, `111..112`, `117..119`, `121..122`, `125..126`, `129..130`, `134`, `136` |
| **Wave M4** | OLC2 stabilization & `fold_area` persistence, `craft.c` safety/UX, Batch D prototypes (`#61`/`#10432`/`#10433`) & unimplemented `RESCLASS`/`RST` cleanup | **25** | `STUB-037..047`, `049..052`, `054`, `056..064` |
| **Wave M5** | Space, Newspace (`space2.c`), shipyards (`#1900`), turbocar `#226` & Serin routes, cargo/planets/templates & inactive `space/` cleanup | **20** | `STUB-137..156` |
| **Wave M6** | Active area connectivity (8 unreachable zones), `100M` exploit fix, Batches A–C, `XFSCoolony.are`, `EX_LOCKED` doors, full `help.are` parity & `README.md` | **42** | `STUB-055`, `157..196`, `199` |
| **Wave M7.1** | Architectural migration: `AUD-303` `GameContext` encapsulation & remaining `FLAG_SET` BitSet migrations | **2** | `STUB-016`, `STUB-017` |
| **Wave M7.2** | Architectural completion: Schema-driven OLC2 editors for remaining 9 entity domains | **1** | `STUB-053` |
| **Wave M8** | Re-adopt all excluded E2E cases (`229/229` active), wire `tests/persistence/*`, harden `static_scanners.py`, fix Makefile warnings & final cert | **53** | `STUB-200..252` |
| **Total** | **100% of `STUB_FINDINGS.jsonl`** | **252** | **`0` missing, `0` duplicates, `0` deferrals** |

---

## Locked Best-Judgement Decisions

| Decision Area | Locked Choice | Rationale |
|---|---|---|
| **`do_grub` / `do_ogrub` (`STUB-078`, `STUB-079`)** | **KEEP** out of Wave M1 purge and **complete for SWR** in Wave M2 | Active staff search utility asserted by `T1-F14-05` ([tier1_f10_18.py:1263](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f10_18.py#L1263)) and `T3-14` ([tier3_pairwise.py:1977](file:///d:/SWRIPMUD/tests/e2e/tiers/tier3_pairwise.py#L1977)). |
| **15 dormant Force-compatible spells (`STUB-098`) + 28 D&D spells (`STUB-081`)** | **REMOVE all 43** in Wave M1.2 | `0` callers in `src/*.c` and `0` entries in [skills.dat](file:///d:/SWRIPMUD/system/skills.dat); drives `cpp_spell_missing_from_dat_count` from `51` down to **`0`**. Future Force powers use declarative `spell_smaug` in `skills.dat`. |
| **5 Star Wars-named zero-usage `ITEM_*` (`STUB-135`)** | **KEEP** `ITEM_LOCKPICK (49)`, `ITEM_FUEL (53)`, `ITEM_MAGNET (76)`, `ITEM_STUNGRENADE (95)`, `ITEM_TRACKINGDEVICE (97)`; **RETIRE ONLY the 18 pure fantasy** zero-usage types (`6, 7, 14, 16, 30, 31, 32, 33, 40, 41, 42, 43, 50, 51, 54, 55, 56, 58`) | Preserves future Star Wars item mechanics while stripping fantasy relics with explicit `= N` ABI pinning. |
| **All remaining `needs_design_confirm: true` items** | Execute using the concrete **proposed default specs** in [COMPLETION_ROADMAP.md](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/COMPLETION_ROADMAP.md) & [MASTER_STUB_CATALOG.md](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/MASTER_STUB_CATALOG.md) | Eliminates stalls while locking exact, balanced Star Wars defaults (e.g., `obj #61`, `#10432`, `#10433`, Batches A–C, `boards.txt`, cargo/planet defaults). |

---

## Five Non-Negotiable Zero-Regression ABI & Safety Invariants

1. **Explicit `= N` Enum Ordinal Pinning:** `area/*.are`, `player/*`, corpses, vendors, and `system/craft_recipes.dat` serialize `item_types`, `apply_types`, `wear_locations`, and `condition[]` indices as raw integers. Every retired constant uses explicit `= N` pinning on the next surviving constant (e.g., `/* 6-7: retired */ ITEM_TREASURE = 8,`), verified after every wave by `abi_enum_diff.py` (`0` shifted ordinals allowed).
2. **Explicit BitSet / `BVxx` Index Pinning:** `AFF_ICESHIELD (28)`, `APPLY_PALM (38)`, `APPLY_BREW`, `EX_RES1..4`, `RANDIW_PROG`, `SPEECHIW_PROG`, and retired `ATCK_*`/`DFND_*` bits keep explicit bit positions on all surviving flags; retired entries are stripped from builder UI and dead runtime branches.
3. **Preserve All Live Force Dispatch & Active World Objects/Exits:**
   - **Live Force/Spell Engine:** Preserve `spell_smaug` (51 active Force powers), `spell_dispel_magic` (`dispel force`), `spell_blindness`, `spell_sleep`, `spell_cause_critical_no_fighting` (`choke`) + static `spell_cause_critical`, and `spell_smaug` internal helpers (`spell_attack`, `spell_affect`, `spell_affectchar`, `spell_area_attack`, `spell_create_obj`, `spell_create_mob`, `spell_obj_inv`).
   - **Active World Objects & Exits:** Preserve `ITEM_PEN=21` (`1`), `ITEM_BLOOD=27` (`1` + `makeobjs.c`), `ITEM_BLOODSTAIN=28` (`1` + `makeobjs.c`), `ITEM_BOOK=35` (`4` Sith/Kuat books: `darkhand #613`, `kuatcity.are #23035–#23037`), `ITEM_MAP=45` (`1`), `ITEM_PAPER=47` (`4`), `ITEM_GOVERNMENT=84` (`8`), `ITEM_SCOPE=87` (`1`), and **`EX_SWIM (BV04)`** (`6` active exits).
4. **Tolerant Legacy Loaders (`db.c`/`save.c`/`tables.c`):** Never crash or hard-abort if an archived pfile, area, skill, or sysdata file contains a retired keyword (`Mobthac0`, `Rent`, `Components`, `Muse`, `Think`, or an affect `sn >= TYPE_HERB`); parse-and-ignore cleanly.
5. **Strict `Hub (1 worker) -> Parallel Disjoint Shards (0 file collisions) -> Verifier Gate -> Atomic Wave Commit`:** Shared files (`src/mud.h`, `src/tables.c`, `system/*.dat`, `area/help.are`) are always modified first by a single **`Hub`** worker, then disjoint `.c`/data shards run in parallel with **zero overlapping files**, then a **`Verifier`** runs the WSL ASan/UBSan build + `abi_enum_diff.py` + `static_scanners.py` + targeted E2E before committing that wave atomically.

---

## End-to-End Swarm Pipeline

```mermaid
flowchart TD
    M0["Wave M0: baseline-verifier\nAuthor abi_enum_diff.py + capture baseline ABI, scanners, 200 E2E & probe"]
    M1["Wave M1 (48 Findings): Safe SMAUG Fantasy Purge\nM1.1 (22 dead/90s) -> verify -> M1.2 (13 spells/skills/flags) -> verify -> M1.3 (13 herbs/food/items/docs) -> verify"]
    M2["Wave M2 (31 Findings): Core 23-Sector Terrain, DB/Save, Net/GMCP/Boards & Staff Tools"]
    M3["Wave M3 (30 Findings): Star Wars Force/Skills/Combat, Quests (AUD-220), Economy & Clans"]
    M4["Wave M4 (25 Findings): OLC2 Stabilization & Persistence, Crafting & Resource Cleanup"]
    M5["Wave M5 (20 Findings): Space, Newspace, Shipyards (#1900), Transit (#226/Serin) & Planets"]
    M6["Wave M6 (42 Findings): World Areas (Batches A-C, Connectivity, Exploits), help.are & README"]
    M7["Wave M7 (3 Architectural Findings)\nM7.1: GameContext (STUB-016) & BitSets (STUB-017) -> verify\nM7.2: 9 New OLC2 Entity Editors (STUB-053) -> verify"]
    M8["Wave M8 (53 Findings) + Final Certification\nRe-adopt 229/229 E2E, wire tests/persistence/*, harden scanners, 0 warnings\nFull Cert: WSL Build + ABI Diff + Scanners + 229/229 E2E + 4 Persistence + Cold Boot"]

    M0 --> M1 --> M2 --> M3 --> M4 --> M5 --> M6 --> M7 --> M8
```

---

## Complete Wave-by-Wave Specifications (Waves M0–M8)

### Wave M0 — Pre-Flight Baseline & ABI Snapshot (`baseline-verifier`)
- Author `docs/audit/stubs-e2e/scanners/abi_enum_diff.py` and capture `/var/tmp/swrip-master-abi-baseline.json` (recording every numeric enum value and bit index across `item_types`, `apply_types`, `wear_locations`, `affected_by_types`, `exit_flags`, `attack_types`, `defense_types`, `condition_types`, `connection_types`, `sector_types`, `prog_types`, and `npc_race[0..59]` in `src/mud.h` and `src/const.c`).
- Run baseline checks in WSL (`static_scanners.py`, `run_e2e.py --tier all --mode gate`, `runtime_stub_probe.py`) so Wave M1 starts from a verified green snapshot.

---

### Wave M1 — Zero-Regression SMAUG / Merc / Diku Fantasy Purge (`48` Findings)

#### Wave M1.1 — Dead Code, `#if 0`, Orphan Helpers & 90s Terminal Relics (`22` Findings)
- **Findings:** `STUB-010`, `STUB-011`, `STUB-012`, `STUB-014`, `STUB-015`, `STUB-028`, `STUB-030`, `STUB-031`, `STUB-033`, `STUB-034`, `STUB-035`, `STUB-036`, `STUB-066`, `STUB-067`, `STUB-068`, `STUB-069`, `STUB-070`, `STUB-071`, `STUB-072`, `STUB-094`, `STUB-124`, `STUB-127`
- **Hub (`m11-hub`):** `src/mud.h`, `src/tables.c`, `system/commands.dat`, `area/help.are`
  - Remove dead entity fields (`special_skills`, `openedtourney`, `mobthac0`, `rent`), stale prototypes (`attack_table[13]`, `requip_char`, `#if 0 reboot_check`), `do_rip`/`send_rip_*` + `help.are` `RIP` topic, and `CON_GET_MSP` + 9 unused `CON_*` states.
- **Parallel Disjoint Shards:**
  - `m11-core` (`src/db.c`, `src/save.c`, `src/const.c`): `tail_chain()`, fake request-pipe log, duplicate `RANGES` branch, dead `mobthac0`/`rent` copies (tolerant read-skip kept), `write_char_mobile`/`read_char_mobile`, `attack_table[13]`, `AM..AA`/`SLOT`/`LI` macros, duplicate `"stab"`.
  - `m11-comms` (`src/comm.c`, `src/act_comm.c`, `src/act_info.c`, `src/comments.c`, `src/id.c`): Dead `whocount.pl`/`daily.sh` `fork()`/`execl()`, `nanny_get_msp()` (routing straight to `show_title()` for [telnet_client.py:695](file:///d:/SWRIPMUD/tests/e2e/telnet_client.py#L695)), `do_rip`, retired `pray`/`council`/`guild`/`order` from `channel_names[]` & `do_channels` + `PLR_NICE` config display, stale `"cast identify"` & dead blocks, `#ifdef NOTDEFD` in `comments.c` + offline comment/substate fix, unused IDENT buffer / `workaround()` in `id.c`.
  - `m11-world` (`src/act_wiz.c`, `src/update.c`, `src/mud_prog.c`, `src/handler.c`, `src/special.c`, `src/act_move.c`): `#if 0 do_owhere`, `#if 0 reboot_check`, `#ifdef UNDEFD mob_act`, dead MUDProg `#ifdef`s, `name_stamp_stats()`, `affect_bit_name_obs()`, `do_diagnose` `xxxobxxx`/`mm`, `spec_random_pop`, dead `brief`/exit-trap comment.
- **Gate (`verify-m11`):** WSL ASan/UBSan build + `abi_enum_diff.py` + `static_scanners.py` + E2E Tiers (`F01..F05, F13..F16`) -> Atomic commit.

#### Wave M1.2 — 43 Dormant Spells, 6 Inert Skills, Spell Reagents & Dead Mob Flags (`13` Findings)
- **Findings:** `STUB-081`, `STUB-083`, `STUB-084`, `STUB-085`, `STUB-088`, `STUB-089`, `STUB-091`, `STUB-093`, `STUB-095`, `STUB-098`, `STUB-103`, `STUB-108`, `STUB-110`
- **Hub (`m12-hub`):** `src/mud.h`, `src/tables.c`, `system/skills.dat`, `area/help.are`
  - Remove all `43` dormant `spell_*` decls/dispatch (`28` from `STUB-081` + `15` from `STUB-098`) + orphaned `help.are` topics (`create water`, `curse`, `pass door`, `recharge`, `revive`); unexport `spell_cause_critical`; remove `say_spell`/`personal_lookup`/`learn_from_failure` decls; remove `6` inert skills (`gemcutting`, `bite`, `claw`, `sting`, `tail`, `brew`) & `Components V@43~`; pin `APPLY_BREW`, `_AFF_RESERVED_28`, and surviving `ATCK_*` (`PUNCH`, `KICK`, `TRIP`, `BACKSTAB`) & `DFND_*` (`PARRY`, `DODGE`, `DISARM`, `GRIP`) indices.
- **Parallel Disjoint Shards:**
  - `m12-magic-combat` (`src/magic.c`, `src/fight.c`, `src/skills.c`, `src/swskills.c`, `src/mud_prog.c`): Delete the 43 spells + `make_poly_mob()`, make `spell_cause_critical` `static` (preserving `choke`), delete `process_spell_components()`, `say_spell()`, `personal_lookup()`, `do_sset` `"adept"`, `learn_from_failure()` + 35+ call sites, `death_cry()` + call site, unreachable `raw_kill()` blocks.
  - `m12-db-builder` (`src/db.c`, `src/handler.c`, `src/build.c`, `src/olc2.c`): Remove 6 `ASSIGN_GSN` lookups, keep `fread_skill()` tolerant of `Components`, make `APPLY_BREW` a no-op in `affect_modify()`, remove `AFF_ICESHIELD` branch & builder flag, hide 28 `ATCK_*` / 18 `DFND_*` dead flags from builder/OLC UI while preserving `db.c` load tolerance.
- **Gate (`verify-m12`):** WSL ASan/UBSan build + `abi_enum_diff.py` + `static_scanners.py` (`cpp_spell_missing_from_dat_count == 0`!) + E2E Tiers (`F09, F10, F11`) -> Atomic commit.

#### Wave M1.3 — Pipeweed/Herbs, Hunger/Thirst, Vampire Blood, 18 Fantasy `ITEM_*` & Stale Docs (`13` Findings)
- **Findings:** `STUB-009`, `STUB-019`, `STUB-074`, `STUB-075`, `STUB-076`, `STUB-077`, `STUB-113`, `STUB-116`, `STUB-131`, `STUB-132`, `STUB-135`, `STUB-197`, `STUB-198`
- **Hub (`m13-hub`):** `src/mud.h`, `src/tables.c`, `system/commands.dat`, `system/herbs.dat` (`DELETE`), `area/help.are`
  - Delete `herbs.dat`, `herb_table`/`do_smoke`/`do_tamp` + `help.are` topics; retire only the **18** zero-usage fantasy `ITEM_*` (`6, 7, 14, 16, 30, 31, 32, 33, 40, 41, 42, 43, 50, 51, 54, 55, 56, 58`) with explicit `= N` pins (keeping `ITEM_PEN=21`, `BLOOD=27`, `BLOODSTAIN=28`, `BOOK=35`, `MAP=45`, `PAPER=47`, `LOCKPICK=49`, `FUEL=53`, `MAGNET=76`, `GOVERNMENT=84`, `SCOPE=87`, `STUNGRENADE=95`, `TRACKINGDEVICE=97`); remove `EX_RES1..4` (keeping `EX_SWIM`!), `RANDIW_PROG`/`SPEECHIW_PROG`, `norecall` help; pin `APPLY_PALM=38`.
- **Parallel Disjoint Shards:**
  - `m13-misc-update` (`src/misc.c`, `src/update.c`, `src/save.c`, `src/db.c`, `src/skills.c`, `src/magic.c`): Delete `do_smoke`/`do_tamp`/`ITEM_PIPE`/`herb_*` + add tolerant `fread_char()` `TYPE_HERB` ignore guard; clean `COND_FULL`/`COND_THIRST` while keeping `COND_DRUNK`/`COND_BLEEDING`/`condition[MAX_CONDS]`; strip vampire `ITEM_BLOOD` search in `do_drink` (keeping `limbo.are #17/#18`!), fix `ITEM_DROID_CORPSE` duplicate in `do_fill`, clean `ITEM_MONEY` `"yet"` stub.
  - `m13-builders` (`src/build.c`, `src/olc2.c`, `src/const.c`, `src/handler.c`): Replace 18 retired `o_types[]` with `"_reserved_N"` (rejected on create/set), prune `g_olc_item_value_info`, hide `EX_RES1..4`/`APPLY_PALM`, prune `r60..r90` tail slots in `npc_race[]` (keeping `0..59` pinned).
  - `m13-mprog` (`src/mud_prog.c`, `src/mud_comm.c`): Remove `norecall($n)` stub & `RANDIW_PROG`/`SPEECHIW_PROG` remnants.
  - `m13-docs-sys` (`doc/*`, `system/log.txt`, `system/usage.txt`, `system/sysdata.dat`): Archive/remove obsolete Merc 2.1 / SMAUG 1.0 `doc/*.txt` (keeping `license.*`, `swripwin.txt`, `mudprogs/*`); clean stale 2000-era `log.txt`/`usage.txt`/`Muse`/`Think` lines in `sysdata.dat` (keeping `fread_sysdata()` tolerant).
- **Gate (`verify-m13`):** WSL ASan/UBSan build + `abi_enum_diff.py` + `static_scanners.py` + E2E Tiers (`F02, F07, F08, F11, F14, F15`) -> Atomic commit.

---

### Wave M2 — Core 23-Sector Terrain, DB/Save Persistence, Networking/GMCP & Staff Tools (`31` Findings)
- **Findings:** `STUB-001` (`Critical`), `STUB-002..008`, `STUB-013`, `STUB-018`, `STUB-020..027`, `STUB-029`, `STUB-032`, `STUB-048`, `STUB-065`, `STUB-073`, `STUB-078..079`, `STUB-114..115`, `STUB-120`, `STUB-123`, `STUB-128`, `STUB-133`
- **Hub (`m2-hub`):** `src/mud.h`, `src/tables.c`, `system/commands.dat`, `boards/boards.txt`
  - Seed `boards/boards.txt` for the 38 placed world board/mail terminals (`STUB-020`); wire `do_vnums`/`do_newzones` (`STUB-013`); align `mud.h` helpers/prototypes (`STUB-001..004`, `STUB-024..025`, `STUB-032`).
- **Parallel Disjoint Shards:**
  - `m2-core-db-save` (`src/db.c`, `src/save.c`, `src/const.c`, `src/player.c`, `src/reset.c`): Persist `mob_index_data::perm_frc` & `obj_index_data::level` + `make_mobile`/`make_object` propagation (`STUB-002`); persist `whoCloak`, `blaster_setting`, PC `height`/`weight` (`STUB-003`); finish retiring `AUD-102` wilderness stubs (`STUB-004`); retire commented `load_production`/`depletion`/`supply` (`STUB-005`); remove `set_alarm`/`call_to_stop`/stderr DEBUG (`STUB-006`); atomic `.dat` writes & remove `SKILL_MAX` from `skill_tname[]` (`STUB-007`); calibrate/clean `lck_app`/`frc_app` (`STUB-008`); reconcile `race_table` languages (`STUB-018`); support `'B'` resets in `reset.c:place_reset` (`STUB-048`); fix `Lck`/`Frc` stubs, `FORCE_ABILITY > 1` gate, `do_score("test")` debug branch (`STUB-114`, `STUB-120`, `STUB-128`).
  - `m2-terrain-move-obj` (`src/act_move.c`, `src/act_obj.c`, `src/skills.c`, `src/swskills.c`, `src/space.c`): Synchronize **23-value `sector_types`** across `movement_loss[]`, `sect_names[]`, `sect_types[]`, `sent_total[]`, `room_sents[]`, boat/drowning checks (`SECT_OCEAN`), and terrain switches (`do_scan`/`dig`/`bury`/`mine`) (`STUB-001`, `STUB-115`); tighten `wear_obj` `ITEM_LIGHT` & `ITEM_HOLD` skip list (`STUB-123`).
  - `m2-net-gmcp-comms` (`src/comm.c`, `src/act_comm.c`, `src/act_info.c`, `src/boards.c`, `src/gmcp.c`, `src/interp.c`, `src/act_wiz.c`): Wire `CHANNEL_MUSIC` & `CHANNEL_QUEST` (`STUB-021`), populate `DESCRIPTOR_DATA::hostip` (`STUB-022`), mail numeric offset & vote/trust guards (`STUB-023`), expand `gmcp.c` (`Comm`/`Ship`/`Group`/`IRE.Misc`) (`STUB-024`), fix `TELOPT_MSSP` & `TTYPE` flags + live `send_mssp()` (`STUB-025`, `STUB-026`), fix `interp.c` OLC/craft/alias hook ordering & `SUB_CRAFT_MENU` (`STUB-027`), display `extra_removers` in `do_bstat` (`STUB-029`), remove dead `comm.c` helpers (`STUB-032`), fix `do_who` fallback & `do_showstatistic_web` (`STUB-133`).
  - `m2-tick-grub` (`src/update.c`, `src/mapper.c`, `src/grub.c`): Update `update.c` terrain checks for `SECT_MAX=23` (`STUB-115`), fix `mapper.c:do_draw` SN 52->50 mismatch breaking scanner `#32232` (`STUB-065`), implement `COMMANDO_ABILITY` formula in `update.c:max_level()` (`STUB-073`), implement SWR pfile backing & 104 `ITEM_*` tables in `grub.c` (`STUB-078`, `STUB-079`).
- **Gate (`verify-m2`):** WSL ASan/UBSan build + `abi_enum_diff.py` + `static_scanners.py` + E2E Tiers (`F01..F06, F08, F13, F14, F16`) -> Atomic commit.

---

### Wave M3 — Star Wars Force, Skills, Combat, Quests (`AUD-220`), Economy & Clans (`30` Findings)
- **Findings:** `STUB-080`, `STUB-082`, `STUB-086..087`, `STUB-090`, `STUB-092`, `STUB-096..097`, `STUB-099..102`, `STUB-104..107`, `STUB-109`, `STUB-111..112`, `STUB-117..119`, `STUB-121..122`, `STUB-125..126`, `STUB-129..130`, `STUB-134`, `STUB-136`
- **Hub (`m3-hub`):** `src/mud.h`, `src/tables.c`, `system/commands.dat`, `system/skills.dat`
  - Fix 5 Tongue `spell_smaug` -> `spell_null` (`STUB-096`), wire `do_cutdoor` (`STUB-097`), swap `punch`/`stun` wiring (`STUB-104`), unlock 5 mortal-gated live skills (`STUB-105`), remove `do_make` stub (`STUB-122`), remove `first_senator`/`first_guard` globals (`STUB-136`).
- **Parallel Disjoint Shards:**
  - `m3-force-combat` (`src/magic.c`, `src/skills.c`, `src/swskills.c`, `src/fight.c`, `src/special.c`): Implement `check_illegal_psteal` (`STUB-080`), `spec_customs_alcohol` `in_room`/value guard (`STUB-082`), `spell_create_mob` / `spell_obj_inv` `rSPELL_FAILED` checks (`STUB-086`, `STUB-106`), `spell_blindness`/`spell_sleep` PK branches (`STUB-087`), `do_recall` `ROOM_NO_RECALL` (`STUB-090`), `WEAPON_VIBRO_AXE` battery check (`STUB-092`), `spell_dispel_magic` PC affect stripping (`STUB-099`), `do_study` `ITEM_BOOK` check (`STUB-100`), `do_bind`/`aff_paralysis` (`STUB-101`), `do_disguise`/cloak unification (`STUB-102`), Force skill `check_skill` alignment (`STUB-107`), `spec_police` jail VNUMs (`STUB-109`), verify `raw_kill` questmob hook (`STUB-111`), implement `spec_questmaster` (`STUB-112`).
  - `m3-quests-econ` (`src/misc.c`, `src/shops.c`, `src/bounty.c`, `src/krearena.c`, `src/save.c`): Re-enable and complete `do_aquest request` + `generate_quest()` (`AUD-220`, `STUB-129`), expand `do_auction` allowlist/inspection (`STUB-130`), persist vendor `Description` & show repair fields (`STUB-125`), fix `do_rembounty` & hunter check (`STUB-119`), fix `do_accept`/`show_jack_pot`/`if(1==1)` (`STUB-126`).
  - `m3-clans` (`src/clans.c`, `clans/*`): Wire `outcast` in `do_empower` (`STUB-117`), fix `do_members` delete disk desync, `update_member`, `do_showplanet`, unknown subcommand fallthrough (`STUB-118`, `STUB-121`), remove `do_make` (`STUB-122`), configure clan enlist rooms in `clans/*.clan` (`STUB-134`), remove senator/guard globals (`STUB-136`).
- **Gate (`verify-m3`):** WSL ASan/UBSan build + `static_scanners.py` + E2E Tiers (`F08, F09, F10, F15, F16`) + `bounty_recovery_test.py` + `clan_roster_test.py` -> Atomic commit.

---

### Wave M4 — OLC2 Stabilization, Crafting & Resource Cleanup (`25` Findings)
- **Findings:** `STUB-037..047`, `STUB-049..052`, `STUB-054`, `STUB-056..064`
- **Hub (`m4-hub`):** `src/mud.h`, `src/olc.h`, `src/craft.h`, `src/interp.c`, `area/limbo.are`, `area/newacad.are`
  - Remove unimplemented `RESCLASS`/`RST` resource taxonomy & `resource_*_names` (`STUB-060`), unused `CraftAffectTarget` (`STUB-064`); ratify Batch D prototypes (`#61`, `#10432`, `#10433` — `STUB-056..058`).
- **Parallel Disjoint Shards:**
  - `m4-olc-build` (`src/olc.c`, `src/olc2.c`, `src/build.c`, `src/db.c`): Fix `fold_area_file` complexmob `'Z'` `saving_*`/RIS check (`STUB-037`), `do_rset sector` bounds guard (`STUB-038`), `medit`/`shopset`/`cfedit` `EARLY` direction-alias pass-through (`STUB-039`), bare `hedit` empty-keyword guard (`STUB-040`), `medit`/`oedit` field parity & `layers` (`STUB-041`, `STUB-042`), `ITEM_RESOURCE..SALVAGE` handling (`STUB-043`, `STUB-060`), `room_olc_save`/`object_olc_save` real save (`STUB-044`), concurrent editor locks (`STUB-045`), `olc room`/`bitset_apply_from_string` (`STUB-046`), shifted `build.c` diagnostics (`STUB-047`), `home_generation` schema (`STUB-049`), dead `olc_room_edit_help`/`object_olc_after_revert` (`STUB-050`), `olc_show_craft`/`olc_show_shop` (`STUB-051`), dead `build.c` stubs (`STUB-052`).
  - `m4-craft` (`src/craft.c`, `system/craft_recipes.dat`): Add `smash_tilde` in `craft_cmd_name`/`craft_cmd_set` (`STUB-054`), `cfedit` slot visibility & vnum validation (`STUB-059`), blocked-wear guards on crafting (`STUB-061`), fix `do_craft_build` substate/leak/1% fail (`STUB-062`), fix `craft_show_session`/list/select/loader fallbacks (`STUB-063`).
- **Gate (`verify-m4`):** WSL ASan/UBSan build + `abi_enum_diff.py` + `static_scanners.py` + E2E Tiers (`F11, F12`) -> Atomic commit.

---

### Wave M5 — Space, Newspace, Shipyards (`#1900`), Transit (`#226`/Serin) & Planets (`20` Findings)
- **Findings:** `STUB-137..156`
- **Hub (`m5-hub`):** `src/mud.h`, `src/space2.h`, `system/commands.dat`, `system/skills.dat`, `space/ship.lst`
  - Wire `do_sabotage` & `do_repair_module` (`STUB-141`), retire dead space enums (`SECT_SPACE`, `SHIP_REFUEL`, `SHIP_FLYING`) & unused ship/tracker fields (`STUB-155`, `STUB-156`), delete 350 broken inactive ship files + 0-byte `tz32462.ship` + malformed `Wroona` (`STUB-146`).
- **Parallel Disjoint Shards:**
  - `m5-space-core` (`src/space.c`): `launchship` fallback & `do_land`/`landship` security flags (`STUB-140`), `do_fuel` named-ship lookup (`STUB-147`), clean retired `HEAVY_BOMB` & `upgradeblock`/`alarm` (`STUB-148`, `STUB-149`), persist non-landed ship flight vectors & hyperspace state (`STUB-150`), fix `do_setship`/`do_setspaceobject`/`do_copyship` (`STUB-151`), prune write-only fields & `print_distance_ship` (`STUB-154`, `STUB-155`).
  - `m5-newspace-tpl` (`src/space2.c`, `src/templateparse.c`): Cargo search & `ship->maxcargo` (`STUB-139`), `MOD_HULL` slot limit & `MOD_FLAG` ship-ownership check (`STUB-142`), `build_template_ship` stats & `do_transship` `CAPITAL_SHIP` check (`STUB-143`), `space2.c` arg/vector edge fixes (`STUB-152`), `templateparse.c` `DIR_SOMEWHERE`/ExtraDesc/Mudprogs/cockpit (`STUB-153`).
  - `m5-space-data` (`space/*.space`, `space/*.ship`, `planets/*.planet`): Add Rebel shipyard `#1900` + missing dock `.space` records (`STUB-137`), activate Serin shuttle routes & turbocar `#226` stops (`STUB-138`), populate `Cargo` + `Gravity` + `SPACE_SUN` (`STUB-139`, `STUB-144`), populate `BaseValue`/`Flags`/`PopSupport` in all 8 `.planet` files (`STUB-145`).
- **Gate (`verify-m5`):** WSL ASan/UBSan build + `static_scanners.py` + E2E Tiers (`F17`, `T4-08`) -> Atomic commit.

---

### Wave M6 — World Areas (Batches A–C, Connectivity, Exploits), `help.are` & `README.md` (`42` Findings)
- **Findings:** `STUB-055`, `STUB-157..196`, `STUB-199`
- **Parallel Disjoint Shards:**
  - `m6-areas-quests` (`area/Ryloth.are`, `area/corus.pt2`, `area/hunters.guild`, `area/kuatcity.are`, `area/mc90`, `area/omni_complex`, `area/limbo.are`): Fix `hunters.guild` `100M` exploit & `corus.pt2` unbalanced `if`/`endif` (`STUB-159`), clean 18 empty MUDProgs (`STUB-160`), resolve Batches A & B (`STUB-161..164`, `167..175`, `180`), repair `hunters.guild` Batch C (`STUB-177`), `limbo` / `omni_complex` cleanup.
  - `m6-areas-world` (`area/XFSCoolony.are` [`DELETE`], `area/space.are`, `area/corulag.are`, `area/honoghr`, `area/hunter.ships`, `area/kashyyyk`, `area/mall`, `area/mosespa.are`, `area/quarren.are`, `area/corellia.are`, `area/byss.jail`, `area/xfscolony.are`, `area/monument.plaza`, `area/darkhand`, `area/coruscant_streets`, remaining `area/*` excluding `help.are`): Remove colliding `XFSCoolony.are` (`STUB-157`), wire 8 disconnected active areas into world navigation (`STUB-158`), clean `space.are:9773` (`STUB-165`), resolve exit removals & Akatamer prose (`STUB-166`), Masoc `#22502` (`STUB-175`), Batch C resets (`STUB-176`, `178`, `181..186`), 77 `EX_LOCKED` `-1` doors (`STUB-179`), `byss.jail` / `BV30` cleanup (`STUB-187`).
  - `m6-help-are` (`area/help.are`, `src/act_info.c` [`do_nohelps`]): Author missing topics for 9/18 craft recipes (`STUB-055`), 7 Trivia commands (`STUB-188`), 142 commands (`STUB-189`), 57 skills (`STUB-190`), 27 Shard 07 commands (`STUB-193`); fix 44 stale topics (`STUB-191`), OLC syntax drift (`STUB-192`), `AQUEST`/shop refs (`STUB-194`), 45 empty/unfinished topics (`STUB-195`); fix `do_nohelps` column overflow (`STUB-196`).
  - `m6-readme` (`README.md`): Update for retired wilderness, OLC `cfedit`, and WSL build/test workflow (`STUB-199`).
- **Gate (`verify-m6`):** WSL ASan/UBSan build + `static_scanners.py` (0 active VNUM collisions, 0 broken exits/resets) + `runtime_stub_probe.py` (`nohelps` == 0!) + `harlef_courier.py` & `officers_lounge.py` -> Atomic commit.

---

### Wave M7 — Architectural Completion (`3` Findings, Isolated Behind Full Regression Safety Net)

#### Wave M7.1 — `GameContext` Encapsulation & Remaining `FLAG_SET` Migrations (`2` Findings)
- **Findings:** `STUB-016` (`AUD-303`), `STUB-017`
- **Hub (`m71-hub`):** `src/mud.h`, `src/olc.h` -> migrate remaining legacy bitmask fields to `FLAG_SET` and move process-wide registries/hash/descriptor lists onto `GameContext` cleanly.
- **Parallel Shards (`m71-core`, `m71-gameplay`, `m71-space`):** Partitioned `.c` callers across core/comms, gameplay/combat, and space.
- **Gate (`verify-m71`):** Full WSL build + `static_scanners.py` + `run_e2e.py --tier all --mode gate` (`200/200` PASS) -> Atomic commit.

#### Wave M7.2 — Remaining 9 Schema-Driven OLC2 Entity Editors (`1` Finding)
- **Findings:** `STUB-053`
- **Hub (`m72-hub`):** `src/olc.h`, `src/mud.h`, `src/interp.c`, `src/tables.c`, `system/commands.dat`, `area/help.are`, `src/Makefile` -> register OLC2 descriptors/commands for `areas`, `resets`, `mudprogs`, `clans`, `planets`, `ships`, `skills`, `commands`, `help`.
- **Implementation Shards (`m72-olc-world`, `m72-olc-sys`):** Implement the 9 schema tables and `OlcOps` save/revert/show hooks in `src/olc2.c` (or split into `src/olc_world.c` & `src/olc_sys.c` registered in `src/Makefile`).
- **Gate (`verify-m72`):** Full WSL build + interactive OLC2 smoke test across all 14 entity editors + E2E Tiers (`F11`) -> Atomic commit.

---

### Wave M8 — Full `229`-Case E2E Adoption, Scanner Hardening, Build Polish & Final Certification (`53` Findings)
- **Findings:** `STUB-200..252`
- **Parallel Disjoint Shards:**
  - `m8-build-scripts` (`src/Makefile`, `src/Makefile-win` [`DELETE`], `bin/startup`, `TEST_READY.md`): Fix compiler warnings & add `make test` (`STUB-219`), remove retired `Makefile-win` (`STUB-251`), configure `ASAN_OPTIONS`/`LSAN_OPTIONS` in `bin/startup` (`STUB-231`), sync `TEST_READY.md` (`STUB-232`).
  - `m8-scanners` (`tests/e2e/static_scanners.py`): Upgrade `live_not_implemented_stubs` (`STUB-236`), catch silent-noop commands (`STUB-237`), enforce `0` orphaned `do_*`/`spell_*`/`RETIRED_FANTASY_SYMBOLS` & `0` broken unreferenced VNUMs in `post-remediation` (`STUB-241`, `STUB-242`), enforce `disabled` recipe & `save_senate` checks (`STUB-247`, `STUB-248`), tighten `const_and_format_audit` (`STUB-252`).
  - `m8-e2e-tiers-1-2` (`tests/e2e/manifest.py`, `tests/e2e/tiers/tier1_*.py`, `tests/e2e/tiers/tier2_*.py`): Re-adopt all `29` restorable excluded cases + remove obsolete `T1-F04-03` (`STUB-201..217`, `STUB-220..230`, `STUB-243..244`), un-mask `T1-F15-03` (`aquest`), `T1-F17-06` (`fly`/`bomb`/etc.), `T2-F17-01` (`#1900`/`#226`), `T1-F16-03` (`boards.txt`) (`STUB-234`, `235`, `240`), fix `tier*.py` docstrings (`STUB-233`), add OLC2/craft/newspace/GMCP/nohelps coverage (`STUB-238`, `239`, `245`, `246`, `249`, `250`).
  - `m8-e2e-tiers-3-4-persist` (`tests/e2e/run_e2e.py`, `tests/e2e/harlef_courier.py`, `tests/e2e/tiers/tier3_pairwise.py`, `tests/e2e/tiers/tier4_workloads.py`, `tests/persistence/*`): Wire `tests/persistence/*` into `run_e2e.py` and clean staged `/var/tmp` dirs (`STUB-200`), replace `transfer`/`goto` shortcuts with real connected world walks (`STUB-218`), fix UTF-8 mojibake in `tier3_pairwise.py:1` (`STUB-233`).

---

## Final Certification Verification Plan (`cert-final` after Wave M8)

1. **Out-of-Tree WSL GCC 15.2 ASan/UBSan Clean Build (`0` Warnings):**
   ```powershell
   wsl -- bash -lc 'set -euo pipefail; WORK=/var/tmp/swrip-master-cert; rm -rf "$WORK" && mkdir -p "$WORK"; cp -a /mnt/d/SWRIPMUD/{src,area,system,space,planets,clans,boards,gods,player,bin} "$WORK"/; cd "$WORK/src" && make clean && make -j2'
   ```
2. **ABI Enum & BitSet Integrity (`abi_enum_diff.py`):** Confirm `0` shifted ordinals/bit positions relative to `/var/tmp/swrip-master-abi-baseline.json`.
3. **All 5 Static Scanners + Fantasy Purge Guard:**
   ```powershell
   wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/static_scanners.py --repo /mnt/d/SWRIPMUD --mode post-remediation --check all
   ```
   *Expected:* `all_passed: true`, `0` violations, `cpp_spell_missing_from_dat_count == 0`, `0` retired fantasy regressions.
4. **Full `229`-Case ASan/UBSan/LSan E2E Gate + Persistence Suite:**
   ```powershell
   wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/run_e2e.py --tier all --mode gate --json-out /var/tmp/swrip-master-e2e-cert.json
   ```
   *Expected:* Exit `0`, `229/229` PASS (`0` excluded, `0` failed, `0` skipped), `4/4` `tests/persistence/*` PASS, `0` ASan/UBSan/LSan errors, `0` leaked bytes.
5. **40-Area Cold-Boot & Live Runtime Probe:**
   ```powershell
   wsl -- python3 /mnt/d/SWRIPMUD/docs/audit/stubs-e2e/scanners/runtime_stub_probe.py
   ```
   *Expected:* `40/40` areas booted, `0` boot bugs, `0` missing command/skill help topics, `0` silent-noop commands, `14/14` OLC2 editors verified, `clean_exit: true`, `sanitizer_clean: true`.
6. **Audit Ledger Sync:** Update `docs/audit/stubs-e2e/{STUB_FINDINGS.jsonl,README.md,COMPLETION_ROADMAP.md}` to reflect `252 / 252` verified closed.

---

## Swarm Coordinator Execution Contract

- **Model & Workspace:** Leave `model` unset on all `swarm{action:"add"}` calls; use `workspace:"inherit"` with strict `Hub -> Disjoint Parallel Shards -> Verifier` serialization (`0` overlapping edits per phase). Add `monitor` and keep `.system_generated/swarm/plan.json` updated.
- **Per-Wave Atomic Commits:** Commit each wave (`M1.1`..`M8`) only after its `verify-mX` worker confirms clean WSL build + ABI diff + static scanners + targeted E2E, making rollback of any wave trivial.
- **No Skipped Gates:** Do not start Wave `M(k+1)` until `verify-mk` posts `[done] PASS`.
