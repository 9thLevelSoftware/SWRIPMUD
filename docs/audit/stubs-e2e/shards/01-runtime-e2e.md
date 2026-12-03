# Shard 01 Audit — Live Runtime Probe, E2E Suite, Persistence Tests & Build Toolchain

**Status**: Complete | **Findings**: `50` (`0` Deferrals) | **Out-of-Tree Build**: `/var/tmp/swrip-stub-audit-runtime` (`GCC ASan+UBSan+MCCP`, 45 `.c` files, 0 errors, 222 warnings)

## 1. Summary Counts

- **By Origin**: {'NEW': 16, 'PARTIAL-FIX': 1, 'PREVIOUSLY-DEFERRED': 33}
- **By Stub Class**: {'DOC-BUILD-DRIFT': 4, 'EMPTY-NOOP': 1, 'EXPLICIT-STUB': 1, 'FEATURE-GATE': 3, 'PARTIAL-MIGRATION': 3, 'TEST-GAP': 35, 'UNWIRED-ORPHAN': 2, 'WORLD-DATA-STUB': 1}
- **By Recommended Action**: {'Implement': 8, 'Remove': 2, 'Restore': 29, 'Wire': 11}
- **By Impact**: {'High': 21, 'Low': 9, 'Medium': 20}
- **Design Confirm Needed**: `4`

## 2. Live Out-of-Tree ASan/UBSan Runtime Probe Summary

- **Artifact**: [`runtime_stub_probe.py`](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/scanners/runtime_stub_probe.py) &rarr; [`runtime_stub_probe_results.json`](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/scanners/runtime_stub_probe_results.json)
- **Boot & Teardown**: Booted `40` areas in `0.201s` (`0` boot bugs, `0` `ASSIGN_GSN` failures); clean exit (`exit_code=0`, `clean_exit=True`, `sanitizer_clean=True`, `0` ASan / `0` UBSan / `[]` LSan leaks, `0` runtime `[*****] BUG:` lines).
- **Telnet / MCCP2 / MSSP / GMCP**: SGA/EOR/GMCP/MSSP/COMPRESS2/TTYPE/NAWS all negotiated; `MCCP2` activated (`1`x) and deactivated (`1`x); `MSSP` reported `PORT=20910` (matches ephemeral port), `AREAS=40`, `ROOMS=3539`, `SKILLS=230`. GMCP emitted `7` events across `['Char.Stats', 'Char.Status', 'Char.Vitals', 'Core.Ping', 'Room.Info']` with `0` invalid JSON packets, while subscribed `['Comm', 'Ship', 'Group', 'IRE.Misc']` remained unemitted.
- **Help Coverage**: Tested `534` unique commands (`142` missing help via `No help on '...' found.`) and `229` unique skills (`57` missing help); server `nohelps` reported `{'commands': 137, 'skills': 57, 'areas': 36}` missing help targets and triggered `~1.88s` server lag.
- **Command Sweep (`system/commands.dat`, `534` rows)**: Immortal probed `427` ({'domain_output': 323, 'huh': 38, 'skipped_auth_tool': 2, 'skipped_combat': 3, 'skipped_config_toggle': 4, 'skipped_destructive_admin': 2, 'skipped_destructive_combat': 1, 'skipped_destructive_player': 8, 'skipped_destructive_room': 1, 'skipped_destructive_space': 1, 'skipped_destructive_world': 1, 'skipped_disk_mutation': 6, 'skipped_interactive_auth': 1, 'skipped_modal_control': 2, 'skipped_modal_craft': 1, 'skipped_modal_editor': 6, 'skipped_modal_olc': 16, 'skipped_movement': 19, 'skipped_player_state': 1, 'skipped_position_change': 3, 'skipped_prefix_trap': 6, 'skipped_protocol_toggle': 1, 'skipped_server_lifecycle': 2, 'skipped_server_state': 1, 'skipped_session_lifecycle': 5, 'skipped_state_toggle': 4, 'skipped_world_mutation': 4, 'skipped_world_redirect': 6, 'usage_or_syntax': 66}); Mortal probed `259` ({'domain_output': 211, 'huh': 38, 'silent_noop': 4, 'skipped_combat': 3, 'skipped_config_toggle': 4, 'skipped_disk_mutation': 1, 'skipped_interactive_auth': 1, 'skipped_modal_control': 1, 'skipped_modal_craft': 1, 'skipped_modal_editor': 5, 'skipped_movement': 17, 'skipped_position_change': 3, 'skipped_prefix_trap': 2, 'skipped_protocol_toggle': 1, 'skipped_session_lifecycle': 2, 'skipped_state_toggle': 1, 'usage_or_syntax': 6}). Notable stubs/gaps: silent no-ops `['mpslay', 'music', 'newbieasst', 'quest']` (mortal) / `[]` (immortal); `38` `Huh?` replies on registered commands (`mp*`, legacy clan commands, `name`, `roster`).
- **OLC & Subsystems**: `olc`, `redit2`, `oedit`, `medit`, `cfedit`, `shopset`, `sedit`, `cedit`, `mpedit`, `opedit`, `rpedit`, `rreset`, `reset`, `craft` (enter/list/cancel), shops (`#10321`), and repair (`#7312`) responded cleanly; `aedit` (`Huh?`) and `olc area/clan/ship/planet/skill/board` (`Unknown OLC command.`) are missing; bare `hedit` enters the write buffer with no usage prompt; `aquest request` reports `'Quest requests are currently disabled.'` (`AUD-220`); `boards`/`note list`/`mail list` report zero shipped boards (`boards/boards.txt` empty); `rebel_yard_1900_ordership` reports unavailable launch path; `fly`/`bomb`/`upgradeship`/`degradeship` return `Huh?`; `goto 226` returns `No such location.`; `feel 'nonexistent'` returns `'We didn't create that yet...'`.

