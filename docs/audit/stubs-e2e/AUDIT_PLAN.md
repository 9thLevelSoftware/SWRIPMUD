# SWRIPMUD Swarm E2E Audit Plan: Stubs & Unfinished Code

## Locked Scope & User Decisions

Following your completed Waves 0–4 and post-Wave 4 bug-fixing run (`c276c6e` — `304` verified fixed, `0` open, `10` deferred by decision, `9` superseded in [REMEDIATION_LEDGER.md](file:///d:/SWRIPMUD/docs/audit/REMEDIATION_LEDGER.md)), this plan governs a **second, focused end-to-end Swarm audit specifically targeting stubs, unfinished code, partial migrations, silent no-ops, and incomplete data/runtime wiring**.

All three scope decisions are locked:

1. **Audit-Only Boundary:** Strictly zero edits to production files (`src/`, `area/`, `system/`, `space/`, `planets/`, `clans/`, `boards/`, `doc/`, `tests/`). All audit outputs are written exclusively under `docs/audit/stubs-e2e/`, and all live compilation/runtime probing runs out-of-tree in isolated WSL `/var/tmp/swrip-stub-audit-*` workspaces (matching [TEST_READY.md](file:///d:/SWRIPMUD/TEST_READY.md)).
2. **Zero Deferrals — Document ALL Unfinished Surfaces for Fixing:** No `Defer` or `Leave Gated` disposition bucket. All **10** `Deferred by decision` rows in [REMEDIATION_LEDGER.md](file:///d:/SWRIPMUD/docs/audit/REMEDIATION_LEDGER.md) (`AUD-092`, `AUD-102`, `AUD-178`, `AUD-217`, `AUD-220`, `AUD-246`, `AUD-302`, `AUD-303`, `AUD-306`, `AUD-307`), all pending world-data **Batches A–D** in [ACTIVE_WORLD_RESTORATION.md](file:///d:/SWRIPMUD/docs/audit/ACTIVE_WORLD_RESTORATION.md), and all **30 excluded E2E cases** in [manifest.py](file:///d:/SWRIPMUD/tests/e2e/manifest.py) MUST be re-audited and specified for fixing. Every finding gets a concrete `fix_spec`, an action strictly in `{Implement, Wire, Restore, Remove}`, an `effort` rating (`S` / `M` / `L`), and a target remediation wave in `COMPLETION_ROADMAP.md`. Where lore, stats, or balance values are not specified in existing data/code, the audit provides a concrete proposed default spec with `needs_design_confirm: true` rather than deferring.
3. **Full-Depth Runtime Probe (`shard-01-runtime-e2e`):** Build and boot an isolated WSL GCC ASan/UBSan server, run an interactive Python command/feature probe (`runtime_stub_probe.py`) exercising mortal and immortal (`Immtest`) commands, `help` coverage, OLC editors, crafting, shops/repairs, boards, clans, quests, arena/bounty/trivia, space/transit, and Telnet/MCCP/GMCP/MSSP, **and** audit all 30 excluded E2E cases in [manifest.py](file:///d:/SWRIPMUD/tests/e2e/manifest.py) for re-adoption.

### Why Deep Structural + Runtime Auditing Is Required
- Literal keyword scans (`TODO`/`FIXME`/`#if 0`/`not implemented`) return only **33 hits** across `src/`.
- A broader structural probe returns **341 subtle stub/gate/fallback hits**, alongside half-finished refactors noted in [README.md](file:///d:/SWRIPMUD/README.md) (custom schema-based OLC, `descriptor->game` cleanup, `newspace`, `wilderness`, `GameContext`, `craft.c` cutover), an empty [boards.txt](file:///d:/SWRIPMUD/boards/boards.txt), **30 excluded E2E cases** in [manifest.py](file:///d:/SWRIPMUD/tests/e2e/manifest.py), and pending Batches A–D in [ACTIVE_WORLD_RESTORATION.md](file:///d:/SWRIPMUD/docs/audit/ACTIVE_WORLD_RESTORATION.md).

---

## Audit Taxonomy: 10 Detection Classes

Every shard worker hunts all **10 detection classes**, not just comment markers:

| Class ID | Name | Concrete Signals & Examples |
| :--- | :--- | :--- |
| `EMPTY-NOOP` | Empty / Trivial No-Op | Empty bodies `{}`, immediate `return;` / `return FALSE;` / `return rNONE;` / `return 0;`, `#if 0` blocks ([act_wiz.c](file:///d:/SWRIPMUD/src/act_wiz.c#L1879), [update.c](file:///d:/SWRIPMUD/src/update.c#L2631), [mud.h](file:///d:/SWRIPMUD/src/mud.h#L6850)), dead `if (0)` branches |
| `EXPLICIT-STUB` | Explicit Stub Message | Runtime replies like `"not implemented"`, `"unavailable"`, `"disabled"`, `"under construction"`, `"coming soon"`, `"Huh?"` fallthroughs, or `bug("... not implemented")` |
| `PARTIAL-MIGRATION` | Half-Finished Refactor | New OLC ([olc.c](file:///d:/SWRIPMUD/src/olc.c)/[olc2.c](file:///d:/SWRIPMUD/src/olc2.c)) vs legacy [build.c](file:///d:/SWRIPMUD/src/build.c) parity gaps; [space2.c](file:///d:/SWRIPMUD/src/space2.c) vs [space.c](file:///d:/SWRIPMUD/src/space.c); [craft.c](file:///d:/SWRIPMUD/src/craft.c) vs legacy `make*` skills; `descriptor->game` flow; `BitSet` vs legacy bitmask remnants; `std::string` vs `char*` seams; `#REPAIRS` vs unified `SHOP_DATA` |
| `UNWIRED-ORPHAN` | Unwired / Orphaned Symbol | `do_*`, `spell_*`, `spec_*`, `mp*`, or OLC subcommands defined in `src/` but missing from [tables.c](file:///d:/SWRIPMUD/src/tables.c), [commands.dat](file:///d:/SWRIPMUD/system/commands.dat), [skills.dat](file:///d:/SWRIPMUD/system/skills.dat), or [interp.c](file:///d:/SWRIPMUD/src/interp.c) — or registered with an inert handler |
| `ENUM-SWITCH-GAP` | Unhandled Enum / Flag | Declared `ITEM_*`, `APPLY_*`, `WEAR_*`, `ROOM_*`, `EX_*`, `ACT_*`, `PLR_*`, `AFF_*`, `SHIP_*`, `TAR_*`, `SECT_*`, `CON_*`, or Telnet/GMCP options with no runtime reader, empty `case:` arm, or silent `default:` drop |
| `PERSIST-GAP` | Save / Load Asymmetry | Struct fields editable in OLC/commands or mutated in gameplay that are never serialized ([save.c](file:///d:/SWRIPMUD/src/save.c), [db.c](file:///d:/SWRIPMUD/src/db.c), [space.c](file:///d:/SWRIPMUD/src/space.c), [clans.c](file:///d:/SWRIPMUD/src/clans.c), [boards.c](file:///d:/SWRIPMUD/src/boards.c), [shops.c](file:///d:/SWRIPMUD/src/shops.c), [craft.c](file:///d:/SWRIPMUD/src/craft.c)), or loaded and never read |
| `FEATURE-GATE` | Gated / Formerly Deferred Surface | Features gated behind checks or prior Wave 4 decisions (`aquest request`, space flight/upgrades/bombing/market, dormant [magic.c](file:///d:/SWRIPMUD/src/magic.c) spells, wilderness flags, missing transit routes, Rebel shipyard `#1900`), now audited for full implementation or clean removal |
| `WORLD-DATA-STUB` | Data, Script & Help Stubs | `if rand(0)` disabled MUDProgs, `* Unavailable prototype:` commented resets, placeholder descriptions, empty manifests ([boards.txt](file:///d:/SWRIPMUD/boards/boards.txt)), unreferenced files (`XFSCoolony.are`, inactive `space/*`), missing [help.are](file:///d:/SWRIPMUD/area/help.are) topics for live commands |
| `TEST-GAP` | E2E & Gate Blind Spots | The 30 explicitly excluded cases in [manifest.py](file:///d:/SWRIPMUD/tests/e2e/manifest.py), stubbed/skipped assertions, or live subsystems lacking E2E coverage |
| `DOC-BUILD-DRIFT` | Doc & Build Drift | Stale `doc/*`, [README.md](file:///d:/SWRIPMUD/README.md), or [help.are](file:///d:/SWRIPMUD/area/help.are) promising retired features or omitting new ones (OLC, craft, GMCP, MCCP), plus [Makefile-win](file:///d:/SWRIPMUD/src/Makefile-win) / `bin/` gaps |

### Origin & Action Classification (Zero Deferrals)
- **Origin (`origin`)**:
  - `NEW` — Not previously tracked in `docs/audit/`
  - `PARTIAL-FIX` — Prior run guarded a crash or gated an error without completing the underlying feature
  - `REGRESSED` — Previously marked fixed/superseded in [REMEDIATION_LEDGER.md](file:///d:/SWRIPMUD/docs/audit/REMEDIATION_LEDGER.md), yet still stubbed or dangling
  - `PREVIOUSLY-DEFERRED` — One of the 10 `Deferred by decision` rows, Batches A–D in [ACTIVE_WORLD_RESTORATION.md](file:///d:/SWRIPMUD/docs/audit/ACTIVE_WORLD_RESTORATION.md), or 30 excluded tests in [manifest.py](file:///d:/SWRIPMUD/tests/e2e/manifest.py)
- **Action (`recommended_action`) — strictly one of four fixing actions (never `Defer`):**
  - `Implement` — Write the missing code/logic/handlers/tests
  - `Wire` — Connect an already-implemented handler/data asset into `tables.c`, `commands.dat`, `skills.dat`, `interp.c`, `area.lst`, `space.lst`, etc.
  - `Restore` — Repair and re-enable disabled world scripts, resets, prototypes, manifests, or excluded E2E cases
  - `Remove` — Cleanly delete genuinely obsolete dead code, `#if 0` blocks, orphan files, or superseded placeholders

---

## Swarm Topology & Execution Pipeline

```mermaid
flowchart TD
    P0["Phase 0: scanner-lead\nRun baseline static_scanners.py + build stub_audit_scanner.py\nEmit 5 machine-readable JSON lead inventories"]

    subgraph P1["Phase 1: 9 Parallel Disjoint Audit Shards (Read-Only on Code & Data)"]
        S1["shard-01-runtime-e2e\nWSL ASan/UBSan Live Probe + tests/ + Build"]
        S2["shard-02-core-db-save\nmud.h, db.c, save.c, tables.c, const.c, player.c, hashstr.c"]
        S3["shard-03-net-proto-comms\ncomm.c, act_comm.c, boards.c, interp.c, gmcp.c, comments.c, id.c, alias.*"]
        S4["shard-04-olc-craft-build\nolc.h, olc.c, olc2.c, build.c, craft.h, craft.c, craft_recipes.dat"]
        S5["shard-05-world-mprog-wiz\nact_wiz.c, handler.c, mud_prog.c, update.c, reset.c, mud_comm.c, grub.c, mapper.c"]
        S6["shard-06-combat-force-skills\nmagic.c, skills.c, fight.c, swskills.c, special.c, track.c, skills.dat, herbs.dat"]
        S7["shard-07-gameplay-econ-clans\nact_info.c, misc.c, clans.c, act_obj.c, act_move.c, shops.c, krearena.c, trivia.*, bounty.c, makeobjs.c, bet.h"]
        S8["shard-08-space-systems\nspace.c, space2.c, space2.h, templateparse.c, space/*, planets/*"]
        S9["shard-09-world-data-docs\narea/*, system/*, gods/*, player/*, doc/*, README.md"]
    end

    subgraph P2["Phase 2: 2 Parallel Adversarial Verifiers"]
        V1["verify-code\nChallenge Shards 02-07 + cross-module seams\n(OLC <-> DB <-> Save, Headers <-> Handlers)"]
        V2["verify-world-e2e\nChallenge Shards 01, 08, 09 + live probe\n& zero-deferral ledger cross-check"]
    end

    P3["Phase 3: Coordinator Synthesis\nDeduplicate STUB-001..NNN, validate JSONL anchors\nPublish Master Catalog & Completion Roadmap"]

    P0 --> P1
    S1 & S2 & S3 & S4 & S5 & S6 & S7 & S8 & S9 --> P2
    V1 & V2 --> P3
```

---

## Phase-by-Phase Execution Specification

### Phase 0 — Static Stub-Scanner Infrastructure (`scanner-lead`)

1. Run the existing baseline scanner suite and archive its output:
   ```powershell
   wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/static_scanners.py --repo /mnt/d/SWRIPMUD --mode post-remediation --check all --json-out /mnt/d/SWRIPMUD/docs/audit/stubs-e2e/scanners/baseline_static_scanners.json
   ```
   *(If `--json-out` is unsupported by `static_scanners.py`, redirect stdout to `docs/audit/stubs-e2e/scanners/baseline_static_scanners.json`.)*
2. Author read-only `docs/audit/stubs-e2e/scanners/stub_audit_scanner.py` (reusing parsing helpers from [static_scanners.py](file:///d:/SWRIPMUD/tests/e2e/static_scanners.py) where helpful) to scan 100% of `src/` and data files and emit **5 JSON lead files** under `docs/audit/stubs-e2e/scanners/`:
   - **`empty_and_short_functions.json`**: Extracts every function span across all 45 `.c` and 7 `.h` files; flags functions with `0` statements, trivial single-statement returns (`return;`, `return 0;`, `return FALSE;`, `return rNONE;`, `return NULL;`), single-message stub returns (`send_to_char(...)` + `return;`), `#if 0` / `if (0)` / `if (false)` blocks (excluding compiler format-check macros such as `mud_fmt_check`), and `TODO`/`FIXME`/`HACK`/`XXX`/`not implemented`/`unavailable`/`disabled`/`under construction`/`placeholder` literals.
   - **`enum_switch_and_flag_coverage.json`**: Extracts all enum members and `#define` flag constants (`ITEM_*`, `APPLY_*`, `WEAR_*`, `ROOM_*`, `EX_*`, `ACT_*`, `PLR_*`, `AFF_*`, `SHIP_*`, `TAR_*`, `SECT_*`, `CON_*`) from `src/*.h` and counts definition vs read vs write vs `case <ENUM>:` occurrences across `src/*.c`.
   - **`command_skill_help_matrix.json`**: 5-way join across:
     1. `DECLARE_DO_FUN` / `DECLARE_SPELL_FUN` / `DECLARE_SPEC_FUN` in [mud.h](file:///d:/SWRIPMUD/src/mud.h), [space2.h](file:///d:/SWRIPMUD/src/space2.h), [olc.h](file:///d:/SWRIPMUD/src/olc.h), [craft.h](file:///d:/SWRIPMUD/src/craft.h)
     2. Definitions in `src/*.c`
     3. Name/pointer mappings in [tables.c](file:///d:/SWRIPMUD/src/tables.c)
     4. Entries in [commands.dat](file:///d:/SWRIPMUD/system/commands.dat), [skills.dat](file:///d:/SWRIPMUD/system/skills.dat), [craft_recipes.dat](file:///d:/SWRIPMUD/system/craft_recipes.dat)
     5. Help topic keywords in [help.are](file:///d:/SWRIPMUD/area/help.are) (detecting live commands/skills missing help docs and help topics referencing removed/nonexistent commands)
   - **`struct_field_persistence_matrix.json`**: Parses core persisted structs (`char_data`, `pc_data`, `obj_data`, `obj_index_data`, `room_index_data`, `area_data`, `ship_data`, `planet_data`, `clan_data`, `shop_data`, `board_data`, `CraftRecipe`) and cross-checks reads/writes against serializers (`fwrite_*`/`fread_*`/`fold_area`/`save_*`/`load_*`) and [olc2.c](file:///d:/SWRIPMUD/src/olc2.c) schemas.
   - **`data_and_test_stub_scan.json`**: Scans `area/*` for `if rand(0)`, `* Unavailable prototype:`, empty/placeholder descriptions (`"None"`, `"TBD"`, `"TODO"`, empty `~`), and unreferenced files; scans `space/*`, `planets/*`, `clans/*`, `boards/*`, `system/*` for empty manifests (`$`), 0-byte files, and unreferenced assets; and parses [manifest.py](file:///d:/SWRIPMUD/tests/e2e/manifest.py) to extract all 30 explicitly excluded E2E cases with their exclusion reasons.

---

### Phase 1 — 9 Disjoint Parallel Audit Shards (`workspace:"inherit"`, read-only on production files)

Each worker owns a strictly disjoint file set and writes only its own report (`docs/audit/stubs-e2e/shards/0X-<name>.md`) and JSONL (`docs/audit/stubs-e2e/shards/0X-<name>.jsonl`), plus `runtime_stub_probe.py` / `runtime_stub_probe_results.json` for Shard 01.

| Worker | Exclusive Scope | Volume | Primary Unfinished-Code Focus | Output Files |
| :--- | :--- | :--- | :--- | :--- |
| **`shard-01-runtime-e2e`** | [Makefile](file:///d:/SWRIPMUD/src/Makefile), [Makefile-win](file:///d:/SWRIPMUD/src/Makefile-win), `bin/*`, `tests/e2e/*`, `tests/persistence/*`, **Live WSL ASan/UBSan server probe** | Build + 26 test files + live runtime | Stage & build out-of-tree under `/var/tmp/swrip-stub-audit-*` with ASan/UBSan; run full-depth `runtime_stub_probe.py` (mortal + `Immtest`) testing registered commands for stub/disabled/`Huh?` replies, OLC entity editors, `help` coverage, crafting, shops/repairs, boards, clans, quests, arena/bounty/trivia, space/transit, Telnet/MCCP/GMCP/MSSP; audit **all 30 excluded E2E cases** in [manifest.py](file:///d:/SWRIPMUD/tests/e2e/manifest.py) for re-adoption; audit `Makefile-win` & `bin/` | `shards/01-runtime-e2e.{md,jsonl}`, `scanners/runtime_stub_probe.py`, `scanners/runtime_stub_probe_results.json` |
| **`shard-02-core-db-save`** | [mud.h](file:///d:/SWRIPMUD/src/mud.h), [db.c](file:///d:/SWRIPMUD/src/db.c), [save.c](file:///d:/SWRIPMUD/src/save.c), [tables.c](file:///d:/SWRIPMUD/src/tables.c), [player.c](file:///d:/SWRIPMUD/src/player.c), [const.c](file:///d:/SWRIPMUD/src/const.c), [hashstr.c](file:///d:/SWRIPMUD/src/hashstr.c) | 7 files / 21,008 LOC | Re-audit `AUD-102` (wilderness flags/architecture) and `AUD-303` (`GameContext` & global encapsulation) for completion specs; struct fields in `mud.h` unpersisted in `save.c`/`db.c`; `tables.c` dead/commented slots; `const.c` sentinel/race/class/language gaps; `player.c` incomplete score/stat views | `shards/02-core-db-save.{md,jsonl}` |
| **`shard-03-net-proto-comms`** | [comm.c](file:///d:/SWRIPMUD/src/comm.c), [act_comm.c](file:///d:/SWRIPMUD/src/act_comm.c), [boards.c](file:///d:/SWRIPMUD/src/boards.c), [interp.c](file:///d:/SWRIPMUD/src/interp.c), [gmcp.c](file:///d:/SWRIPMUD/src/gmcp.c), [comments.c](file:///d:/SWRIPMUD/src/comments.c), [id.c](file:///d:/SWRIPMUD/src/id.c), [alias.c](file:///d:/SWRIPMUD/src/alias.c), [alias.h](file:///d:/SWRIPMUD/src/alias.h), [boards.txt](file:///d:/SWRIPMUD/boards/boards.txt) | 9 C/H files / 13,182 LOC + `boards/` | Incomplete `descriptor->game` / `game->descriptor` refactor; Telnet (`MCCP`, `GMCP`, `NAWS`, `TTYPE`, `SGA`, `MSSP`) stubbed suboptions; `gmcp.c` missing packages or partial JSON payloads; empty `boards.txt` & board/mail gaps; disabled channels (`act_comm.c`); `interp.c` OLC/alias intercepts; `comments.c`/`id.c` gaps | `shards/03-net-proto-comms.{md,jsonl}` |
| **`shard-04-olc-craft-build`** | [build.c](file:///d:/SWRIPMUD/src/build.c), [olc2.c](file:///d:/SWRIPMUD/src/olc2.c), [craft.c](file:///d:/SWRIPMUD/src/craft.c), [olc.c](file:///d:/SWRIPMUD/src/olc.c), [olc.h](file:///d:/SWRIPMUD/src/olc.h), [craft.h](file:///d:/SWRIPMUD/src/craft.h), [craft_recipes.dat](file:///d:/SWRIPMUD/system/craft_recipes.dat) | 6 C/H files / 24,056 LOC + recipes | **Primary WIP Hotspot:** Map complete OLC entity coverage (rooms, objects, mobs, shops, craft recipes — document missing OLC editors: areas, resets, mudprogs, clans, planets, ships, skills, commands, help); diff every `olc2.c` schema field against `build.c` (`rset`/`oset`/`mset`/`aset`/`sset`) and `db.c`/`fold_area`; audit `craft.c` partial features, recipe schema fields, and legacy `make*` seams | `shards/04-olc-craft-build.{md,jsonl}` |
| **`shard-05-world-mprog-wiz`** | [act_wiz.c](file:///d:/SWRIPMUD/src/act_wiz.c), [handler.c](file:///d:/SWRIPMUD/src/handler.c), [mud_prog.c](file:///d:/SWRIPMUD/src/mud_prog.c), [update.c](file:///d:/SWRIPMUD/src/update.c), [reset.c](file:///d:/SWRIPMUD/src/reset.c), [mud_comm.c](file:///d:/SWRIPMUD/src/mud_comm.c), [grub.c](file:///d:/SWRIPMUD/src/grub.c), [mapper.c](file:///d:/SWRIPMUD/src/mapper.c) | 8 C/H files / 22,307 LOC | `handler.c` unhandled `APPLY_*` (`APPLY_PALM`, etc.) & affect/equip gaps; `#if 0` blocks (`act_wiz.c:1879`, `update.c:2631`); `mud_prog.c` unimplemented `ifcheck`s/triggers & `mud_comm.c` mp-command stubs; `reset.c` unhandled reset types; `act_wiz.c` stub/half-finished staff commands; `grub.c` incomplete queries; `mapper.c` (`PLR_AUTOMAP` / `draw_map`) completeness | `shards/05-world-mprog-wiz.{md,jsonl}` |
| **`shard-06-combat-force-skills`** | [magic.c](file:///d:/SWRIPMUD/src/magic.c), [skills.c](file:///d:/SWRIPMUD/src/skills.c), [fight.c](file:///d:/SWRIPMUD/src/fight.c), [swskills.c](file:///d:/SWRIPMUD/src/swskills.c), [special.c](file:///d:/SWRIPMUD/src/special.c), [track.c](file:///d:/SWRIPMUD/src/track.c), [skills.dat](file:///d:/SWRIPMUD/system/skills.dat), [herbs.dat](file:///d:/SWRIPMUD/system/herbs.dat) | 6 C/H files / 16,509 LOC + 2 dat files | Re-audit `AUD-302` (dormant/stubbed `magic.c` `spell_*` entries & `skills.dat`/`tables.c` orphans) to specify `Implement`/`Wire` vs `Remove` per spell/skill; `skills.c` & `swskills.c` no-op/gated skills & inert `skills.dat` legacy `make*` rows; `fight.c` unhandled weapon/damage/stun paths; `special.c` stubs; `track.c` & `herbs.dat` wiring | `shards/06-combat-force-skills.{md,jsonl}` |
| **`shard-07-gameplay-econ-clans`** | [act_info.c](file:///d:/SWRIPMUD/src/act_info.c), [misc.c](file:///d:/SWRIPMUD/src/misc.c), [clans.c](file:///d:/SWRIPMUD/src/clans.c), [act_obj.c](file:///d:/SWRIPMUD/src/act_obj.c), [act_move.c](file:///d:/SWRIPMUD/src/act_move.c), [shops.c](file:///d:/SWRIPMUD/src/shops.c), [krearena.c](file:///d:/SWRIPMUD/src/krearena.c), [trivia.c](file:///d:/SWRIPMUD/src/trivia.c), [trivia.h](file:///d:/SWRIPMUD/src/trivia.h), [bounty.c](file:///d:/SWRIPMUD/src/bounty.c), [makeobjs.c](file:///d:/SWRIPMUD/src/makeobjs.c), [bet.h](file:///d:/SWRIPMUD/src/bet.h), `clans/*` | 12 C/H files / 21,448 LOC + `clans/` | Re-audit `AUD-220` (`aquest request` disabled quest system in `misc.c`) plus auction/gambling/bank/clone stubs; unhandled `ITEM_*` types in `act_obj.c`; `act_move.c` vehicle/portal/wilderness stubs; `act_info.c` incomplete config/display toggles; `shops.c` repair/vendor gaps; `clans.c` senate/council/tax stubs; arena/bounty/trivia gaps | `shards/07-gameplay-econ-clans.{md,jsonl}` |
| **`shard-08-space-systems`** | [space.c](file:///d:/SWRIPMUD/src/space.c), [space2.c](file:///d:/SWRIPMUD/src/space2.c), [space2.h](file:///d:/SWRIPMUD/src/space2.h), [templateparse.c](file:///d:/SWRIPMUD/src/templateparse.c), `space/*`, `planets/*` | 4 C/H files / 15,803 LOC + 628 data files | Deep audit of `newspace` (`space2.c`/`space2.h`) vs legacy `space.c` seams; re-audit `AUD-178`, `AUD-217`, `AUD-306`, `AUD-307` for fixing (`fly`, `bomb`, `upgradeship`, `degradeship`, `cargo search`, `land`, missing turbocar `226` & 5 Serin bus routes, Rebel shipyard `#1900` launch record); `templateparse.c` unhandled keys; active vs inactive `space/*` and `planets/*` | `shards/08-space-systems.{md,jsonl}` |
| **`shard-09-world-data-docs`** | `area/*`, remaining `system/*`, `gods/*`, `player/*`, `doc/*`, [README.md](file:///d:/SWRIPMUD/README.md) | 43 areas + 15 sys + 32 docs | Re-audit `AUD-092`, `AUD-246`, and **Batches A–D** in `ACTIVE_WORLD_RESTORATION.md` with concrete proposed restoration/removal specs (`needs_design_confirm: true` where lore/balance is unpinned); scan for any *additional* `if rand(0)` scripts, commented resets, placeholder descriptions, or unreachable rooms; full [help.are](file:///d:/SWRIPMUD/area/help.are) vs `commands.dat`/`skills.dat` parity audit; `doc/*` & `README.md` drift | `shards/09-world-data-docs.{md,jsonl}` |

#### Coverage Accounting Proof
- `src/*.c`: `7 + 8 + 4 + 8 + 6 + 10 + 3` (**45/45** compiled `.c` files across Shards 02–08, zero overlaps)
- `src/*.h`: `mud.h` (S2) + `alias.h` (S3) + `olc.h, craft.h` (S4) + `bet.h, trivia.h` (S7) + `space2.h` (S8) = **7/7** headers (zero overlaps)
- Build files: `Makefile`, `Makefile-win` (S1) = **2/2** -> **`54/54` files in `src/`**
- Non-source directories: `tests/`, `bin/` (S1); `boards/` (S3); `system/craft_recipes.dat` (S4); `system/skills.dat`, `system/herbs.dat` (S6); `clans/` (S7); `space/`, `planets/` (S8); `area/`, remaining `system/`, `gods/`, `player/`, `doc/`, `README.md` (S9) = **100% of workspace**

---

### Phase 2 — Adversarial Cross-Verification (2 Parallel Verifiers)

After all 9 Phase 1 shards finish, two independent verifiers challenge every claim before synthesis:

1. **`verify-code`** -> writes `docs/audit/stubs-e2e/shards/10a-verify-code.md`:
   - Re-reads exact `file:line` ranges for every `NEW`, `PARTIAL-FIX`, `REGRESSED`, and `PREVIOUSLY-DEFERRED` finding in Shards 02–07.
   - Rejects false positives (e.g., intentional C++ format-checking idioms like `if (false) mud_fmt_check(...)`, intentional virtual/interface defaults).
   - Actively audits **cross-shard seams** that single-file shards can miss:
     - `olc2.c` (S4) ↔ `db.c`/`save.c` (S2): fields editable in OLC that are never persisted or loaded
     - `mud.h` enums (S2) ↔ `handler.c` (S5) / `act_obj.c` (S7) / `magic.c` (S6): flags defined and parsed in `tables.c`/`db.c` with no gameplay effect
     - `interp.c`/`comm.c` (S3) ↔ `olc.c` (S4) / `act_wiz.c` (S5): command interception and state transitions
2. **`verify-world-e2e`** -> writes `docs/audit/stubs-e2e/shards/10b-verify-world-e2e.md`:
   - Cross-checks `shard-01-runtime-e2e` live probe results against Shards 08 and 09.
   - Enforces the **zero-deferral rule** across all 10 `Deferred by decision` rows in [REMEDIATION_LEDGER.md](file:///d:/SWRIPMUD/docs/audit/REMEDIATION_LEDGER.md), Batches A–D in [ACTIVE_WORLD_RESTORATION.md](file:///d:/SWRIPMUD/docs/audit/ACTIVE_WORLD_RESTORATION.md), and all 30 excluded cases in [manifest.py](file:///d:/SWRIPMUD/tests/e2e/manifest.py).
   - Validates that every `runtime_stub_probe.py` finding is genuinely reproducible and not a fixture/timing artifact.

---

### Phase 3 — Synthesis & Final Deliverables (`docs/audit/stubs-e2e/`)

The coordinator deduplicates all verified findings into canonical IDs (`STUB-001`..`STUB-NNN`) and publishes four deliverables under `docs/audit/stubs-e2e/`:

1. **`docs/audit/stubs-e2e/README.md`** — Executive dashboard with verified counts by detection class (`EMPTY-NOOP`..`DOC-BUILD-DRIFT`), impact (`High`/`Medium`/`Low`), origin (`NEW`/`PARTIAL-FIX`/`REGRESSED`/`PREVIOUSLY-DEFERRED`), action (`Implement`/`Wire`/`Restore`/`Remove`), subsystem heatmap, and top quick-win vs design-confirm highlights.
2. **`docs/audit/stubs-e2e/STUB_FINDINGS.jsonl`** — Strict UTF-8 JSONL (one verified finding per line) with mandatory schema:
   ```json
   {
     "id": "STUB-001",
     "title": "Short imperative summary",
     "stub_class": "PARTIAL-MIGRATION",
     "origin": "NEW",
     "impact": "High",
     "verification": "Confirmed-Runtime | Confirmed-Static | Confirmed-Scanner",
     "subsystem": "OLC Engine & Building",
     "files": ["src/olc2.c", "src/db.c"],
     "lines": [1234, 5678],
     "symbols": ["olc_room_ops"],
     "prior_audit_ref": null,
     "observed_behavior": "Exact current behavior or runtime output",
     "why_unfinished": "Evidence showing what is missing or half-migrated",
     "recommended_action": "Implement | Wire | Restore | Remove",
     "fix_spec": "Concrete implementation, wiring, restoration, or removal specification",
     "target_wave": "Wave S1",
     "effort": "M",
     "needs_design_confirm": true
   }
   ```
3. **`docs/audit/stubs-e2e/MASTER_STUB_CATALOG.md`** — Complete human-readable specification of `STUB-001`..`STUB-NNN` grouped by subsystem, with clickable `file://` line links, reproduction commands (where runtime-verified), and explicit `fix_spec` entries (zero deferrals).
4. **`docs/audit/stubs-e2e/COMPLETION_ROADMAP.md`** — Dependency-ordered remediation waves with disjoint parallel file-ownership shards ready for a follow-up fix swarm, plus a **Design Confirmations Needed** table listing every `needs_design_confirm: true` item with its concrete proposed default spec (so every item is scheduled for action, none deferred).

---

## Standardized Worker Brief Contract

Every Phase 1 worker brief enforces:
1. **Read Phase 0 Scanner Outputs First**: Filter `docs/audit/stubs-e2e/scanners/*.json` to your assigned files, then perform a **full sequential read** of every assigned file end-to-end (do not stop at scanner hits).
2. **Evidence-First Citations**: Every finding must cite exact `file:line`, symbol name, and a brief quoted snippet or live command output. Zero speculation.
3. **Zero-Deferral Ledger Cross-Check**: Check [REMEDIATION_LEDGER.md](file:///d:/SWRIPMUD/docs/audit/REMEDIATION_LEDGER.md) and [ACTIVE_WORLD_RESTORATION.md](file:///d:/SWRIPMUD/docs/audit/ACTIVE_WORLD_RESTORATION.md) to classify `origin` accurately (`NEW`, `PARTIAL-FIX`, `REGRESSED`, `PREVIOUSLY-DEFERRED`), and assign an explicit fixing action (`Implement`, `Wire`, `Restore`, or `Remove`) + `fix_spec` to **every** item (never `Defer`).
4. **Strict Write Boundary**: Only write your own `shards/0X-*.{md,jsonl}` (plus `scanners/runtime_stub_probe.py` / `runtime_stub_probe_results.json` for Shard 01). Never modify production files.
5. **Explicit Coverage Receipt**: End each shard report with a `Files Audited` checklist confirming every assigned file was inspected end-to-end (with line counts).

---

## Verification Plan (Coordinator Closing Gates)

Before closing the audit swarm, the coordinator runs four automated gates:

1. **Workspace Integrity Check (Zero Production Touches):**
   ```powershell
   git status --short
   ```
   Expected: Zero modified tracked files (`src/`, `area/`, `system/`, `space/`, `planets/`, `clans/`, `boards/`, `tests/`, `doc/` all untouched); only new audit files under `docs/audit/stubs-e2e/`.
2. **100% Coverage Accounting Check:**
   Verify all `54/54` files in `src/` and all data/doc/test directories appear in the `Files Audited` receipts of Shards 01–09 with zero omissions and zero duplicate primary owners.
3. **JSONL Schema, Anchor & Zero-Deferral Integrity Check:**
   Run a Python validator over `docs/audit/stubs-e2e/STUB_FINDINGS.jsonl` confirming:
   - Valid UTF-8 JSON on every line, unique monotonic `STUB-001`..`STUB-NNN` IDs
   - Equal-length `files[]` and `lines[]` arrays, every path exists on disk, every line number within `[1, file_line_count]`
   - Zero `Defer` / `Leave Gated` actions (`recommended_action` strictly in `{"Implement", "Wire", "Restore", "Remove"}`) and non-empty `fix_spec` on every row
   - Every `README.md` metric count matches `STUB_FINDINGS.jsonl` exactly
4. **Runtime Probe Cleanliness Check:**
   Confirm `shard-01-runtime-e2e` ran strictly out-of-tree in `/var/tmp/swrip-stub-audit-*` with clean server shutdown, zero ASan/UBSan/LSan errors on the baseline build, and reproducible JSON output saved to `docs/audit/stubs-e2e/scanners/runtime_stub_probe_results.json`.
