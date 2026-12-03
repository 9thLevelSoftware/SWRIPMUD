# Shard 05 Audit Report: World, MUDProgs, Staff Commands & Handlers

**Scope:** 8 exclusive C source files (`25,109` actual LOC across `act_wiz.c`, `handler.c`, `mud_prog.c`, `update.c`, `reset.c`, `mud_comm.c`, `grub.c`, `mapper.c`)  
**Mode:** Read-only full sequential end-to-end inspection + Phase 0 scanner cross-check + [REMEDIATION_LEDGER.md](file:///d:/SWRIPMUD/docs/audit/REMEDIATION_LEDGER.md) reconciliation (zero deferrals)

---

## Executive Summary

| Metric | Value | Breakdown |
|---|---:|---|
| **Total Verified Findings** | **16** | `STUB-S05-001` .. `STUB-S05-016` |
| **By Origin** | 16 | `NEW`: **15**, `PARTIAL-FIX`: **1**, `REGRESSED`: **0**, `PREVIOUSLY-DEFERRED`: **0** |
| **By Detection Class** | 16 | `EMPTY-NOOP`: **8**, `ENUM-SWITCH-GAP`: **4**, `PARTIAL-MIGRATION`: **3**, `FEATURE-GATE`: **1** |
| **By Recommended Action** | 16 | `Remove`: **10**, `Implement`: **6**, `Wire`: **0**, `Restore`: **0** *(0 deferrals)* |
| **By Impact** | 16 | `High`: **2**, `Medium`: **5**, `Low`: **9** |
| **Needs Design Confirmation** | **5** | `STUB-S05-007`, `STUB-S05-008`, `STUB-S05-009`, `STUB-S05-010`, `STUB-S05-011` *(see table below)* |

### High-Impact Highlights
1. **`STUB-S05-008` (`COMMANDO_ABILITY` capped at level 1):** Character creation ([comm.c](file:///d:/SWRIPMUD/src/comm.c#L3914-L3974)) offers `"commando"` (`MAX_ABILITY = 9`, [mud.h](file:///d:/SWRIPMUD/src/mud.h#L1306)) and `max_level()` ([update.c](file:///d:/SWRIPMUD/src/update.c#L116)) grants cross-ability bonuses when `ch->main_ability == COMMANDO_ABILITY`, yet `max_level()` has **no** `if ( ability == COMMANDO_ABILITY )` branch—clamping Commando max level to **`1`** (`URANGE(1, level, 150)` at [update.c](file:///d:/SWRIPMUD/src/update.c#L319))—and [skills.dat](file:///d:/SWRIPMUD/system/skills.dat) has `0` skills in `Guild 8`.
2. **`STUB-S05-013` (`do_draw` rejects the world's only scanner `#32232`):** [mapper.c](file:///d:/SWRIPMUD/src/mapper.c#L115) checks `device->value[3] != 52` (`"poison"` in [skills.dat](file:///d:/SWRIPMUD/system/skills.dat)), whereas `#32232` (`scanner~` in [space.are](file:///d:/SWRIPMUD/area/space.are#L2093-L2100)) sets `value[3] = 53` (`Slot 53` = `"know essence"`, [skills.dat](file:///d:/SWRIPMUD/system/skills.dat#L993)), which [db.c](file:///d:/SWRIPMUD/src/db.c#L1691) loads as `sn = 50`. Holding `#32232` and typing `draw` therefore always fails.

---

## Findings by Subsystem

### 1. Navigation & Mapping (`src/mapper.c`)

#### `STUB-S05-013` — `do_draw` checks wrong spell SN `52` (`poison`) instead of `50` (`know essence`), breaking `#32232`
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `NEW` | `High`
- **Action / Wave / Effort / Confirm:** `Implement` | `Wave S1` | `S` | `needs_design_confirm: false`
- **Prior Audit Ref:** `AUD-293` (fixed map layout/darkness/newline; missed the SN `52` vs `50` mismatch)
- **Anchors:** [mapper.c](file:///d:/SWRIPMUD/src/mapper.c#L115), [mapper.c](file:///d:/SWRIPMUD/src/mapper.c#L46), [space.are](file:///d:/SWRIPMUD/area/space.are#L2099), [skills.dat](file:///d:/SWRIPMUD/system/skills.dat#L993)
- **Observed Evidence:**
  - [mapper.c:115](file:///d:/SWRIPMUD/src/mapper.c#L115): `if (device->value[3] != 52 )` rejects the held `ITEM_DEVICE` (`80`).
  - [space.are:2093-2100](file:///d:/SWRIPMUD/area/space.are#L2093-L2100): `#32232` (`scanner~`) is the **only** `ITEM_DEVICE` in all 40 active areas, with `value[3] = 53` (`Slot 53` = `"know essence"` at [skills.dat:993](file:///d:/SWRIPMUD/system/skills.dat#L993)), translated by `slot_lookup(53)` ([db.c:1691](file:///d:/SWRIPMUD/src/db.c#L1691)) to **`sn = 50`** (`sn = 52` is `"poison"`).
  - [mapper.c:46](file:///d:/SWRIPMUD/src/mapper.c#L46): `if ( dx[dir] == 0 && dy[dir] == 0 ) // Vertical exits have no map cell.` silently omits `DIR_UP`/`DIR_DOWN` exit markers.
- **Fix Spec:** Replace `device->value[3] != 52` with `device->value[3] != skill_lookup("know essence")` (guarding against `< 0`). Optionally annotate rooms with `DIR_UP`/`DIR_DOWN` exits using `^`/`v` or `+` markers.

---

### 2. Classes, Abilities & Progression (`src/update.c`)

#### `STUB-S05-008` — `COMMANDO_ABILITY` missing in `max_level()` (clamped to level 1) and `skills.dat`
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `NEW` | `High`
- **Action / Wave / Effort / Confirm:** `Implement` | `Wave S2` | `M` | `needs_design_confirm: true`
- **Anchors:** [update.c](file:///d:/SWRIPMUD/src/update.c#L101-L331), [comm.c](file:///d:/SWRIPMUD/src/comm.c#L3914-L3974), [mud.h](file:///d:/SWRIPMUD/src/mud.h#L1306)
- **Observed Evidence:**
  - `MAX_ABILITY` is `9` ([mud.h:760](file:///d:/SWRIPMUD/src/mud.h#L760)), `COMMANDO_ABILITY` is `8` ([mud.h:1306](file:///d:/SWRIPMUD/src/mud.h#L1306)), `ability_name[8]` is `"commando"` (`src/const.c`), and `nanny_get_new_class()` ([comm.c:3957-3974](file:///d:/SWRIPMUD/src/comm.c#L3957-L3974)) lets new players pick `"commando"` (blocking only `iClass == 7`).
  - `max_level()` ([update.c:116,152,231](file:///d:/SWRIPMUD/src/update.c#L116)) explicitly checks `ch->main_ability == COMMANDO_ABILITY`, yet has **no** `if ( ability == COMMANDO_ABILITY )` block before `level = URANGE( 1, level, 150 )` ([update.c:319](file:///d:/SWRIPMUD/src/update.c#L319)), locking every character's Commando cap at `1`. Meanwhile `act_info.c:4601,4724` skip `COMMANDO_ABILITY` and `system/skills.dat` has 0 `Guild 8` skills.
- **Fix Spec:** Add `if ( ability == COMMANDO_ABILITY )` in [update.c:max_level()](file:///d:/SWRIPMUD/src/update.c#L101) (proposed default: base `100` when `main_ability == COMMANDO_ABILITY`, `50` for `COMBAT_ABILITY`, `25` for `HUNTING_ABILITY`/`SMUGGLING_ABILITY`, plus `perm_str + perm_dex + perm_con` and combat-aligned racial modifiers), remove the skips at `act_info.c:4601,4724`, and assign demolition/heavy-weapon skills in `skills.dat` to `Guild 8`—or cleanly retire `COMMANDO_ABILITY` from `mud.h`, `const.c`, `comm.c`, and `update.c`.

---

### 3. World Tick & Updates (`src/update.c`)

#### `STUB-S05-002` — `#if 0` legacy `reboot_check` block and stale disabled comments in `update.c`
- **Class / Origin / Impact:** `EMPTY-NOOP` | `NEW` | `Low`
- **Action / Wave / Effort / Confirm:** `Remove` | `Wave S1` | `S` | `needs_design_confirm: false`
- **Anchors:** [update.c](file:///d:/SWRIPMUD/src/update.c#L2631-L2817), [update.c](file:///d:/SWRIPMUD/src/update.c#L2431), [update.c](file:///d:/SWRIPMUD/src/update.c#L1316-L1331)
- **Observed Evidence:** 187-line `#if 0` legacy `void reboot_check( GameContext *game, char *arg )` ([update.c:2631-2817](file:///d:/SWRIPMUD/src/update.c#L2631-L2817)) duplicates the active `reboot_check(GameContext*, time_t)` at [update.c:2536-2629](file:///d:/SWRIPMUD/src/update.c#L2536-L2629); line `2431` retains `/*reboot_check( game, "" ); Disabled...*/`, line `2420` keeps `/*auth_update ( );*/`, and lines `1316-1331` keep commented-out bank/salary code already handled in `update_taxes` (`1054-1062`).
- **Fix Spec:** Delete the `#if 0`..`#endif` block at [update.c:2631-2817](file:///d:/SWRIPMUD/src/update.c#L2631-L2817) and stale comments at lines `1316-1331`, `2420`, and `2431-2434`.

#### `STUB-S05-003` — Dead `#ifdef UNDEFD` `mob_act` loop in `aggr_update`
- **Class / Origin / Impact:** `EMPTY-NOOP` | `NEW` | `Low`
- **Action / Wave / Effort / Confirm:** `Remove` | `Wave S1` | `S` | `needs_design_confirm: false`
- **Anchors:** [update.c](file:///d:/SWRIPMUD/src/update.c#L2057-L2081)
- **Observed Evidence:** 25-line `#ifdef UNDEFD` (`/* GRUNT! To do */`) calling `oprog_wordlist_check` with invalid arity inside `aggr_update`, superseded by the live `mob_act_list` loop at [update.c:2084-2147](file:///d:/SWRIPMUD/src/update.c#L2084-L2147).
- **Fix Spec:** Delete `#ifdef UNDEFD`..`#endif` at [update.c:2057-2081](file:///d:/SWRIPMUD/src/update.c#L2057-L2081).

#### `STUB-S05-009` — Half-disabled `COND_FULL`/`COND_THIRST` branches in `gain_condition`
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `NEW` | `Medium`
- **Action / Wave / Effort / Confirm:** `Remove` | `Wave S1` | `S` | `needs_design_confirm: true`
- **Anchors:** [update.c](file:///d:/SWRIPMUD/src/update.c#L611-L646), [update.c](file:///d:/SWRIPMUD/src/update.c#L687-L731), [misc.c](file:///d:/SWRIPMUD/src/misc.c#L1718)
- **Observed Evidence:** Food/drink regen penalties ([update.c:406-412,452-458,493-500](file:///d:/SWRIPMUD/src/update.c#L406-L412)), tick decay ([update.c:1440-1452](file:///d:/SWRIPMUD/src/update.c#L1440-L1452)), and `gain_condition` cases for `0` and `1` ([update.c:613-634,656-676](file:///d:/SWRIPMUD/src/update.c#L613-L634)) are commented out (`"Food/drink requirements removed as of 2/4/04"`), yet `gain_condition` lines `687-731` still emit hunger/thirst prompts at values `2`/`3`, [misc.c:737,1718,1808](file:///d:/SWRIPMUD/src/misc.c#L1718) still invoke `gain_condition`, and reaching `0` triggers `bug("Gain_condition: invalid condition type %d", iCond)` ([update.c:643](file:///d:/SWRIPMUD/src/update.c#L643)).
- **Fix Spec:** Remove the leftover `COND_FULL`/`COND_THIRST` branches at [update.c:687-731](file:///d:/SWRIPMUD/src/update.c#L687-L731) and commented-out blocks (`406-412`, `452-458`, `493-500`, `613-634`, `656-676`, `1440-1452`), and either short-circuit `COND_FULL`/`COND_THIRST` in `gain_condition` or remove the call sites in `misc.c`/`fight.c` (confirm whether hunger/thirst should stay retired vs be restored).

---

### 4. MUDProgs & Scripts (`src/mud_prog.c`, `src/mud_comm.c`)

#### `STUB-S05-004` — Dead `#ifdef` and commented-out blocks in `mud_prog.c`
- **Class / Origin / Impact:** `EMPTY-NOOP` | `NEW` | `Low`
- **Action / Wave / Effort / Confirm:** `Remove` | `Wave S1` | `S` | `needs_design_confirm: false`
- **Anchors:** [mud_prog.c](file:///d:/SWRIPMUD/src/mud_prog.c#L208-L218), [mud_prog.c](file:///d:/SWRIPMUD/src/mud_prog.c#L230-L242), [mud_prog.c](file:///d:/SWRIPMUD/src/mud_prog.c#L2495-L2509)
- **Observed Evidence:** `#ifdef DUNNO_STRSTR` (`208-218`), `#ifdef NOTDEFD` uncompilable `supermob_index` stub (`230-242`), and commented-out `/* Hold on this ... oprog_act_trigger */` (`2495-2509`, superseded by `2875-2896`).
- **Fix Spec:** Delete all three dead blocks in `src/mud_prog.c`.

#### `STUB-S05-010` — `norecall($n)` hardcoded `return FALSE` stub in `mprog_do_ifcheck`
- **Class / Origin / Impact:** `EMPTY-NOOP` | `NEW` | `Medium`
- **Action / Wave / Effort / Confirm:** `Remove` | `Wave S2` | `S` | `needs_design_confirm: true`
- **Anchors:** [mud_prog.c](file:///d:/SWRIPMUD/src/mud_prog.c#L889-L890), [help.are](file:///d:/SWRIPMUD/area/help.are#L5727)
- **Observed Evidence:** [mud_prog.c:889-890](file:///d:/SWRIPMUD/src/mud_prog.c#L889-L890) evaluates `if ( !str_cmp( chck, "norecall" ) ) return FALSE;` unconditionally while [help.are:5727](file:///d:/SWRIPMUD/area/help.are#L5727) still documents `Norecall` (alongside `Isdevoted`).
- **Fix Spec:** Remove the `norecall` arm from `src/mud_prog.c:889-890` and clean `Norecall`/`Isdevoted` from `area/help.are:5727` (unless `ROOM_NO_RECALL` is added back to `RoomFlags`).

#### `STUB-S05-011` — `RANDIW_PROG` & `SPEECHIW_PROG` declared and parsed, never named or triggered
- **Class / Origin / Impact:** `ENUM-SWITCH-GAP` | `NEW` | `Medium`
- **Action / Wave / Effort / Confirm:** `Implement` | `Wave S2` | `S` | `needs_design_confirm: true`
- **Anchors:** [mud_comm.c](file:///d:/SWRIPMUD/src/mud_comm.c#L48-L82), [mud.h](file:///d:/SWRIPMUD/src/mud.h#L7150-L7151), [db.c](file:///d:/SWRIPMUD/src/db.c#L5727-L5728)
- **Observed Evidence:** `RANDIW_PROG` (`BV23`) and `SPEECHIW_PROG` (`BV24`) are defined in [mud.h:7150-7151](file:///d:/SWRIPMUD/src/mud.h#L7150-L7151) and parsed by `mprog_name_to_type()` ([db.c:5727-5728](file:///d:/SWRIPMUD/src/db.c#L5727-L5728)), yet omitted from `mprog_type_to_name()` ([mud_comm.c:48-82](file:///d:/SWRIPMUD/src/mud_comm.c#L48-L82), returning `"ERROR_PROG"`) and never dispatched in `src/mud_prog.c`.
- **Fix Spec:** Add `RANDIW_PROG`/`SPEECHIW_PROG` cases to `mprog_type_to_name()` and wire worn-object random/speech triggers in `mud_prog.c`/`update.c` (or remove both constants from `mud.h` and `db.c` since 0 areas currently use them).

---

### 5. Character & Object Handlers (`src/handler.c`)

#### `STUB-S05-005` — Empty `name_stamp_stats` function still declared and called
- **Class / Origin / Impact:** `EMPTY-NOOP` | `NEW` | `Low`
- **Action / Wave / Effort / Confirm:** `Remove` | `Wave S1` | `S` | `needs_design_confirm: false`
- **Anchors:** [handler.c](file:///d:/SWRIPMUD/src/handler.c#L3382-L3384), [comm.c](file:///d:/SWRIPMUD/src/comm.c#L4233), [mud.h](file:///d:/SWRIPMUD/src/mud.h#L6705)
- **Observed Evidence:** `void name_stamp_stats( CHAR_DATA *ch ) {}` ([handler.c:3382-3384](file:///d:/SWRIPMUD/src/handler.c#L3382-L3384)) is a 0-statement no-op still declared at `mud.h:6705` and called at `comm.c:4233`.
- **Fix Spec:** Remove `name_stamp_stats` from `handler.c:3381-3384`, `mud.h:6705`, and `comm.c:4233`.

#### `STUB-S05-006` — Obsolete `affect_bit_name_obs` stub returning `""`
- **Class / Origin / Impact:** `EMPTY-NOOP` | `NEW` | `Low`
- **Action / Wave / Effort / Confirm:** `Remove` | `Wave S1` | `S` | `needs_design_confirm: false`
- **Anchors:** [handler.c](file:///d:/SWRIPMUD/src/handler.c#L2901-L2905)
- **Observed Evidence:** `affect_bit_name_obs(int)` returns `""` with `// Obsolete, use bitset_to_string.c_str()` and zero callers.
- **Fix Spec:** Delete `affect_bit_name_obs` at [handler.c:2898-2905](file:///d:/SWRIPMUD/src/handler.c#L2898-L2905).

#### `STUB-S05-007` — Inert `APPLY_PALM` affect still editable while silently ignored in `affect_modify`
- **Class / Origin / Impact:** `ENUM-SWITCH-GAP` | `PARTIAL-FIX` | `Low`
- **Action / Wave / Effort / Confirm:** `Remove` | `Wave S2` | `S` | `needs_design_confirm: true`
- **Prior Audit Ref:** `AUD-320`
- **Anchors:** [handler.c](file:///d:/SWRIPMUD/src/handler.c#L949), [handler.c](file:///d:/SWRIPMUD/src/handler.c#L2859), [mud.h](file:///d:/SWRIPMUD/src/mud.h#L3019)
- **Observed Evidence:** `affect_modify()` ([handler.c:949](file:///d:/SWRIPMUD/src/handler.c#L949)) has `case APPLY_PALM: /* Reserved in saved affects; no active modifier. */ break;` while `build.c:381` (`a_types`), `handler.c:2859`, and `player.c:441` still expose `"palm"` with no `gsn_palm` skill in `SWRIPMUD`.
- **Fix Spec:** Remove `"palm"` from `a_types` (`src/build.c:381`) and reject new `APPLY_PALM` authoring while remapping legacy `38` on load to `APPLY_NONE` (or delete `APPLY_PALM` from `mud.h`, `handler.c`, `player.c` after confirming zero saved occurrences).

---

### 6. OLC Engine & Building (`src/reset.c`)

#### `STUB-S05-012` — `place_reset` rejects `'B'` (bitvector) reset type
- **Class / Origin / Impact:** `ENUM-SWITCH-GAP` | `NEW` | `Medium`
- **Action / Wave / Effort / Confirm:** `Implement` | `Wave S2` | `S` | `needs_design_confirm: false`
- **Anchors:** [reset.c](file:///d:/SWRIPMUD/src/reset.c#L2300), [reset.c](file:///d:/SWRIPMUD/src/reset.c#L569)
- **Observed Evidence:** `place_reset()` ([reset.c:2300](file:///d:/SWRIPMUD/src/reset.c#L2300)) checks `!strchr("DROMGEPTH", letter)` and has no `case 'B':` branch (`2311-2457`), failing whenever `edit_reset` `"place"` (`562-579`) is given a valid `'B'` reset even though `'B'` is supported across `is_room_reset`, `delete_reset`, `reset_area`, and `list_resets`.
- **Fix Spec:** Add `'B'` to `strchr("DROMGEPTHB", letter)` at [reset.c:2300](file:///d:/SWRIPMUD/src/reset.c#L2300) and add `case 'B':` placement logic in `place_reset` for `BIT_RESET_DOOR`/`BIT_RESET_ROOM`, `BIT_RESET_OBJECT`, and `BIT_RESET_MOBILE`.

---

### 7. Staff Commands & World Tools (`src/act_wiz.c`, `src/grub.c`)

#### `STUB-S05-001` — `#if 0` legacy `do_owhere` implementation in `act_wiz.c`
- **Class / Origin / Impact:** `EMPTY-NOOP` | `NEW` | `Low`
- **Action / Wave / Effort / Confirm:** `Remove` | `Wave S1` | `S` | `needs_design_confirm: false`
- **Anchors:** [act_wiz.c](file:///d:/SWRIPMUD/src/act_wiz.c#L1879-L1973)
- **Observed Evidence:** 95-line `#if 0` block (`/* New owhere by Altrag, 03/14/96 */`) immediately above the active `do_owhere` (`1981-2058`).
- **Fix Spec:** Delete lines `1879-1973` of `src/act_wiz.c`.

#### `STUB-S05-014` — `do_grub` / `gr_read` unbacked by `system/grub.dat` and uses SMAUG fantasy tables
- **Class / Origin / Impact:** `FEATURE-GATE` | `NEW` | `Medium`
- **Action / Wave / Effort / Confirm:** `Implement` | `Wave S3` | `M` | `needs_design_confirm: false`
- **Anchors:** [grub.c](file:///d:/SWRIPMUD/src/grub.c#L1161), [grub.c](file:///d:/SWRIPMUD/src/grub.c#L1149-L1159)
- **Observed Evidence:** `gr_read()` opens `SYSTEM_DIR "grub.dat"` ([grub.c:1161](file:///d:/SWRIPMUD/src/grub.c#L1161)), which does not exist in `system/` and has no writer in `src/`, so `grub` always fails with `"Grub data file is not available."` Lines `1149-1159` also hardcode SMAUG 1.4 medieval fantasy race/class/clan/council tables (`"Hu"`, `"El"`, `"Dw"`, `"MCTWVDRAPN"`, `"Gui"`, `"DS "`).
- **Fix Spec:** Replace lines `1149-1159` with `race_table`, `ability_name`, and clan lookups, and implement a `grub rebuild` / `PLAYER_DIR` scan that generates `GR_STRUCT` records from saved pfiles.

#### `STUB-S05-015` — `ogrub` `go_otype_to_disp` missing 68 of 104 `ITEM_*` types & `go_accum_aff` incomplete
- **Class / Origin / Impact:** `ENUM-SWITCH-GAP` | `NEW` | `Low`
- **Action / Wave / Effort / Confirm:** `Implement` | `Wave S3` | `S` | `needs_design_confirm: false`
- **Anchors:** [grub.c](file:///d:/SWRIPMUD/src/grub.c#L218-L257), [grub.c](file:///d:/SWRIPMUD/src/grub.c#L367-L392), [mud.h](file:///d:/SWRIPMUD/src/mud.h#L2678)
- **Observed Evidence:** `go_otype_to_disp()` maps only 36 `ITEM_*` constants, returning `"??"` for 68 of 104 Star Wars item types (`ITEM_LANDMINE`, `ITEM_RAWSPICE`, `ITEM_DURAPLAST`, `ITEM_BATTERY`, `ITEM_TOOLKIT`, `ITEM_DISGUISE`, `ITEM_CARGO`, `ITEM_RESOURCE`, `ITEM_MATERIAL`, `ITEM_SALVAGE`, etc.). `go_accum_aff()` omits `APPLY_CHA` and `APPLY_MOVE`.
- **Fix Spec:** Add 2-character display codes for all `item_types` up to `ITEMTYPE_MAX` in `go_otype_to_disp()`, and extend `GO_STRUCT`/`go_fd`/`go_accum_aff`/`go_display` with `APPLY_CHA` and `APPLY_MOVE`.

#### `STUB-S05-016` — `do_diagnose` retains half-commented `xxxobxxx` debug scaffold & undocumented `mm` snoop duplicate
- **Class / Origin / Impact:** `EMPTY-NOOP` | `NEW` | `Low`
- **Action / Wave / Effort / Confirm:** `Remove` | `Wave S1` | `S` | `needs_design_confirm: false`
- **Anchors:** [grub.c](file:///d:/SWRIPMUD/src/grub.c#L1602-L1685), [grub.c](file:///d:/SWRIPMUD/src/grub.c#L1513-L1559)
- **Observed Evidence:** `diagnose xxxobxxx` (`1602-1685`) contains five large commented-out `/* ... */` diagnostic blocks (`1617-1622`, `1648-1680`) and is omitted from `diagnose_help()` (`1364-1380`); `diagnose mm` (`1513-1559`) is an undocumented duplicate of `do_snoop` lacking loop/min_snoop guards.
- **Fix Spec:** Delete `xxxobxxx` (`1602-1685`) and `mm` (`1513-1559`) from `do_diagnose`, and document `time`/`visit` in `diagnose_help()` (`1364-1380`).

---

## Design Confirmations Needed (`needs_design_confirm: true`)

| ID | Surface | Proposed Default Spec (Zero Deferrals) |
|---|---|---|
| `STUB-S05-007` | `APPLY_PALM` (`src/handler.c:949`) | Remove `"palm"` from builder `a_types` (`src/build.c:381`) and remap legacy `38` on load to `APPLY_NONE` (or delete `APPLY_PALM` completely). |
| `STUB-S05-008` | `COMMANDO_ABILITY` (`src/update.c:101`) | Implement `if ( ability == COMMANDO_ABILITY )` in `max_level()` (base 100 main, 50 combat, 25 hunting/smuggling + `str+dex+con`) and assign `Guild 8` skills—or retire ability 8 cleanly. |
| `STUB-S05-009` | `COND_FULL`/`COND_THIRST` (`src/update.c:687`) | Complete removal of remaining `2`/`3` warning branches and `0` `bug()` trap in `gain_condition` (vs restoring full hunger/thirst ticks). |
| `STUB-S05-010` | `norecall($n)` (`src/mud_prog.c:889`) | Remove `norecall` stub from `mprog_do_ifcheck` and `help.are:5727` (vs wiring `ROOM_NO_RECALL`). |
| `STUB-S05-011` | `RANDIW_PROG`/`SPEECHIW_PROG` (`src/mud_comm.c:48`) | Wire `mprog_type_to_name` + worn-object triggers in `mud_prog.c` (vs removing unused `BV23`/`BV24` constants). |

---

## Intentional Guards & Verified Exclusions (Not Reported as Stubs)

- [act_wiz.c:2399-2402](file:///d:/SWRIPMUD/src/act_wiz.c#L2399-L2402) (`do_reboo`), [act_wiz.c:2456-2459](file:///d:/SWRIPMUD/src/act_wiz.c#L2456-L2459) (`do_shutdow`), and [act_wiz.c:5342-5347](file:///d:/SWRIPMUD/src/act_wiz.c#L5342-L5347) (`do_destro`): Intentional prefix-typos guards preventing accidental `reboot`/`shutdown`/`destroy`.
- [act_wiz.c:4120](file:///d:/SWRIPMUD/src/act_wiz.c#L4120) (`do_noresolve`): `"Name resolving disabled.\n"` is live toggle feedback, not a disabled feature stub.
- [mud_comm.c:1540-1554](file:///d:/SWRIPMUD/src/mud_comm.c#L1540-L1554) (`do_mpnothing`): Intentional no-op command for MUDProg `if`/`else` branches.
- [handler.c:850-886](file:///d:/SWRIPMUD/src/handler.c#L850-L886): Empty `case` arms for `APPLY_NONE`, `APPLY_NULL`, `APPLY_LEVEL`, `APPLY_AGE`, `APPLY_GOLD`, `APPLY_EXP`, and `APPLY_WEAPONSPELL` (applied in `fight.c`) are standard SMAUG no-op/external-dispatch affect locations.

---

## Files Audited

- [x] [src/act_wiz.c](file:///d:/SWRIPMUD/src/act_wiz.c) — **8,033 lines** (full sequential read lines `1..8033`)
- [x] [src/handler.c](file:///d:/SWRIPMUD/src/handler.c) — **4,317 lines** (full sequential read lines `1..4317`)
- [x] [src/mud_prog.c](file:///d:/SWRIPMUD/src/mud_prog.c) — **3,394 lines** (full sequential read lines `1..3394`)
- [x] [src/update.c](file:///d:/SWRIPMUD/src/update.c) — **2,987 lines** (full sequential read lines `1..2987`)
- [x] [src/reset.c](file:///d:/SWRIPMUD/src/reset.c) — **2,462 lines** (full sequential read lines `1..2462`)
- [x] [src/mud_comm.c](file:///d:/SWRIPMUD/src/mud_comm.c) — **2,064 lines** (full sequential read lines `1..2064`)
- [x] [src/grub.c](file:///d:/SWRIPMUD/src/grub.c) — **1,722 lines** (full sequential read lines `1..1722`)
- [x] [src/mapper.c](file:///d:/SWRIPMUD/src/mapper.c) — **130 lines** (full sequential read lines `1..130`)
- **Total Verified LOC:** **25,109 lines** (`8/8` assigned files complete)