## 3. E2E Harness, Static Scanners, Persistence & Build Audit

- **Harness Self-Check**: `tests.e2e.test_gate` (`8` unit tests) passed (`OK`); `tests/e2e/static_scanners.py --mode post-remediation --check all` passed all 5 checks, revealing 6 masking/exclusion blind spots (`S01-013`..`S01-018`).
- **Build & Supervisor (`src/Makefile`, `src/Makefile-win`, `bin/startup`)**: Out-of-tree WSL build cleanly reproduces (`222` compiler warnings); `src/Makefile` lacks `-Werror` and `make test`; `src/Makefile-win` is a retired 6-line shim (`AUD-235`); `bin/startup` lacks default `ASAN_OPTIONS`/`LSAN_OPTIONS` for sanitizer builds.
- **Persistence Suite (`tests/persistence/*`)**: 4 standalone crash/recovery scripts exist (`bounty_recovery_test.py`, `clan_roster_test.py`, `clone_save_test.py`, `home_recovery_test.py`), none wired into `run_e2e.py` or `make test`, plus `home_bounty_support.py` keeps temp `/var/tmp` dirs (`keep_workspaces=True`) and `bounty_fault.c` hardcodes `../system/` & `../player/` paths.
- **Doc / Test Count Drift**: `TEST_READY.md` and all 6 `tests/e2e/tiers/*.py` headers advertise `230` active tests vs `200` in `manifest.EXPECTED_CASES` + `30` in `manifest.EXCLUDED_CASES`, and `TEST_READY.md:61` mislabels auction clock tests (`T1-F15-02`/`T2-F15-04`) as Shop Daytime Tests.

## 4. All 30 Excluded E2E Cases Audited (`tests/e2e/manifest.py:206-237`)

