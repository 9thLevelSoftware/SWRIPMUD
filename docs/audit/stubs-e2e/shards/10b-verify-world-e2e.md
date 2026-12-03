# Phase 2 Adversarial World, Space & E2E Verification Report (`verify-world-e2e`)

**Verifier:** `verify-world-e2e`  
**Scope Audited:** All **112** Phase 1 findings across Shards 01, 08, and 09 ([01-runtime-e2e](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/shards/01-runtime-e2e.md): `50`, [08-space-systems](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/shards/08-space-systems.md): `21`, [09-world-data-docs](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/shards/09-world-data-docs.md): `41`), cross-checked against live WSL ASan/UBSan runtime probing ([runtime_stub_probe_results.json](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/scanners/runtime_stub_probe_results.json)), Phase 0 scanners, `src/`, `area/`, `space/`, `planets/`, `system/`, `tests/`, [REMEDIATION_LEDGER.md](file:///d:/SWRIPMUD/docs/audit/REMEDIATION_LEDGER.md), [ACTIVE_WORLD_RESTORATION.md](file:///d:/SWRIPMUD/docs/audit/ACTIVE_WORLD_RESTORATION.md), and [manifest.py](file:///d:/SWRIPMUD/tests/e2e/manifest.py).  
**Policy:** Zero edits to production files or Shards 01/08/09 files; zero deferrals enforced (`Implement` | `Wire` | `Restore` | `Remove`).  
**Companion JSONL (Net-New Cross-Seam Findings):** [10b-verify-world-e2e.jsonl](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/shards/10b-verify-world-e2e.jsonl) (`V2-001`–`V2-004`).

---

## 1. Executive Verification Summary

| Metric | Count | Breakdown |
|---|---:|---|
| **Total Phase 1 Findings Reviewed** | **112** | S01: `50`, S08: `21`, S09: `41` |
| **Accepted (Verified Clean)** | **101** | Exact `file:line`, symbol, count, and runtime/static behavior verified |
| **Accepted with Corrections / Caveats** | **10** | `S01-001`, `S01-002`, `S01-003`, `S01-004`, `S01-008`, `S08-004`, `S09-019`, `S09-033`, `S09-034`, `S09-035` *(+ schema normalization notes on `S01-001..050`, and `S09-025..027` ↔ `S4-022` conflict)* |
| **Merged / Deduplicated (Cross-Shard Overlap)** | **1** *(subset)* | `S08-020` → `S09-035` + `S09-037` *(plus cross-links `S08-016`↔`S2-009`, `S09-025..027`↔`S4-022`, `S09-030`↔`S09-031`, and `S01-001..008,018`↔S03/S04/S06/S07/S08/S09)* |
| **Rejected (Full False Positive)** | **0** | *(Partial-claim false positive rejected inside `S01-002` for 28 `mp*` + 9 clan + 1 `name` intentional auth/NPC guards)* |
| **Net-New Cross-Seam Findings** | **4** | `V2-001` (`Medium`), `V2-002` (`Medium`), `V2-003` (`High`), `V2-004` (`Low`) |
| **Zero-Deferral Completeness** | **100%** | `10/10` deferred ledger rows, `100%` Batches A–D + exits, `30/30` excluded E2E cases |

---

## 2. Live Runtime Probe Reproducibility & Cross-Check

### 2.1 Independent Re-Run Confirmation
Re-executed [runtime_stub_probe.py](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/scanners/runtime_stub_probe.py) in an isolated WSL network namespace against `/var/tmp/swrip-stub-audit-runtime/bin/swrip` (`--json-out /tmp/verify_probe.json`, removed after diffing):
- **Boot & Sanitizer Cleanliness:** `40` active areas booted, `0` runtime `BUG:` lines, `clean_exit: true`, `sanitizer_clean: true` — **100% reproduced**.
- **Command Sweep & Help Coverage:** `Immtest` probed `427` (`domain_output: 323`, `usage_or_syntax: 66`, `huh: 38`); `Probemortal` probed `259` (`domain_output: 211`, `huh: 38`, `silent_noop: 4`, `usage_or_syntax: 6`); `help` sweep reported `142/534` commands and `57/229` skills missing help; `nohelps` parsed `{commands: 137, skills: 57, areas: 36}`; GMCP observed `['Char.Stats', 'Char.Status', 'Char.Vitals', 'Core.Ping', 'Room.Info']` — **100% reproduced**.

### 2.2 Probe vs. Source & World-Data Cross-Check (Fixture-Artifact & Count Reconciliation)
1. **38 `Huh?` Commands (`S01-002`) — Partial Probe-Context Artifact:**
   - Exact count in [runtime_stub_probe_results.json](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/scanners/runtime_stub_probe_results.json#L1234-L1538) is **`28` `mp*` commands + `9` clan commands + `1` `name` = `38`** (correcting Shard 01's prose split of `29 mp* + 8 legacy clan + name`).
   - **Code Verification:** Every `mp*` handler (e.g., `do_mp_damage` at [mud_comm.c:1150](file:///d:/SWRIPMUD/src/mud_comm.c#L1150), `do_mpgain` at [mud_comm.c:1290](file:///d:/SWRIPMUD/src/mud_comm.c#L1290), `do_mpcourier` at [act_obj.c:1140](file:///d:/SWRIPMUD/src/act_obj.c#L1140)) intentionally rejects player callers (`!IS_NPC(ch)`) with `"Huh?"`; the 9 clan commands (`appoint`, `addsalary`, `allclantalk`, `clantalk`, `demote`, `empower`, `induct`, `outcast`, `roster`) intentionally return `"Huh?"` when `!ch->pcdata->clan` ([act_comm.c:994,1014](file:///d:/SWRIPMUD/src/act_comm.c#L994-L1016), [clans.c:3452](file:///d:/SWRIPMUD/src/clans.c#L3452)); and `do_name` ([comm.c:5505](file:///d:/SWRIPMUD/src/comm.c#L5505)) intentionally returns `"Huh?"` once `auth_state != 2`. **Reject the `UNWIRED-ORPHAN` claim for these 38 commands.**
   - **Genuine Bug Confirmed:** `members The Empire` returned empty output because `do_members` ([clans.c:3476-3539](file:///d:/SWRIPMUD/src/clans.c#L3476-L3539)) falls off the end with zero output when `arg1` is not `show`/`create`/`delete` (filed as net-new `V2-001`).

2. **4 Silent No-Ops (`S01-001`: `mpslay`, `music`, `newbieasst`, `quest`) — Real C++ Defects + Probe Prompt Bug:**
   - **Confirmed in C++:** `do_music` ([act_comm.c:1037](file:///d:/SWRIPMUD/src/act_comm.c#L1037)) and `do_quest` ([act_comm.c:1052](file:///d:/SWRIPMUD/src/act_comm.c#L1052)) call `talk_channel` ([act_comm.c:747-749](file:///d:/SWRIPMUD/src/act_comm.c#L747-L749)), which returns silently because `CHANNEL_MUSIC` and `CHANNEL_QUEST` are missing from `channel_table[]` ([act_comm.c:82-180](file:///d:/SWRIPMUD/src/act_comm.c#L82-L180), matching `S03-002`). `do_newbieasst` ([act_comm.c:975-978](file:///d:/SWRIPMUD/src/act_comm.c#L975-L978)) returns silently when `"newbieasst"` is absent from `bestowments`, and `do_mp_slay` ([mud_comm.c:1124-1131](file:///d:/SWRIPMUD/src/mud_comm.c#L1124-L1131)) returns silently for PCs instead of printing `"Huh?"`.
   - **Probe Artifact Explained:** `Immtest` hit the exact same 4 silent C++ paths, yet `runtime_stub_probe_results.json` recorded `immortal.silent_noops = []` because `default_prompt()` ([comm.c:5560-5564](file:///d:/SWRIPMUD/src/comm.c#L5560-L5564)) emits a two-line prompt for immortals (`Force:0/0  Align:0\nHealth:1000/1000  Movement:1000/1000 >`), and `DEFAULT_PROMPT_RE` ([telnet_client.py:46-49](file:///d:/SWRIPMUD/tests/e2e/telnet_client.py#L46-L49)) only stripped the second line, leaving `"Force:0/0  Align:0"` inside `body`.

3. **Help Coverage (`142` Probe vs `141` Matrix/S09 vs `137` `nohelps`) — Fully Reconciled:**
   - `142` (`runtime_stub_probe_results.json`) vs `141` ([command_skill_help_matrix.json](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/scanners/command_skill_help_matrix.json) / `S09-035`): The sole delta is **`"'"`** (the single-quote `say` alias in [commands.dat](file:///d:/SWRIPMUD/system/commands.dat)), which live `help '` confirms returns `No help on ''' found.` and `nohelps` also lists (`142` true missing commands).
   - `nohelps` `137` commands / `57` skills / `36` areas: `do_nohelps` ([act_info.c:4804,4825,4845](file:///d:/SWRIPMUD/src/act_info.c#L4804-L4845)) uses `%-15s`, `%-20s`, and `%-35s` with no separator space, concatenating 5 command pairs (`adjusttractorbeamallclantalk`, `checkareaships donate`, `makestarsystem marena`, `maketemplateshipmurde`, `showstarsystem shutdow` → `142 - 5 = 137` parsed tokens) and 1 skill pair (`lightsaber crafting makearmor`) while including slot `0` `"reserved"` (`57 - 1 + 1 = 57`), and `_parse_nohelps_sections` captured `"Force:0/0"` and `"Align:0"` as 2 bogus areas (`35` real areas `- 1` merged 35-char area `+ 2` prompt tokens = `36`). Filed as `V2-004`.

4. **OLC, Space, Transit, Boards, & `aquest` Cross-Checks:**
   - **OLC (`S01-004`):** `aedit` (`Huh?`) and `olc area/clan/ship/planet/skill/board` (`Unknown OLC command`) match `S4-001` (`5/14` OLC2 domains). Bare `hedit` ([act_info.c:2260-2280](file:///d:/SWRIPMUD/src/act_info.c#L2260-L2280)) not only enters the raw text buffer, it allocates a `HELP_DATA` with `keyword = ""` and inserts it via `add_help()` (filed as `V2-002`).
   - **Space & Transit (`S01-007` ↔ `S08-001..006`):** `fly`/`bomb`/`upgradeship`/`degradeship` `Huh?` (`T1-F17-06` passes trivially on negative `"not implemented yet"` check at [tier1_f10_18.py:2081](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f10_18.py#L2081)), `cargo search` syntax, Rebel yard `#1900` unavailable launch path (`S08-001`), missing `#226` turbocar & 5 missing Serin bus routes (`findserin` returns only `Pluogus`, `Tocca` — `S08-002`), and `planets` zeroed `Value: 0 /0 Pop Support: 0.0` (`S08-015`) all match identically.
   - **Boards & `aquest` (`S01-005`, `S01-006`):** `aquest request` disabled (`AUD-220` / `S07-001`) and `boards/boards.txt` `$` empty (`S03-001`) match identically.
   - **Craft Probe Note:** In [runtime_stub_probe.py:721-724](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/scanners/runtime_stub_probe.py#L721-L724), `recipes_info_sample` returned `"I see no <recipe> here."` because `craft_interpret` ([craft.c:3344](file:///d:/SWRIPMUD/src/craft.c#L3344)) has no `info` subcommand and fell through to `do_info` (alias `do_examine`).

---

## 3. Rejections, Corrections, Deduplications & Schema Normalization

### 3.1 Rejections & Corrections on Shards 01, 08, 09

| Finding ID | Verdict | Verified Evidence & Correction |
|---|---|---|
| `S01-002` | **ACCEPT-WITH-CORRECTION** *(reject 38 `Huh?` orphan claim)* | The `38` `Huh?` hits are **`28` `mp*` + `9` clan + `1` `name`** (not `29 + 8 + 1`), all firing intentional NPC/clan/pre-auth guards rather than unwired orphans. Retain only the `do_members` silent fallthrough (`V2-001`) and context-aware probe improvements. |
| `S01-001` | **ACCEPT-WITH-CORRECTION** | Confirm `mpslay`, `music`, `newbieasst`, `quest` silent no-ops (`S03-002` / `S07-016` / `mud_comm.c:1126`), noting `Immtest` hit the same 4 silent no-ops in C++ (`immortal.silent_noops = []` was masked by `Force:0/0  Align:0` prompt residue). |
| `S01-003` | **ACCEPT-WITH-CORRECTION** | Confirm `142` missing command help topics (141 + `"'"`) and `57` skills; correct `nohelps` parsed area count from `36` to **`35`** (`Force:0/0` and `Align:0` were prompt residue) and `137` to **`142`** (`do_nohelps` column overflow, `V2-004`). |
| `S01-004` | **ACCEPT-WITH-CORRECTION** | Expand bare `hedit` impact via `V2-002` (`do_hedit` at `act_info.c:2260` creates an empty-keyword `HELP_DATA` in memory). |
| `S01-008` | **ACCEPT-WITH-CORRECTION** | `Comm`/`Ship`/`Group` GMCP emission gap coordinates with `S03-006`; `feel` fallback `"We didn't create that yet..."` verified at [magic.c:1255](file:///d:/SWRIPMUD/src/magic.c#L1255). |
| `S08-004` | **ACCEPT-WITH-CORRECTION** | In `do_showship` ([space.c:5909](file:///d:/SWRIPMUD/src/space.c#L5909)), `ch_printf(ch, "Maxcargo: %d  Current Cargo: %d\n", ship->maxcargo, 0);` **does** print `ship->maxcargo` — it hardcodes `0` for **`Current Cargo`**, not `Maxcargo`. Also in `do_cargo` ([space2.c:3967,4166](file:///d:/SWRIPMUD/src/space2.c#L3967-L4166)), `4166` is reachable on `cargo search <invalid>`, and unreachable only on bare `cargo search`. |
| `S09-019` | **ACCEPT-WITH-CORRECTION** | Exact count of `* Unavailable prototype:` lines in `area/hunters.guild` (`1338-1341, 1355, 1367, 1370-1375`) is **`12`** (`4 + 1 + 1 + 6`), not `13` (typo inherited from `ACTIVE_WORLD_RESTORATION.md:76`), keeping the global Batch C total exact at **`33`** (`2 + 1 + 3 + 12 + 1 + 4 + 3 + 7 = 33`). |
| `S09-033` | **ACCEPT-WITH-CORRECTION** | Verified **`77`** `EX_LOCKED` (`BV02` = mask `4`, not bit `4`) exits with `key == -1` across **`15`** active areas (including `monument.plaza` `3` exits and `questmaze.are` `1` exit omitted from the `13`-area list). |
| `S09-034` | **ACCEPT-WITH-CORRECTION** | `area/byss.jail` has `2` `dude` mobs, **`3`** `dud` objects (`#9050`, `#9051`, `#9099` — not `4`), and `2` `Floating in a void` rooms. Clean `.are` section parse yields **`723`** non-void empty-desc rooms, **`234`** void/dud rooms, and **`651`** `BV30 PROTOTYPE` flags (`95` mobs, `102` objects, `454` rooms) across `28` areas. |
| `S09-035` | **ACCEPT-WITH-CORRECTION** | Live probe confirms **`142`** missing command help topics (`141` in `command_skill_help_matrix.json` plus **`"'"`**). |

### 3.2 Shard 01 JSONL Schema Normalization Notes (For Phase 3 Synthesis)
All `50` rows in [01-runtime-e2e.jsonl](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/shards/01-runtime-e2e.jsonl) pass file-existence, line-range, non-empty `fix_spec`, and `{Implement, Wire, Restore, Remove}` checks, but Phase 3 synthesis should normalize four schema conventions from Shard 01 to match [AUDIT_PLAN.md](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/AUDIT_PLAN.md#L153-L173):
1. `verification`: map `"BOTH"` / `"RUNTIME-OBSERVED"` → `"Confirmed-Runtime"` and `"STATIC"` → `"Confirmed-Static"`.
2. `target_wave`: map `"Wave 5"` / `"Wave 6"` → `"Wave S1"` / `"Wave S2"` / `"Wave S3"` (matching Shards 02–09).
3. `files[]`/`lines[]`: `S01-001..004,008` cite `docs/audit/stubs-e2e/scanners/runtime_stub_probe_results.json:1` (replace with the owning `src/`/`tests/` file:line in `STUB_FINDINGS.jsonl`), `S01-009` duplicates `src/Makefile` (`[5, 20]`), and `S01-021..050` use placeholder line `1` on `tier*.py`.

### 3.3 Cross-Shard & Intra-Shard Deduplication Pairs

| Canonical / Primary | Linked / Overlapping Finding(s) | Synthesis Action |
|---|---|---|
| `S09-035` + `S09-037` | **`S08-020`** *(merged subset)*, `S07-018`, `S07-019`, `S07-020`, `S04-026`, `S01-003` | `S09-035` (`141` + `"'"` = `142` missing commands) and `S09-037` (`44` stale topics including `SHOW_MODULE`) subsume `S08-020` and the doc-parity subsets in S04/S07; keep `S01-003` as the E2E `help`/`nohelps` test gate. |
| `S09-025..027` ↔ **`S4-022`** | Batch D `#61`, `#10432`, `#10433` | **Resolve Fix-Spec Conflict (`needs_design_confirm: true`):** `S4-022` (`Wave S3`) replaces `#61`/`#10432`/`#10433` with new templates, whereas `S09-025..027` (`Wave S2`) keep `#61` and populate stats on `#10432`/`#10433` in `newacad.are`. Merge under one Batch D design decision before edits. |
| `S2-009` ↔ `S08-016` | `mud.h:1889, 1901` (`trackers`, `destin`) | Deduplicate `trackers`/`destin`; retain `S2-009` for `next_in_spaceobject`/`tracker_data` and `S08-016` for `crash`/`caughtsmugcargo`/`autospeed`/`inorbitof`. |
| `S09-030` ↔ `S09-031` | `area/Ryloth.are:632` (`> all_greet_prog 0~`) | Intra-shard overlap: `Ryloth.are:632` is both a `0%` prog (`S09-030`) and an empty-body prog (`S09-031`); remove once. |
| `S03-002` + `S07-016` ↔ `S01-001` | `music`, `quest`, `newbieasst`, `mpslay` | `S01-001` is the E2E/scanner check; `S03-002`/`S07-016` fix `channel_table[]`/`do_channels`/`do_mp_slay`. |
| `S4-001` ↔ `S01-004` + `V2-002` | Incomplete OLC2 domains & bare `hedit` | `S4-001` covers OLC2 entity parity; `S01-004` adds E2E negative checks; `V2-002` fixes `do_hedit` empty-keyword bug. |
| `S07-001` + `S06-024..025` ↔ `S01-005` | `AUD-220` (`aquest request`) | `S06`/`S07` restore quest generation & `spec_questmaster`; `S01-005` upgrades `T1-F15-03` E2E assertions. |
| `S03-001` ↔ `S01-006` + `S01-018` | Empty `boards/boards.txt` (`$`) | `S03-001` restores shipped boards; `S01-006`/`S01-018` wire scanner & `T1-F16-03` gates. |
| `S08-001..006` ↔ `S01-007` | `AUD-178`/`217`/`306`/`307` space E2E gaps | `S08-*` fix code/data; `S01-007` removes `Huh?` false pass in `T1-F17-06` and adds `#1900`/`#226` E2E checks. |
| `S08-003` + `S09-001` ↔ `S01-018` | `XFSCoolony.are`, 350 ship VNUMs, `tz32462.ship` | `S09-001` removes `XFSCoolony.are`, `S08-003` cleans `space/`, `S01-018` closes `static_scanners.py` exemptions. |
| `S08-008` ↔ `S09-036` | `repair_module` (`skills.dat:2408`) | `S08-008` fixes mortal minlevel/teacher; `S09-036` adds `help.are` topic. |
| `S06-030` ↔ `S09-036` | 12 inert legacy `make*` rows in `skills.dat` | If `S06-030` removes inert `make*` skills, omit them from `S09-036` new help authoring. |

---

## 4. Zero-Deferral Completeness Proof

### 4.1 All 10 `Deferred by decision` Rows in `REMEDIATION_LEDGER.md`

| Ledger ID | Summary | Covering Shard Finding(s) & Action(s) | Zero-Deferral Status |
|---|---|---|---|
| `AUD-092` | `area/XFSCoolony.are` duplicate VNUM `#1800` | `S09-001` (`Remove`), `S01-018` (`Wire` scanner) | **Covered (0 deferrals)** |
| `AUD-102` | Wilderness pointers & flags | `S2-001` (`Remove` remnants), `S09-040` (`Implement` README) | **Covered (0 deferrals)** |
| `AUD-178` | Turbocar `#226`, 5 Serin routes, 599 inactive `space/*` | `S08-002` (`Restore`), `S08-003` (`Remove`), `S01-007` (`Wire`) | **Covered (0 deferrals)** |
| `AUD-217` | Rebel shipyard `#1900` launch path & shipyard list | `S08-001` (`Wire`), `S01-007` (`Wire`) | **Covered (0 deferrals)** |
| `AUD-220` | Disabled `aquest request` / `generate_quest` | `S07-001` (`Implement`), `S06-024` (`Restore`), `S06-025` (`Implement`), `S01-005` (`Implement`) | **Covered (0 deferrals)** |
| `AUD-246` | Batches A–D, `0%` progs, keyless locks, exits | `S09-002`..`S09-024`, `S09-026`..`S09-028`, `S09-030`, `S09-033` (`Restore`/`Remove`/`Implement`/`Wire`) | **Covered (0 deferrals)** |
| `AUD-302` | Dormant `magic.c` `spell_*` entries (`skills.dat`/`tables.c`) | `S06-001` (`Remove` 28), `S06-002` (`Wire` 15), `S06-003` (`Remove` 1), absorbing `S2-003` | **Covered (0 deferrals)** |
| `AUD-303` | Incomplete `GameContext` encapsulation | `S2-002` (`Implement`), `S03-011` (`Remove` tick fallback) | **Covered (0 deferrals)** |
| `AUD-306` | `fly`/`bomb`/`upgradeship`/`degradeship`/`cargo`/`land` | `S08-004` (`Implement`), `S08-005` (`Remove`), `S08-006` (`Remove`), `S08-007` (`Implement`), `S01-007` (`Wire`) | **Covered (0 deferrals)** |
| `AUD-307` | Missing `.space` `Gravity`/`SPACE_SUN` & `.planet` economy | `S08-014` (`Restore`), `S08-015` (`Restore`) | **Covered (0 deferrals)** |

### 4.2 All Batches A–D & Exit Removals in `ACTIVE_WORLD_RESTORATION.md`
- **Approved First Slice:** Riiice Harlef courier (`area/corus.pt2`, `area/darkhand:248`) and Officer's Lounge (`area/omni_complex:150-154, 565-575`) verified intact on disk (note `S09-029` / `V2-003` flags `darkhand` mortal unreachability).
- **Batch A (`8/8` `if rand(0)` branches):** `Ryloth.are:116` (`S09-002` `Remove`), `Ryloth.are:419` (`S09-003` `Restore`), `corus.pt2:343` (`S09-004` `Restore`), `corus.pt2:533` (`S09-005` `Restore`), `hunters.guild:146` (`S09-006` `Restore`), `hunters.guild:222` (`S09-007` `Restore`), `kuatcity.are:288` (`S09-008` `Restore`), `mc90:89` (`S09-009` `Restore`).
- **Batch B (`6/6` remaining interactions):** `omni_complex:145-148` (`S09-010` `Restore`), `omni_complex:515-517` (`S09-011` `Remove`), `limbo.are:576-578` (`S09-012` `Remove`), `limbo.are:595-607` (`S09-013` `Remove`), `limbo.are:1475-1486` (`S09-014` `Remove`), `coruscant_streets:1097` (`S09-015` `Restore`).
- **Batch C (`33/33` `* Unavailable prototype:` resets + `1` duplicate comment):** `corulag.are` 2 (`S09-016`), `honoghr` 1 (`S09-017`), `hunter.ships` 3 (`S09-018`), `hunters.guild` 12 (`S09-019`), `kashyyyk` 1 (`S09-020`), `mall` 4 (`S09-021`), `mosespa.are` 3 (`S09-022`), `quarren.are` 7 (`S09-023`) — all `Restore` — plus `space.are:9773` (`S09-024` `Remove`).
- **Batch D (`3/3` objects) & Exit Removals:** `#61` (`S09-025` `Wire`), `#10432` (`S09-026` `Implement`), `#10433` (`S09-027` `Wire`, correcting `ITEM_ARMOR` → `ITEM_DISGUISE` type `92` per [mud.h:2695](file:///d:/SWRIPMUD/src/mud.h#L2695)); historical exit removals across `grand_towers`, `hunters.guild`, `mosespa.are`, and `quarren.are` (`S09-028` `Restore`).

### 4.3 All 30 Excluded E2E Cases in `tests/e2e/manifest.py:206-237`
- **30 / 30** excluded cases accounted for in [01-runtime-e2e.jsonl](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/shards/01-runtime-e2e.jsonl): `S01-021` (`T1-F04-03`, `Remove` — superseded by synthetic DES test `T1-F04-02`) and `S01-022`–`S01-050` (`29` `Restore` specs across `T1-F08-02`, `T1-F15-02`, `T2-F01-02/04`, `T2-F04-03/04/05`, `T2-F05-01`, `T2-F06-03/04`, `T2-F11-02/03`, `T2-F12-01/04`, `T2-F14-01/03/04/05`, `T2-F15-04/06`, `T2-F16-01/02/04/05`, `T2-F17-02/06`, `T2-F18-03`, `T3-13`, `T4-09`).

---

## 5. Shard-by-Shard Verification Tables (`112 / 112` Checked)

### 5.1 Shard 01 (`01-runtime-e2e` — `S01-001`..`S01-050`)
| ID(s) | Anchors Verified | Verdict | Notes |
|---|---|---|---|
| `S01-001` | `act_comm.c:975,1037,1052`; `mud_comm.c:1124`; `static_scanners.py:1995` | **ACCEPT-WITH-CORRECTION** | `Immtest` also hits the 4 silent no-ops (`Force:0/0  Align:0` prompt residue masked it). |
| `S01-002` | `clans.c:3450,3476`; `comm.c:5496`; `mud_comm.c:1150` | **ACCEPT-WITH-CORRECTION** | Reject `UNWIRED-ORPHAN` on `28 mp* + 9 clan + 1 name = 38` intentional guards; keep `do_members` (`V2-001`). |
| `S01-003` | `act_info.c:4768-4859`; `help.are` | **ACCEPT-WITH-CORRECTION** | `142` missing commands (141 + `'`); `nohelps` area count is `35` (`36` included prompt tokens); see `V2-004`. |
| `S01-004` | `act_info.c:2260-2280`; `olc.c` | **ACCEPT-WITH-CORRECTION** | Bare `hedit` allocates empty-keyword `HELP_DATA` (`V2-002`); `olc` parity overlaps `S4-001`. |
| `S01-005` | `tier1_f10_18.py:1364-1380`; `misc.c:4188` | **ACCEPT** | Confirmed `T1-F15-03` manually sets `500` questpoints, skipping `aquest request`. |
| `S01-006` | `tier1_f10_18.py:1592-1599`; `static_scanners.py:3663`; `boards/boards.txt:1` | **ACCEPT** | Confirmed `T1-F16-03` creates `e2ebrd.brd` and `required_catalogs` skips `boards.txt`. |
| `S01-007` | `tier1_f10_18.py:2066-2085`; `tier2_f10_18.py:1095-1150` | **ACCEPT** | Confirmed `T1-F17-06` passes trivially on `Huh?` for `fly`/`bomb`/`upgradeship`/`degradeship`. |
| `S01-008` | `magic.c:1255`; `tier1_f01_09.py` | **ACCEPT-WITH-CORRECTION** | GMCP `Comm`/`Ship`/`Group` gap matches `S03-006`; `magic.c:1255` verified. |
| `S01-009` | `src/Makefile:5,20`; `act_move.c:1184-1186` | **ACCEPT** | `act_move.c:1185-1186` space/tab mismatch triggers `-Wmisleading-indentation`; no `test` target. |
| `S01-010` | `src/Makefile-win:1-6`; `doc/swripwin.txt` | **ACCEPT** | Confirmed 6-line retired Windows shim. |
| `S01-011` | `bin/startup:160`; `src/Makefile:5-6` | **ACCEPT** | Confirmed no `ASAN_OPTIONS`/`LSAN_OPTIONS` defaults set before `nohup "$swrdir/bin/swrip"`. |
| `S01-012` | `tests/persistence/home_bounty_support.py:72`; `bounty_fault.c:11,28,44`; `run_e2e.py` | **ACCEPT** | All 4 persistence test scripts unwired; `keep_workspaces=True` and `../system/` verified. |
| `S01-013`..`018` | `tests/e2e/static_scanners.py:1995,2126,2197,2726,3464,3901` | **ACCEPT** | Exact counts verified against `baseline_static_scanners.json` (`3/7/51`, `204`, `1/71/350/1/1`). |
| `S01-019`..`020` | `TEST_READY.md:24,61`; `tier*.py:1` | **ACCEPT** | Verified `230` vs `200` drift, `Shop Daytime Tests` mislabel, and `tier3_pairwise.py:1` mojibake. |
| `S01-021`..`050` | `tests/e2e/manifest.py:207-236` | **ACCEPT** | All 30 excluded cases verified (`1` `Remove`, `29` `Restore`); normalize `:1` anchors in Phase 3. |

### 5.2 Shard 08 (`08-space-systems` — `S08-001`..`S08-021`)
| ID | Anchors Verified | Verdict | Notes |
|---|---|---|---|
| `S08-001` | `space2.c:3064,3089`; `xfscolony.are:1387`; `space.lst:1` | **ACCEPT** | Rebel yard `#1900` lacks `.space` dock; `#1102`/`#5993` absent; `#100` lacks `ROOM_CAN_LAND`. |
| `S08-002` | `space.c:91-149,346,410-434,10500`; `ship.lst:1`; `turbocar.menar1.coruscant`; `serin6.ship` | **ACCEPT** | Verified `#226` & 5 Serin ships absent from `ship.lst` (`7` active ships loaded). |
| `S08-003` | `space/*` (619 files), `tz32462.ship` (0B), `Wroona`, `ship.lst` | **ACCEPT** | `350` broken-VNUM inactive ships and `1` 0-byte file confirmed by `data_and_test_stub_scan.json`. |
| `S08-004` | `space2.c:3914,3936,3967,4166`; `space.c:5909`; `commands.dat:957`; `help.are:942` | **ACCEPT-WITH-CORRECTION** | `space.c:5909` prints `ship->maxcargo` and hardcodes `0` for **`Current Cargo`**; `4166` is reachable on `cargo search <bad>`. |
| `S08-005` | `mud.h:1599`; `space.c:6467,9240,10373,10506`; `help.are:4516` | **ACCEPT** | Verified `HEAVY_BOMB` remnants vs active `do_drive` atmospheric flight. |
| `S08-006` | `mud.h:1941`; `space.c:3813,5548`; `help.are:2085` | **ACCEPT** | Verified dead `upgradeblock` / `alarm` and stale `upgradeship` help entries. |
| `S08-007` | `space.c:7541,7595,7658,7742`; `space2.h:784` | **ACCEPT** | Verified missing `seca`/`secb`/`secc` landing checks and `"Land where?\n\n)"`. |
| `S08-008` | `space2.c:1413,1539,4179,4243`; `skills.dat:2408,2433` | **ACCEPT** | Verified `Minlevel 110`/`120`, missing teacher `206`, and `bug()` on normal `do_sabotage`. |
| `S08-009` | `space2.c:1568,1584-1595` | **ACCEPT** | Commented `/* if( !eShip ... */` lookup block verified. |
| `S08-010` | `space2.c:2076,2263,2435,2475,2660` | **ACCEPT** | Verified `MOD_HULL` early `return FALSE;` and unchecked `froom->ship` in `MOD_FLAG`. |
| `S08-011` | `space2.c:1202-1206,2984-3019`; `space.c:7413` | **ACCEPT** | Verified `hull=1`/`maxhull=0` and `do_transship` inverted `SHIP_PLATFORM && type != MOB_SHIP` guard + missing `\n`. |
| `S08-012` | `space2.c:297,319,1018,1045,1064,2203,2587,2744`; `space.c:8016` | **ACCEPT** | All missing `\n` and argument/filter bugs verified. |
| `S08-013` | `templateparse.c:102,240,433,442,576` | **ACCEPT** | Verified `DIR_SOMEWHERE` omission, commented `cockpitroom`, and doc comment swap. |
| `S08-014` | `space/space.lst` (11 files); `space.c:954,3108,9819` | **ACCEPT** | Verified `1/11` files (`honoghr.filename`) has `Gravity` and `0` `SPACE_SUN` (`Type 0`) objects. |
| `S08-015` | `planets/planet.lst` (8 files); `coruscant.planet` | **ACCEPT** | Verified `0/8` `.planet` files define `BaseValue`, `Flags`, or `PopSupport`. |
| `S08-016` | `mud.h:1697,1889,1901`; `space.c:995,3832` | **ACCEPT** | Overlaps `S2-009` on `trackers`/`destin`; `crash`/`caughtsmugcargo`/`autospeed`/`inorbitof` unique to S08. |
| `S08-017` | `mud.h:1592,3182`; `space.c:3118-3133` | **ACCEPT** | Verified `print_distance_ship` `malloc(64)` with zero callers and dead enums. |
| `S08-018` | `space.c:3813,4138,4675` | **ACCEPT** | Verified `save_ship_file`/`resetship` do not persist in-flight vectors/systems across reboot. |
| `S08-019` | `space.c:2611,4902,5580,5758,5963` | **ACCEPT** | Verified missing `save_ship`, stale usage strings, and `do_copyship` omissions. |
| `S08-020` | `area/help.are:10505`; `space2.c:2744` | **MERGE-DUP** → `S09-035`, `S09-037` | `78` `space*.c` `do_*` functions (`39` functions / `43` `commands.dat` names missing help) are a strict subset of `S09-035` + `S09-037`. |
| `S08-021` | `space2.c:2176`; `space.c:410`; `templateparse.c:433` | **ACCEPT** | Verified lack of automated unit/E2E tests for newspace modules, cargo, transit, and templates. |

### 5.3 Shard 09 (`09-world-data-docs` — `S09-001`..`S09-041`)
| ID(s) | Anchors Verified | Verdict | Notes |
|---|---|---|---|
| `S09-001` | `area/XFSCoolony.are:24`; `area/area.lst:40`; `area/xfscolony.are:1` | **ACCEPT** | Verified `AUD-092` colliding 71-room archive outside `area.lst`. |
| `S09-002`..`009` | `Ryloth.are:116,419`; `corus.pt2:343,533`; `hunters.guild:146,222`; `kuatcity.are:288`; `mc90:89` | **ACCEPT** | All `8` `if rand(0)` branches verified exact on disk. |
| `S09-010`..`015` | `omni_complex:145,515`; `limbo.are:576,595,1475`; `coruscant_streets:1097` | **ACCEPT** | All `6` Batch B interactions verified; Officer's Lounge `#126` confirmed resolved. |
| `S09-016`..`024` | Batch C `area/*` lines + `space.are:9773` | **ACCEPT** *(typo fix in `S09-019`)* | All `33` `* Unavailable prototype:` lines + `1` duplicate comment verified; `hunters.guild` has `12` lines (`S09-019` prose said `13`). |
| `S09-025`..`027` | `limbo.are:1153`; `newacad.are:793,801`; `mud.h:2695` | **ACCEPT** *(coordinate w/ `S4-022`)* | Batch D prototypes verified (`#10433` is `ITEM_DISGUISE` type `92`); align keep-vs-replace conflict with `S4-022` via `needs_design_confirm: true`. |
| `S09-028` | `hunters.guild:595`; `quarren.are:4675`; `grand_towers:1205`; `mosespa.are:630` | **ACCEPT** | Verified orphaned Akatamer prose (`quarren.are:4675`) and severed `#6600` entrance. |
| `S09-029` | `monument.plaza`, `darkhand`, `hoth.are`, `dagobah`+`jediroom.are`, `mc90`, `questmaze.are`, `xfscolony.are`, `hunters.guild` | **ACCEPT** | Independent cross-area exit/`mptransfer`/ship/spaceobject BFS confirmed zero mortal entry paths into all 8 areas (only `dagobah`↔`jediroom` and builder `mall #7399`→`hunters.guild #6618`); note `questmaze.are #23500` is at `:108` and `mall #7399` is at `:1706`. |
| `S09-030` | `corellia.are:1785,1788`; `mall:425`; `quarren.are:218,1061`; `Ryloth.are:632` | **ACCEPT** | All `6` `> *_prog 0~` headers verified (`Ryloth.are:632` overlaps `S09-031`). |
| `S09-031` | `hunters.guild:173`; `quarren.are:439,498`; `Ryloth.are:168` + 14 room progs | **ACCEPT** | Verified empty-body/empty-keyword MUDProgs. |
| `S09-032` | `hunters.guild:232`; `corus.pt2:487`; `quarren.are:191-197` | **ACCEPT** | Verified unconditional `drop 100000000 credits` and both unbalanced `if`/`endif` blocks. |
| `S09-033` | `area/*` exits | **ACCEPT-WITH-CORRECTION** | Verified **`77`** `EX_LOCKED` (`BV02` = mask `4`, not bit `4`) exits with `key == -1` across **`15`** areas (adding `monument.plaza` and `questmaze.are`). |
| `S09-034` | `area/byss.jail:1-109`; `xfscolony.are:287-334`; `area/*` | **ACCEPT-WITH-CORRECTION** | `byss.jail` has `2` `dude` mobs and **`3`** `dud` objects (not `4`); clean parse gives `723` empty non-void rooms and `651` `BV30` flags (`95` mobs, `102` objs, `454` rooms) across `28` areas. |
| `S09-035`..`038` | `area/help.are`; `system/commands.dat`; `system/skills.dat` | **ACCEPT-WITH-CORRECTION** | `S09-035` missing command count is **`142`** including `"'"`; `S09-036..038` counts (`57`, `44`, `45`, explicit stubs at `help.are:499,1118,1171,3411`) verified. |
| `S09-039`..`041` | `system/sysdata.dat:25`; `player/d/Darrik:24,41`; `README.md:9,24`; `doc/*.txt` | **ACCEPT** | All system, player, README, and doc drift anchors verified verbatim on disk. |

---

## 6. Net-New Cross-Seam Findings (`10b-verify-world-e2e.jsonl`)

1. **`V2-001` (`Medium`, `EMPTY-NOOP`, `Implement`):** `do_members` ([src/clans.c:3538](file:///d:/SWRIPMUD/src/clans.c#L3538)) silently falls through with zero output on unknown subcommands (`members The Empire` observed in `S01-002`).
2. **`V2-002` (`Medium`, `PARTIAL-MIGRATION`, `Implement`):** Bare `hedit` ([src/act_info.c:2260](file:///d:/SWRIPMUD/src/act_info.c#L2260)) allocates and inserts an empty-keyword `HELP_DATA` into the live help list before entering `SUB_HELP_EDIT` instead of printing `"Syntax: hedit <keyword>\n"`.
3. **`V2-003` (`High`, `TEST-GAP`, `Implement`):** [harlef_courier.py:76](file:///d:/SWRIPMUD/tests/e2e/harlef_courier.py#L76) and space E2E cases use staff `goto`/`transfer` into `darkhand` (`#699`), masking the fact that `8` active areas (`S09-029`) — including the Wave-4-approved Harlef courier target — have zero mortal entry paths.
4. **`V2-004` (`Low`, `DOC-BUILD-DRIFT`, `Implement`):** `do_nohelps` ([src/act_info.c:4804,4825,4845](file:///d:/SWRIPMUD/src/act_info.c#L4804-L4845)) overflows `%-15s`/`%-20s`/`%-35s` columns without separator spaces (and prints slot `0` `"reserved"`), concatenating adjacent entries in output and causing `runtime_stub_probe.py` to under-parse `142` missing commands as `137`.