| Finding ID | Case ID | Line | Feature | Action | Prior Ref / Reason Summary |
|---|---|---|---|---|---|
| `S01-021` | `T1-F04-03` | `manifest.py:207` | `F04` | `Remove` | Originally tied to a retired checked-in player account removed before open-source release. |
| `S01-022` | `T1-F08-02` | `manifest.py:208` | `F08` | `Restore` | Synthetic Version-1 #OBJECT pfile generator was never added to tier1_f01_09.py. |
| `S01-023` | `T1-F15-02` | `manifest.py:209` | `F15` | `Restore` | Harness lacks a deterministic in-game clock override or LD_PRELOAD time() hook for fresh_server tests. |
| `S01-024` | `T2-F01-02` | `manifest.py:210` | `F01` | `Restore` | Deferred during baseline audit while ASan/LSan descriptor leaks were still open. |
| `S01-025` | `T2-F01-04` | `manifest.py:211` | `F01` | `Restore` | Deferred prior to allocator hardening; never re-adopted after REMEDIATION_LEDGER Wave 4 completion. |
| `S01-026` | `T2-F04-03` | `manifest.py:212` | `F04` | `Restore` | Deferred before nanny/socket input sanitization fixes; omitted after Wave 4 closure. |
| `S01-027` | `T2-F04-04` | `manifest.py:213` | `F04` | `Restore` | Deferred during Wave 1/4 auth remediation and never moved back to EXPECTED_CASES. |
| `S01-028` | `T2-F04-05` | `manifest.py:214` | `F04` | `Restore` | Deferred pending socket read_from_descriptor hardening; remains unverified at runtime. |
| `S01-029` | `T2-F05-01` | `manifest.py:215` | `F05` | `Restore` | Deferred due to unfixed Telnet subnegotiation FSM bugs now marked fixed in REMEDIATION_LEDGER. |
| `S01-030` | `T2-F06-03` | `manifest.py:216` | `F06` | `Restore` | Commented out at baseline because shared_server crashed before F06 TelnetState fixes landed. |
| `S01-031` | `T2-F06-04` | `manifest.py:217` | `F06` | `Restore` | Left excluded after F06 GMCP fixes were verified; ordinary GMCP negotiation remains without adversarial regression gate. |
| `S01-032` | `T2-F11-02` | `manifest.py:218` | `F11` | `Restore` | Deferred before OLC2 pointer/bounds fixes; missing regression guard. |
| `S01-033` | `T2-F11-03` | `manifest.py:219` | `F11` | `Restore` | Deferred alongside OLC remediation; concurrent editor locking and buffer limits lack negative testing. |
| `S01-034` | `T2-F12-01` | `manifest.py:220` | `F12` | `Restore` | Deferred prior to Wave 2/4 crafting UAF and index fixes. |
| `S01-035` | `T2-F12-04` | `manifest.py:221` | `F12` | `Restore` | Deferred before craft.c template/formula bounds hardening. |
| `S01-036` | `T2-F14-01` | `manifest.py:222` | `F14` | `Restore` | Deferred before mud_prog.c recursion-depth and if-stack fixes. |
| `S01-037` | `T2-F14-03` | `manifest.py:223` | `F14` | `Restore` | Deferred before trust/force validation hardening. |
| `S01-038` | `T2-F14-04` | `manifest.py:224` | `F14` | `Restore` | Deferred prior to path-traversal sanitization in OLC/admin commands. |
| `S01-039` | `T2-F14-05` | `manifest.py:225` | `F14` | `Restore` | Deferred prior to supermob/MUDProg input validation fixes. |
| `S01-040` | `T2-F15-04` | `manifest.py:226` | `F15` | `Restore` | Same daytime clock dependency as T1-F15-02 (plus TEST_READY.md:61 mislabels both as Shop Daytime Tests). |
| `S01-041` | `T2-F15-06` | `manifest.py:227` | `F15` | `Restore` | Deferred during Wave 2/4 economy/clan remediation and omitted from EXPECTED_CASES. |
| `S01-042` | `T2-F16-01` | `manifest.py:228` | `F16` | `Restore` | Deferred prior to Wave 4 comm/board sanitization fixes. |
| `S01-043` | `T2-F16-02` | `manifest.py:229` | `F16` | `Restore` | Deferred before alias.c recursion and MAX_INPUT_LENGTH fixes; ordinary alias test does not cover recursive loops. |
| `S01-044` | `T2-F16-04` | `manifest.py:230` | `F16` | `Restore` | Deferred prior to krearena.c / bet parsing bounds hardening. |
| `S01-045` | `T2-F16-05` | `manifest.py:231` | `F16` | `Restore` | Deferred prior to trivia.c bounds and authorization hardening. |
| `S01-046` | `T2-F17-02` | `manifest.py:232` | `F17` | `Restore` | Deferred before space cargo/credit overflow fixes. |
| `S01-047` | `T2-F17-06` | `manifest.py:233` | `F17` | `Restore` | Deferred before space2.c ship restore & hull ownership hardening. |
| `S01-048` | `T2-F18-03` | `manifest.py:234` | `F18` | `Restore` | Excluded because SwripProcess tracks foreground children rather than detached background supervisor PIDs. |
| `S01-049` | `T3-13` | `manifest.py:235` | `T3-13` | `Restore` | Deferred pending F13/F14 reset + MUDProg entity-extraction safety fixes. |
| `S01-050` | `T4-09` | `manifest.py:236` | `T4-09` | `Restore` | Deferred during baseline security remediation; full combined adversarial stress scenario remains un-restored. |

## 5. Findings Index (Runtime Probe, Build, Persistence, Scanners & Docs)

| ID | Class | Origin | Impact | Action | Title |
|---|---|---|---|---|---|
| `S01-001` | `EMPTY-NOOP` | `NEW` | `Medium` | `Wire` | Silent-noop registered commands detected at runtime and ignored by static scanners |
| `S01-002` | `UNWIRED-ORPHAN` | `NEW` | `Medium` | `Wire` | 38 registered commands return 'Huh?' at runtime (29 mp*, 8 legacy clan, name) and `members <clan>` is empty |
| `S01-003` | `DOC-BUILD-DRIFT` | `NEW` | `Low` | `Implement` | Server `nohelps` reports large missing help gap and `help` fuzzy fallback masks missing topics |
| `S01-004` | `PARTIAL-MIGRATION` | `NEW` | `Medium` | `Implement` | OLC entity coverage incomplete (`olc area/clan/ship/planet/skill/board` unsupported; `hedit` bare opens raw write buffer) |
| `S01-005` | `FEATURE-GATE` | `PREVIOUSLY-DEFERRED` | `High` | `Implement` | `T1-F15-03` masks disabled `aquest request` (`AUD-220`) by manually setting 500 questpoints |
| `S01-006` | `WORLD-DATA-STUB` | `NEW` | `Medium` | `Wire` | `T1-F16-03` masks empty shipped `boards/boards.txt` by dynamically calling `makeboard e2ebrd.brd` |
| `S01-007` | `PARTIAL-MIGRATION` | `PREVIOUSLY-DEFERRED` | `High` | `Wire` | `T1-F17-06` passes trivially on 'Huh?' for `fly`/`bomb`/`upgradeship`/`degradeship` and `T2-F17-01` skips Rebel yard #1900 & transit #226 |
| `S01-008` | `EXPLICIT-STUB` | `NEW` | `Low` | `Implement` | Runtime GMCP probe observes `Core/Char/Room` only; `Comm/Ship/Group/IRE.Misc` unemitted & `feel` unknown falls back to 'We didn't create that yet...' |
| `S01-009` | `DOC-BUILD-DRIFT` | `NEW` | `Medium` | `Wire` | `src/Makefile` tolerates 222 compiler warnings (incl. `act_move.c` misleading-indentation) and lacks a `test` target |
| `S01-010` | `FEATURE-GATE` | `PARTIAL-FIX` | `Low` | `Remove` | `src/Makefile-win` remains a retired 6-line abort/passthrough shim referenced by stale docs |
| `S01-011` | `PARTIAL-MIGRATION` | `NEW` | `Low` | `Wire` | `bin/startup` executes ASan/UBSan-instrumented `swrip` without configuring `ASAN_OPTIONS`/`LSAN_OPTIONS` |
| `S01-012` | `UNWIRED-ORPHAN` | `NEW` | `High` | `Wire` | `tests/persistence/*` recovery suite (bounty fault, home, clan roster, clone save) is unwired from E2E gate and leaks staged `/var/tmp` dirs |
| `S01-013` | `TEST-GAP` | `NEW` | `High` | `Implement` | `static_scanners.py` `live_not_implemented_stubs` misses disabled/unavailable/trivial-return and `#if 0` stubs |
| `S01-014` | `TEST-GAP` | `NEW` | `Medium` | `Wire` | `static_scanners.py` excludes orphaned `do_*`/`spell_*` counts (3/7/51) from `post-remediation` `violation_count` |
| `S01-015` | `FEATURE-GATE` | `NEW` | `Low` | `Implement` | `static_scanners.py` silently skips `disabled` recipes in `system/craft_recipes.dat` |
| `S01-016` | `TEST-GAP` | `NEW` | `Low` | `Wire` | `static_scanners.py` tolerates 204 `nonmutating_do_const_call_sites` in `const_and_format_audit` |
| `S01-017` | `TEST-GAP` | `NEW` | `Low` | `Implement` | `static_scanners.py` `save_senate`/`load_senate` stub check only inspects empty braces |
| `S01-018` | `TEST-GAP` | `PREVIOUSLY-DEFERRED` | `Medium` | `Wire` | `static_scanners.py` ignores unreferenced broken area/ship VNUMs (`XFSCoolony.are`, 350 ship VNUMs, `tz32462.ship`) in `post-remediation` gate |
| `S01-019` | `DOC-BUILD-DRIFT` | `NEW` | `Low` | `Wire` | `TEST_READY.md` drifts from `manifest.py` (claims 230 active cases vs 200 and mislabels `T1-F15-02`/`T2-F15-04` as Shop Daytime Tests) |
| `S01-020` | `DOC-BUILD-DRIFT` | `NEW` | `Low` | `Implement` | All 6 `tests/e2e/tiers/tier*.py` module docstrings state stale pre-exclusion test counts (`230` total) and `tier3_pairwise.py:1` has UTF-8 mojibake |

## Files Audited

Total assigned files audited: **29 files / 19,950 LOC** + out-of-tree WSL GCC ASan/UBSan live runtime probe.

- [x] [`src/Makefile`](file:///d:/SWRIPMUD/src/Makefile) (38 lines)
- [x] [`src/Makefile-win`](file:///d:/SWRIPMUD/src/Makefile-win) (6 lines)
- [x] [`bin/startup`](file:///d:/SWRIPMUD/bin/startup) (200 lines)
- [x] [`tests/e2e/README.md`](file:///d:/SWRIPMUD/tests/e2e/README.md) (40 lines)
- [x] [`tests/e2e/__init__.py`](file:///d:/SWRIPMUD/tests/e2e/__init__.py) (55 lines)
- [x] [`tests/e2e/framework.py`](file:///d:/SWRIPMUD/tests/e2e/framework.py) (576 lines)
- [x] [`tests/e2e/harlef_courier.py`](file:///d:/SWRIPMUD/tests/e2e/harlef_courier.py) (193 lines)
- [x] [`tests/e2e/manifest.py`](file:///d:/SWRIPMUD/tests/e2e/manifest.py) (269 lines)
- [x] [`tests/e2e/officers_lounge.py`](file:///d:/SWRIPMUD/tests/e2e/officers_lounge.py) (53 lines)
- [x] [`tests/e2e/run_e2e.py`](file:///d:/SWRIPMUD/tests/e2e/run_e2e.py) (432 lines)
- [x] [`tests/e2e/ship_room_delete.py`](file:///d:/SWRIPMUD/tests/e2e/ship_room_delete.py) (115 lines)
- [x] [`tests/e2e/static_scanners.py`](file:///d:/SWRIPMUD/tests/e2e/static_scanners.py) (4090 lines)
- [x] [`tests/e2e/telnet_client.py`](file:///d:/SWRIPMUD/tests/e2e/telnet_client.py) (714 lines)
- [x] [`tests/e2e/test_gate.py`](file:///d:/SWRIPMUD/tests/e2e/test_gate.py) (169 lines)
- [x] [`tests/e2e/wsl_env.py`](file:///d:/SWRIPMUD/tests/e2e/wsl_env.py) (1019 lines)
- [x] [`tests/e2e/tiers/__init__.py`](file:///d:/SWRIPMUD/tests/e2e/tiers/__init__.py) (27 lines)
- [x] [`tests/e2e/tiers/tier1_f01_09.py`](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f01_09.py) (2187 lines)
- [x] [`tests/e2e/tiers/tier1_f10_18.py`](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f10_18.py) (2165 lines)
- [x] [`tests/e2e/tiers/tier2_f01_09.py`](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f01_09.py) (2121 lines)
- [x] [`tests/e2e/tiers/tier2_f10_18.py`](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py) (1410 lines)
- [x] [`tests/e2e/tiers/tier3_pairwise.py`](file:///d:/SWRIPMUD/tests/e2e/tiers/tier3_pairwise.py) (2008 lines)
- [x] [`tests/e2e/tiers/tier4_workloads.py`](file:///d:/SWRIPMUD/tests/e2e/tiers/tier4_workloads.py) (1433 lines)
- [x] [`tests/persistence/bounty_fault.c`](file:///d:/SWRIPMUD/tests/persistence/bounty_fault.c) (82 lines)
- [x] [`tests/persistence/bounty_recovery_test.py`](file:///d:/SWRIPMUD/tests/persistence/bounty_recovery_test.py) (147 lines)
- [x] [`tests/persistence/clan_roster_test.py`](file:///d:/SWRIPMUD/tests/persistence/clan_roster_test.py) (67 lines)
- [x] [`tests/persistence/clone_save_test.py`](file:///d:/SWRIPMUD/tests/persistence/clone_save_test.py) (83 lines)
- [x] [`tests/persistence/home_bounty_recovery.md`](file:///d:/SWRIPMUD/tests/persistence/home_bounty_recovery.md) (16 lines)
- [x] [`tests/persistence/home_bounty_support.py`](file:///d:/SWRIPMUD/tests/persistence/home_bounty_support.py) (91 lines)
- [x] [`tests/persistence/home_recovery_test.py`](file:///d:/SWRIPMUD/tests/persistence/home_recovery_test.py) (144 lines)
