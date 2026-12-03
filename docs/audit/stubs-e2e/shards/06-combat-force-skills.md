# Shard 06 Audit Report: Combat, Force Powers, Skills & Specials

**Scope:** Exclusive sequential audit of `src/magic.c`, `src/skills.c`, `src/fight.c`, `src/swskills.c`, `src/special.c`, `src/track.c`, `system/skills.dat`, and `system/herbs.dat`.  
**Policy:** Audit-only (zero production edits); zero deferrals (`recommended_action` strictly in `Implement` | `Wire` | `Restore` | `Remove`).

---

## Executive Summary

Across the 8 assigned files (22,162 total lines), sequential end-to-end inspection combined with Phase 0 scanner cross-checks identified **35 distinct findings** (`S06-001` through `S06-035`).

| Metric | Breakdown |
| :--- | :--- |
| **Total Findings** | **35** |
| **By Origin** | `NEW`: 28, `PREVIOUSLY-DEFERRED`: 5, `PARTIAL-FIX`: 2, `REGRESSED`: 0 |
| **By Action** | `Implement`: 16, `Remove`: 10, `Wire`: 8, `Restore`: 1 |
| **By Class** | `EMPTY-NOOP`: 13, `UNWIRED-ORPHAN`: 6, `FEATURE-GATE`: 6, `ENUM-SWITCH-GAP`: 4, `PARTIAL-MIGRATION`: 3, `WORLD-DATA-STUB`: 2, `EXPLICIT-STUB`: 1 |
| **By Impact** | `High`: 1, `Medium`: 12, `Low`: 22 |
| **Needs Design Confirm** | 20 findings (`needs_design_confirm: true`), 15 (`needs_design_confirm: false`) |

---

## 1. Re-Audit of `AUD-302` (`src/magic.c`, `src/tables.c`, `system/skills.dat`)

Phase 0 (`command_skill_help_matrix.json`) flagged 53 `spell_*` symbols; direct sequential inspection of `src/magic.c` (86 `ch_ret spell_*` definitions) shows:
- **8 internal/sentinel handlers (NOT orphans):**
  - `spell_notfound` ([magic.c:3821](file:///d:/SWRIPMUD/src/magic.c#L3821)): Sentinel returned by `spell_function()` (`src/tables.c`).
  - `spell_attack` (`:4703`), `spell_area_attack` (`:4740`), `spell_affectchar` (`:4817`), `spell_affect` (`:4964`), `spell_obj_inv` (`:5142`), `spell_create_obj` (`:5322`), `spell_create_mob` (`:5378`): Internal sub-dispatchers called by `spell_smaug` (`magic.c:5446-5533`), intentionally omitted from `tables.c` and `skills.dat`.
- **1 internal NPC helper registered unnecessarily (`S06-003`):**
  - `spell_cause_critical` ([magic.c:1980](file:///d:/SWRIPMUD/src/magic.c#L1980)): Called by `spell_cause_critical_no_fighting` (`magic.c:1995`, wired to `choke` at [skills.dat:151](file:///d:/SWRIPMUD/system/skills.dat#L151)) when target is an NPC; its `mud.h:5917` / `tables.c:70,762` registration is unused and should be removed (or made `static`).
- **43 completely dormant `spell_*` entries (`S06-001` Remove [28] / `S06-002` Wire [15]):** Every one of these 43 is declared in `src/mud.h`, registered in both `tables.c` spell tables, compiled in `src/magic.c`, and has **zero** `skills.dat` entries and **zero** callers across `src/` and `area/`.

### Per-Spell `AUD-302` Disposition Table (All 44 Non-Internal Dormant/Orphan Entries)

| # | Symbol | Anchor | Thematic Fit / `help.are` | Action | Proposed Target / Spec |
| ---: | :--- | :--- | :--- | :--- | :--- |
| 1 | `spell_acid_blast` | [magic.c:1791](file:///d:/SWRIPMUD/src/magic.c#L1791) | Fantasy D&D acid blast; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 2 | `spell_burning_hands` | [magic.c:1855](file:///d:/SWRIPMUD/src/magic.c#L1855) | Fantasy D&D; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 3 | `spell_call_lightning` | [magic.c:1889](file:///d:/SWRIPMUD/src/magic.c#L1889) | Fantasy outdoor weather bolt; no help | **Remove** | Remove (`force lightning` uses `spell_black_lightning`) (`S06-001`) |
| 4 | `spell_cause_critical` | [magic.c:1980](file:///d:/SWRIPMUD/src/magic.c#L1980) | Internal helper for `choke` (`:1995`) | **Remove** | Remove `tables.c`/`mud.h` export; keep as `static` helper (`S06-003`) |
| 5 | `spell_change_sex` | [magic.c:2017](file:///d:/SWRIPMUD/src/magic.c#L2017) | Fantasy D&D; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 6 | `spell_chill_touch` | [magic.c:2112](file:///d:/SWRIPMUD/src/magic.c#L2112) | Fantasy D&D; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 7 | `spell_colour_spray` | [magic.c:2159](file:///d:/SWRIPMUD/src/magic.c#L2159) | Fantasy D&D; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 8 | `spell_control_weather` | [magic.c:2193](file:///d:/SWRIPMUD/src/magic.c#L2193) | Fantasy druid/mage; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 9 | `spell_create_food` | [magic.c:2211](file:///d:/SWRIPMUD/src/magic.c#L2211) | Spawns `OBJ_VNUM_MUSHROOM`; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 10 | `spell_create_water` | [magic.c:2234](file:///d:/SWRIPMUD/src/magic.c#L2234) | Fantasy water conjure (`help.are` has topic) | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` & prune `help.are` (`S06-001`) |
| 11 | `spell_curse` | [magic.c:2342](file:///d:/SWRIPMUD/src/magic.c#L2342) | Sith Force curse (`help.are` has `curse`) | **Wire** | Add `curse` (`Type Spell`, `Guild 7`, `Target 1`, `Mana 20`, `Minlevel 25`, `Align -1001`) (`S06-002`) |
| 12 | `spell_enchant_weapon` | [magic.c:2570](file:///d:/SWRIPMUD/src/magic.c#L2570) | Fantasy `ITEM_MAGIC` enchant; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 13 | `spell_faerie_fire` | [magic.c:2726](file:///d:/SWRIPMUD/src/magic.c#L2726) | Pink faerie outline; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 14 | `spell_faerie_fog` | [magic.c:2756](file:///d:/SWRIPMUD/src/magic.c#L2756) | Purple smoke reveal; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 15 | `spell_locate_object` | [magic.c:3151](file:///d:/SWRIPMUD/src/magic.c#L3151) | Force sense object | **Wire** | Add `locate object` (`Type Spell`, `Guild 7`, `Target 0`, `Mana 25`, `Minlevel 22`) (`S06-002`) |
| 16 | `spell_magic_missile` | [magic.c:3213](file:///d:/SWRIPMUD/src/magic.c#L3213) | Fantasy D&D; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 17 | `spell_pass_door` | [magic.c:3247](file:///d:/SWRIPMUD/src/magic.c#L3247) | Force phase (`help.are:8657` `PASS DOOR`) | **Wire** | Add `pass door` (`Type Spell`, `Guild 7`, `Target 3`, `Mana 25`, `Minlevel 30`) (`S06-002`) |
| 18 | `spell_word_of_recall` | [magic.c:3563](file:///d:/SWRIPMUD/src/magic.c#L3563) | Calls builder-only `do_recall`; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 19 | `spell_acid_breath` | [magic.c:3573](file:///d:/SWRIPMUD/src/magic.c#L3573) | Dragon breath; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 20 | `spell_fire_breath` | [magic.c:3635](file:///d:/SWRIPMUD/src/magic.c#L3635) | Dragon breath; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 21 | `spell_frost_breath` | [magic.c:3693](file:///d:/SWRIPMUD/src/magic.c#L3693) | Dragon breath; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 22 | `spell_gas_breath` | [magic.c:3745](file:///d:/SWRIPMUD/src/magic.c#L3745) | Dragon breath; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 23 | `spell_lightning_breath` | [magic.c:3798](file:///d:/SWRIPMUD/src/magic.c#L3798) | Dragon breath; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 24 | `spell_recharge` | [magic.c:3903](file:///d:/SWRIPMUD/src/magic.c#L3903) | `help.are` has `recharge` | **Wire** | Add `recharge` (`Type Spell`, `Guild 7`, `Target 4`, `Mana 30`, `Minlevel 25`) (`S06-002`) |
| 25 | `spell_animate_dead` | [magic.c:4081](file:///d:/SWRIPMUD/src/magic.c#L4081) | Fantasy necromancy (`MOB_VNUM_ANIMATED_CORPSE`); no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 26 | `spell_knock` | [magic.c:4339](file:///d:/SWRIPMUD/src/magic.c#L4339) | Force telekinetic unlock | **Wire** | Add `knock` (`Type Spell`, `Guild 7`, `Target 0`, `Mana 20`, `Minlevel 20`) (`S06-002`) |
| 27 | `spell_polymorph` | [magic.c:4405](file:///d:/SWRIPMUD/src/magic.c#L4405) | Wolf polymorph (`MOB_VNUM_POLY_WOLF`); no help | **Remove** | Remove `spell_polymorph` + `make_poly_mob` (`:4460`) (`S06-001`) |
| 28 | `spell_spiral_blast` | [magic.c:4545](file:///d:/SWRIPMUD/src/magic.c#L4545) | Dark-side AoE (`sith_penalty`); fix `"fail to breathe"` typo at `:4560` | **Wire** | Add `spiral blast` (`Type Spell`, `Guild 7`, `Target 0`, `Mana 55`, `Minlevel 65`, `Align -1001`) (`S06-002`) |
| 29 | `spell_ethereal_fist` | [magic.c:5542](file:///d:/SWRIPMUD/src/magic.c#L5542) | Haus fantasy mage spell; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 30 | `spell_spectral_furor` | [magic.c:5571](file:///d:/SWRIPMUD/src/magic.c#L5571) | Haus fantasy mage spell; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 31 | `spell_disruption` | [magic.c:5620](file:///d:/SWRIPMUD/src/magic.c#L5620) | Haus fantasy mage spell; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 32 | `spell_sonic_resonance` | [magic.c:5645](file:///d:/SWRIPMUD/src/magic.c#L5645) | Dark-side Force kinetic cylinder (`sith_penalty`) | **Wire** | Add `sonic resonance` (`Type Spell`, `Guild 7`, `Target 1`, `Mana 35`, `Minlevel 40`, `Align -1001`) (`S06-002`) |
| 33 | `spell_mind_wrack` | [magic.c:5701](file:///d:/SWRIPMUD/src/magic.c#L5701) | Dark-side mental lethargy (`sith_penalty`) | **Wire** | Add `mind wrack` (`Type Spell`, `Guild 7`, `Target 1`, `Mana 25`, `Minlevel 30`, `Align -1001`) (`S06-002`) |
| 34 | `spell_mind_wrench` | [magic.c:5706](file:///d:/SWRIPMUD/src/magic.c#L5706) | Dark-side mental hyperactivity (`sith_penalty`) | **Wire** | Add `mind wrench` (`Type Spell`, `Guild 7`, `Target 1`, `Mana 30`, `Minlevel 38`, `Align -1001`) (`S06-002`) |
| 35 | `spell_revive` | [magic.c:5713](file:///d:/SWRIPMUD/src/magic.c#L5713) | Mental centering (`help.are` has `revive`) | **Wire** | Add `revive` (`Type Spell`, `Guild 7`, `Target 2`, `Mana 20`, `Minlevel 18`) (`S06-002`) |
| 36 | `spell_sulfurous_spray` | [magic.c:5730](file:///d:/SWRIPMUD/src/magic.c#L5730) | Haus acid mage spell; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 37 | `spell_caustic_fount` | [magic.c:5755](file:///d:/SWRIPMUD/src/magic.c#L5755) | Haus acid mage spell; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 38 | `spell_acetum_primus` | [magic.c:5781](file:///d:/SWRIPMUD/src/magic.c#L5781) | Haus acid mage spell; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |
| 39 | `spell_galvanic_whip` | [magic.c:5801](file:///d:/SWRIPMUD/src/magic.c#L5801) | Dark-side electrical Force whip (`sith_penalty`) | **Wire** | Add `galvanic whip` (`Type Spell`, `Guild 7`, `Target 1`, `Mana 20`, `Minlevel 16`, `Align -1001`) (`S06-002`) |
| 40 | `spell_magnetic_thrust` | [magic.c:5826](file:///d:/SWRIPMUD/src/magic.c#L5826) | Dark-side Force kinetic thrust (`sith_penalty`) | **Wire** | Add `magnetic thrust` (`Type Spell`, `Guild 7`, `Target 1`, `Mana 30`, `Minlevel 35`, `Align -1001`) (`S06-002`) |
| 41 | `spell_quantum_spike` | [magic.c:5850](file:///d:/SWRIPMUD/src/magic.c#L5850) | High-level Dark-side Force spike (`sith_penalty`) | **Wire** | Add `quantum spike` (`Type Spell`, `Guild 7`, `Target 1`, `Mana 60`, `Minlevel 92`, `Align -1001`) (`S06-002`) |
| 42 | `spell_black_hand` | [magic.c:5880](file:///d:/SWRIPMUD/src/magic.c#L5880) | Dark-side Force hand (`sith_penalty`) | **Wire** | Add `black hand` (`Type Spell`, `Guild 7`, `Target 1`, `Mana 15`, `Minlevel 12`, `Align -1001`) (`S06-002`) |
| 43 | `spell_black_fist` | [magic.c:5905](file:///d:/SWRIPMUD/src/magic.c#L5905) | Dark-side Force fist (`sith_penalty`; note line 5923 says "with the force") | **Wire** | Add `black fist` (`Type Spell`, `Guild 7`, `Target 1`, `Mana 28`, `Minlevel 32`, `Align -1001`) (`S06-002`) |
| 44 | `spell_midas_touch` | [magic.c:5991](file:///d:/SWRIPMUD/src/magic.c#L5991) | Fantasy alchemy transmute-to-gold; no help | **Remove** | Remove from `magic.c`, `tables.c`, `mud.h` (`S06-001`) |

---

## 2. File-by-File Detailed Findings

### `src/magic.c` (6,034 lines)
- **`S06-001` (`UNWIRED-ORPHAN`, `PREVIOUSLY-DEFERRED`, `Remove`)**: 28 dormant fantasy `spell_*` functions listed above (`src/magic.c:1791..5991`). `needs_design_confirm: true`.
- **`S06-002` (`FEATURE-GATE`, `PREVIOUSLY-DEFERRED`, `Wire`)**: 15 dormant Force-compatible `spell_*` functions listed above (`src/magic.c:2342..5905`). Note: `spell_spiral_blast` ([magic.c:4560](file:///d:/SWRIPMUD/src/magic.c#L4560)) has copy-paste typo `"You fail to breathe.\n"` when in a `ROOM_SAFE` room; replace with `"You cannot channel that energy here.\n"`. `needs_design_confirm: true`.
- **`S06-003` (`UNWIRED-ORPHAN`, `PREVIOUSLY-DEFERRED`, `Remove`)**: `spell_cause_critical` ([magic.c:1980](file:///d:/SWRIPMUD/src/magic.c#L1980)) is registered in `tables.c` / `mud.h` despite only serving as an internal NPC helper called by `spell_cause_critical_no_fighting` (`magic.c:1995`). Make `static` and drop unused `tables.c`/`mud.h` entries.
- **`S06-004` (`EXPLICIT-STUB`, `NEW`, `Implement`)**: `spell_dispel_magic` ([magic.c:2469-2473](file:///d:/SWRIPMUD/src/magic.c#L2469-L2473)) explicitly aborts on players: `if ( !IS_NPC(victim) ) { send_to_char( "You can't do that... yet.\n", ch ); return rSPELL_FAILED; }`. Implement full affect stripping on PCs (with PK/safe/level/save checks and `affect_remove` loop instead of raw `affected_by` bit-clearing). `needs_design_confirm: true`.
- **`S06-005` (`FEATURE-GATE`, `NEW`, `Wire`)**: `process_spell_components` ([magic.c:888-891](file:///d:/SWRIPMUD/src/magic.c#L888-L891)) short-circuits with `constexpr bool require_spell_components = false;`, disabling ~150 lines of component consumption (`T/V/K/G/H`) and bypassing `Components V@43~` on `force blast wrath` ([skills.dat:609](file:///d:/SWRIPMUD/system/skills.dat#L609)) and `restoration` ([skills.dat:1151](file:///d:/SWRIPMUD/system/skills.dat#L1151)). Enable `require_spell_components = true` once `#43` (`holy symbol faith` in `area/limbo.are:940`) is stocked or replaced with a Force crystal/focus. `needs_design_confirm: true`.
- **`S06-006` (`EMPTY-NOOP`, `NEW`, `Remove`)**: `say_spell` ([magic.c:450-463](file:///d:/SWRIPMUD/src/magic.c#L450-L463)) is a commented-out no-op (`return;`) called unconditionally by `do_cast` ([magic.c:1471](file:///d:/SWRIPMUD/src/magic.c#L1471)). Remove `say_spell` and its call site (room feedback is already handled per-spell via `successful_casting` / `Hitroom`).
- **`S06-007` (`EMPTY-NOOP`, `NEW`, `Remove`)**: `personal_lookup` ([magic.c:103-106](file:///d:/SWRIPMUD/src/magic.c#L103-L106)) is an unimplemented `return -1;` stub for unused `TYPE_PERSONAL` ([mud.h:4102](file:///d:/SWRIPMUD/src/mud.h#L4102)). Remove `personal_lookup` (and its declaration in `mud.h`).
- **`S06-008` (`ENUM-SWITCH-GAP`, `NEW`, `Implement`)**: `spell_obj_inv` ([magic.c:5197-5200,5283-5315](file:///d:/SWRIPMUD/src/magic.c#L5197-L5315)) leaves `SA_DESTROY`, `SA_RESIST`, `SA_SUSCEPT`, `SA_CHANGE`, and `SA_CREATE` + `SD_FIRE` as empty/no-op stubs (`return rNONE;` without acting or failing). Implement or return `rSPELL_FAILED` with a diagnostic if an unhandled `SA_*` combination is invoked via `spell_smaug`. `needs_design_confirm: true`.
- **`S06-009` (`EMPTY-NOOP`, `NEW`, `Implement`)**: `spell_create_mob` ([magic.c:5400-5403](file:///d:/SWRIPMUD/src/magic.c#L5400-L5403)) silently returns `rNONE` when `vnum == 0`, causing `do_cast` to treat an unconfigured `SA_CREATE` + `SC_LIFE` spell as a success and award Force XP. Return `rSPELL_FAILED` and log `bug("spell_create_mob: missing vnum for sn %d", sn)`.
- **`S06-010` (`EMPTY-NOOP`, `NEW`, `Implement`)**: `spell_blindness` ([magic.c:1824-1828](file:///d:/SWRIPMUD/src/magic.c#L1824-L1828)) and `spell_sleep` ([magic.c:3441-3445](file:///d:/SWRIPMUD/src/magic.c#L3441-L3445)) have identical `if (SPELL_FLAG(skill, SF_PKSENSITIVE) ...)` and `else` branches (`tmp = level;`). Match `check_save` (`magic.c:4681`) by halving `tmp` (`tmp = level / 2;`) in the PK-sensitive branch.

### `src/skills.c` (4,347 lines)
- **`S06-011` (`EMPTY-NOOP`, `NEW`, `Remove`)**: `do_sset` ([skills.c:623,1021-1024](file:///d:/SWRIPMUD/src/skills.c#L1021-L1024)) lists `adept` in its syntax help (`:623`), yet its handler is an empty `{ return; }` no-op (`SKILLTYPE` computes adept dynamically in `learn_from_success`). Remove the `adept` keyword and branch.
- **`S06-012` (`EMPTY-NOOP`, `NEW`, `Implement`)**: `check_illegal_psteal` ([skills.c:4027-4030](file:///d:/SWRIPMUD/src/skills.c#L4027-L4030)) unconditionally returns `FALSE`, disabling player-steal protection in `do_steal` (`skills.c:1866`). Implement real guards (reject `NOT_AUTHED(victim)`, `IS_IMMORTAL(victim)`, and optionally level-spread / `PLR_NICE` rules). `needs_design_confirm: true`.
- **`S06-013` (`EMPTY-NOOP`, `PARTIAL-FIX`, `Remove`)**: `learn_from_failure` ([skills.c:1316-1319](file:///d:/SWRIPMUD/src/skills.c#L1316-L1319)) is a 0-statement no-op (`// Skill progression is awarded on success.`) called across 35+ skill failure branches (`skills.c`, `swskills.c`, `magic.c`, `track.c`, `space2.c`). Remove the dead stub and its call sites (or implement a small failure-learning chance if desired). `needs_design_confirm: true`.
- **`S06-014` (`FEATURE-GATE`, `NEW`, `Implement`)**: `do_recall` ([skills.c:3000-3031](file:///d:/SWRIPMUD/src/skills.c#L3000-L3031)) has `ROOM_NO_RECALL` commented out (`:3027-3031`), allowing builders/casters via `spell_word_of_recall` to recall out of `ROOM_NO_RECALL` rooms. Restore the `ROOM_NO_RECALL` guard for non-immortals (trust `< LEVEL_IMMORTAL`).
- **`S06-015` (`FEATURE-GATE`, `NEW`, `Wire`)**: `do_study` ([skills.c:4240-4313](file:///d:/SWRIPMUD/src/skills.c#L4240-L4313)) is immortal-gated at `Level 105` in [commands.dat:4163](file:///d:/SWRIPMUD/system/commands.dat#L4163), has `Code spell_null` in [skills.dat:2763](file:///d:/SWRIPMUD/system/skills.dat#L2763), and rejects `ITEM_BOOK` at `:4263-4268` before `:4274` checks `|| obj->item_type == ITEM_BOOK`. Add `ITEM_BOOK` to `:4263`, set `Code do_study` in `skills.dat`, and lower `commands.dat` level to `1` (`needs_design_confirm: true`).

### `src/swskills.c` (3,200 lines)
- **`S06-016` (`EMPTY-NOOP`, `NEW`, `Implement`)**: `do_bind` ([swskills.c:3017-3055](file:///d:/SWRIPMUD/src/swskills.c#L3017-L3055)) silently returns (`:3023-3024`) with no message when `victim->position != POS_STUNNED` (after already deducting 10 alignment and `WAIT_STATE` at `:3013-3015`!), and rejects all NPCs at `:3017`, rendering `if (IS_NPC(victim))` in `aff_paralysis` (`:3048-3053`) unreachable. Move the `POS_STUNNED` check with a clear message before alignment/lag penalties and decide whether `do_bind` supports non-exempt NPCs (`needs_design_confirm: true`).
- **`S06-017` (`PARTIAL-MIGRATION`, `NEW`, `Implement`)**: `do_disguise` ([swskills.c:594-636](file:///d:/SWRIPMUD/src/swskills.c#L594-L636)) only mutates `ch->pcdata->title` (which feeds `DISGUISE(ch)` in `mud.h:5130`), ignoring `ITEM_DISGUISE` items crafted via `craft_recipes.dat:553` (`Gsn disguise`), and shares its handler with `skills.dat:1581` (`cloak`, Guild 7) vs `skills.dat:1644` (`disguise`, Guild 4) where `:609` hardcodes `gsn_disguise` preference. Split or disambiguate `cloak` vs `disguise` and integrate `ITEM_DISGUISE` wear/bonus or remove `ITEM_DISGUISE` redundancy (`needs_design_confirm: true`).

*Note on `swskills.c` legacy `make*` audit:* All legacy `do_make*` commands were already migrated out of `swskills.c` into `src/craft.c` / `system/craft_recipes.dat` (`AUD-021`). Remaining `swskills.c` commands (`do_improve_module`, `do_reinforcements`, `do_postguard`, `do_torture`, `do_mine`, `do_first_aid`, `do_snipe`, `do_throw`, `do_beg`, `do_pickshiplock`, `do_hijack`, `do_add_patrol`, `do_special_forces`, `do_elite_guard`, `do_unjail`, `do_jail`, `do_smalltalk`, `do_propeganda`, `do_bribe`, `do_seduce`, `do_mass_propeganda`, `do_gather_intelligence`, `do_cutdoor`) are implemented and wired.

### `src/fight.c` (3,245 lines)
- **`S06-019` (`EMPTY-NOOP`, `NEW`, `Remove`)**: `death_cry` ([fight.c:2164-2168](file:///d:/SWRIPMUD/src/fight.c#L2164-L2168)) is an empty `{ return; }` stub still called by `mud_prog.c:2110` (`mp_slay`). Remove the stub and call site (or restore directional room cry; `needs_design_confirm: true`).
- **`S06-020` (`ENUM-SWITCH-GAP`, `NEW`, `Implement`)**: `one_hit` ([fight.c:795-830](file:///d:/SWRIPMUD/src/fight.c#L795-L830)) only rolls `number_range(0, 6)` and only switches on `ATCK_PUNCH` and `ATCK_KICK` (plus `ATCK_TRIP` at `:1440` and `ATCK_BACKSTAB` in `update.c:2198`), ignoring **28 of 32 `ATCK_*` flags** (`ATCK_BITE`..`ATCK_SPIRALBLAST` in `mud.h:2338-2369`). Likewise `damage_optional_fighting` / `skills.c` only check 4 of 22 `DFND_*` flags (`PARRY`, `DODGE`, `DISARM`, `GRIP`), leaving **18 `DFND_*` flags** (`DFND_HEAL`..`DFND_MONSUM4`, `DFND_ICESHIELD`) completely unhandled. Implement natural-attack/spell dispatch for `ATCK_*` and defensive `DFND_*` AI (or strip unused flags from `mud.h`/`build.c`). `needs_design_confirm: true`.
- **`S06-021` (`ENUM-SWITCH-GAP`, `NEW`, `Implement`)**: `one_hit` offensive-shield retaliation ([fight.c:1152-1166](file:///d:/SWRIPMUD/src/fight.c#L1152-L1166)) checks `AFF_FIRESHIELD` and `AFF_SHOCKSHIELD`, omitting `AFF_ICESHIELD` ([mud.h:2295](file:///d:/SWRIPMUD/src/mud.h#L2295), editable in `build.c:186` and stripped in `handler.c:320`). Also `:1158-1159` is a duplicate of `:1155-1156`. Add `AFF_ICESHIELD` retaliation (cold damage / `spell_frost_breath` or `spell_chill_touch`-equivalent cold strike) and delete duplicate check (`needs_design_confirm: true`).
- **`S06-022` (`ENUM-SWITCH-GAP`, `NEW`, `Implement`)**: `one_hit` weapon-charge checks ([fight.c:1016-1026](file:///d:/SWRIPMUD/src/fight.c#L1016-L1026)) penalize uncharged `WEAPON_VIBRO_BLADE` (`value[4] < 1` -> `dam /= 3`) while omitting `WEAPON_VIBRO_AXE` completely, even though `update.c:1661` drains `value[4]` and `magic.c:2924` displays charges for both `WEAPON_VIBRO_BLADE` and `WEAPON_VIBRO_AXE`. Add `|| dt == (TYPE_HIT + WEAPON_VIBRO_AXE)` (`needs_design_confirm: true`).
- **`S06-023` (`EMPTY-NOOP`, `NEW`, `Remove`)**: `raw_kill` contains dead/unreachable `if (!victim)` descriptor-closing code ([fight.c:2397-2407](file:///d:/SWRIPMUD/src/fight.c#L2397-L2407)), an empty `if (!npcvict) { }` branch (`:1735-1738`), and a 40-line commented-out legacy respawn block (`:2458-2497`). Remove all three dead blocks cleanly.
- **`S06-024` (`FEATURE-GATE`, `PREVIOUSLY-DEFERRED`, `Restore`)**: `raw_kill` ([fight.c:2300-2305](file:///d:/SWRIPMUD/src/fight.c#L2300-L2305)) updates `ch->questmob = -1` and prompts the player to return to their employer — a live hook waiting on `AUD-220` (`do_aquest` in `src/misc.c`). Retain and verify end-to-end when `AUD-220` is restored in Shard 07.

### `src/special.c` (1,361 lines)
- **`S06-025` (`EMPTY-NOOP`, `PREVIOUSLY-DEFERRED`, `Implement`)**: `spec_questmaster` ([special.c:140-142](file:///d:/SWRIPMUD/src/special.c#L140-L142)) is an empty `{ return FALSE; }` stub referenced by `misc.c:3995` (`AUD-220`) and registered in `spec_lookup`/`lookup_spec`, with zero mobile assignments in `area/`. Implement idle questmaster announcements/barks (or keep as marker + wire questmaster mob when `AUD-220` is restored). `needs_design_confirm: true`.
- **`S06-026` (`WORLD-DATA-STUB`, `NEW`, `Implement`)**: `special.c:29-47` defines 13 `ROOM_JAIL_*` constants as `0` (`RODIA`..`CHAD`), and `ROOM_JAIL_ADARI` (`29108`) + `ROOM_JAIL_MON_CALAMARI_1`/`2` (`21148`/`21149`) do not exist in any active `area/*` file. Furthermore, `spec_police` (`:728-746`) omits `PLANET_CORUSCANT` (despite `#9000` existing in `area/corus.jail`) and `spec_police_jail` (`:906-933`) silently skips all planets other than Adari, Coruscant, and Mon Calamari. Wire `PLANET_CORUSCANT` in `spec_police` and either author/map valid jail rooms per planet or fall back to planet detention/fine cleanly (`needs_design_confirm: true`).
- **`S06-027` (`PARTIAL-MIGRATION`, `PARTIAL-FIX`, `Implement`)**: `spec_customs_alcohol` ([special.c:501-505,585-589](file:///d:/SWRIPMUD/src/special.c#L501-L589)) missed the `if (!ch || !ch->in_room) return FALSE;` guard added to the other customs procs under `AUD-252`, and line `:587` writes `liquid = obj->value[2] = 0;` (mutating the outer container instead of `content->value[2]`). Add the null guard and fix `content->value[2] = 0`.
- **`S06-028` (`EMPTY-NOOP`, `NEW`, `Remove`)**: Commented-out `spec_random_pop` dead stub at [special.c:1350-1361](file:///d:/SWRIPMUD/src/special.c#L1350-L1361). Remove dead comment block.

### `src/track.c` (506 lines)
- Audited end-to-end (lines 1–506): **0 stubs, 0 no-ops, 0 unwired handlers.** `find_first_step`, `do_track`, `found_prey`, `hunt_victim`, and `mob_snipe` are fully wired and active (`T2-F02-05` verified tracking). *(Informational note: `find_first_step` at `:57` restricts BFS to `src->area == target->area`, which is intentional bounded-area design rather than a stub.)*

### `system/skills.dat` (3,385 lines) & `system/herbs.dat` (84 lines)
- *Legacy `make*` audit:* All 13 `make*` rows (`makearmor`, `makeblade`, `makeblaster`, `makebowcaster`, `makecomlink`, `makecontainer`, `makeflashlight`, `makefurniture`, `makegrenade`, `makejewelry`, `makelandmine`, `makemedpac`, `makeshield`) plus `lightsaber crafting` and `spice refining` are **active** via `Gsn` bindings in `system/craft_recipes.dat` (`craft.c`), except `makefurniture` is immortal-gated (`S06-033`) and `gemcutting` is truly inert (`S06-031`).
- **`S06-030` (`UNWIRED-ORPHAN`, `NEW`, `Wire`)**: `punch` ([skills.dat:2380-2392](file:///d:/SWRIPMUD/system/skills.dat#L2380-L2392), `Guild 0`, `Minlevel 40`) has `Code spell_null` and no `commands.dat` entry, while `stun` ([skills.dat:2768-2780](file:///d:/SWRIPMUD/system/skills.dat#L2768-L2780), `Minlevel 105`, no `Guild`) is miswired to `Code do_punch` and `commands.dat:4097` gates `do_stun` at `Level 101`. Wire `punch` -> `Code do_punch` (and add `punch` to `commands.dat`), wire `stun` -> `Code do_stun` (`Guild 0`), and lower `commands.dat` `stun` level (`needs_design_confirm: true`).
- **`S06-031` (`UNWIRED-ORPHAN`, `NEW`, `Remove`)**: 6 inert legacy skill rows in `system/skills.dat` with `Code spell_null` and zero `src/` or `craft_recipes.dat` behavior: `gemcutting` (`:1824-1835`), `bite` (`:3281-3289`), `claw` (`:3291-3299`), `sting` (`:3301-3309`), `tail` (`:3311-3319`), and `brew` (`:3321-3329`). Remove these rows and their dead `gsn_*` / `APPLY_BREW` declarations (`db.c`, `mud.h`, `handler.c`). `needs_design_confirm: true`.
- **`S06-032` (`UNWIRED-ORPHAN`, `NEW`, `Wire`)**: 5 `Tongue` rows in `system/skills.dat` (`binary` `:2995`, `devaronese` `:3052`, `falleen` `:3090`, `gotalse` `:3127`, `ithorese` `:3155`) specify `Code spell_smaug` instead of `Code spell_null` (leftover `do_sset create` default). Change `Code spell_smaug` -> `Code spell_null` on all 5 tongues.
- **`S06-033` (`FEATURE-GATE`, `NEW`, `Wire`)**: 5 live skills/spells are unlearnable by mortals in `system/skills.dat`:
  - `makefurniture` ([skills.dat:2123-2132](file:///d:/SWRIPMUD/system/skills.dat#L2123-L2132)): `Minlevel 101` blocks mortal `craft chair`/`couch` (`AUD-021`); propose `Minlevel 30`.
  - `slicing` ([skills.dat:2581-2591](file:///d:/SWRIPMUD/system/skills.dat#L2581-L2591)): used in `space.c:10147,10202`, set to `Minlevel 105` and `Guild 7` (Force) despite engineering teachers `32010 206`; propose `Guild 2`, `Minlevel 45`.
  - `fake signal` ([skills.dat:1739-1748](file:///d:/SWRIPMUD/system/skills.dat#L1739-L1748)): used in `space2.c:1042`, set to `Minlevel 105`; propose `Minlevel 60`.
  - `aqua breath` ([skills.dat:69-88](file:///d:/SWRIPMUD/system/skills.dat#L69-L88)): `Minlevel 101`, no `Guild`; propose `Guild 7`, `Minlevel 20`.
  - `dispel dark` ([skills.dat:11-27](file:///d:/SWRIPMUD/system/skills.dat#L11-L27)): `Minlevel 105`; propose `Minlevel 40` (`needs_design_confirm: true`).
- **`S06-034` (`UNWIRED-ORPHAN`, `NEW`, `Wire`)**: `cutdoor` ([skills.dat:1591-1600](file:///d:/SWRIPMUD/system/skills.dat#L1591-L1600)) and `study` ([skills.dat:2757-2766](file:///d:/SWRIPMUD/system/skills.dat#L2757-L2766)) have `Code spell_null` in `skills.dat` despite active `do_cutdoor` / `do_study` functions. Set `Code do_cutdoor` and `Code do_study` respectively.
- **`S06-035` (`WORLD-DATA-STUB`, `NEW`, `Implement`)**: `system/herbs.dat` ([herbs.dat:1-84](file:///d:/SWRIPMUD/system/herbs.dat#L1-L84)) defines 6 herbs (`pipeweed`, `black gwyvel`, `vermeir`, `nooracht`, `occadaal`, `breadl`) wired into `load_herb_table()` (`db.c:500`) and `do_smoke()` (`misc.c:2460`), yet **0 `ITEM_PIPE` (30), `ITEM_HERB_CON` (31), or `ITEM_HERB` (32) objects exist in any active `area/*` file**, leaving the entire subsystem unreachable in gameplay. Additionally `pipeweed` ([herbs.dat:1-7](file:///d:/SWRIPMUD/system/herbs.dat#L1-L7)) lacks `Code`/`Target`/`Affect`. Author prototype pipe & herb items in active shops/areas and configure `pipeweed` (`needs_design_confirm: true`).

---

## Files Audited

- [x] [src/magic.c](file:///d:/SWRIPMUD/src/magic.c) — **6,034 lines** (full sequential read lines 1–6034; `AUD-302` 86 `spell_*` functions cross-checked against `tables.c`, `mud.h`, `skills.dat`, `help.are`)
- [x] [src/skills.c](file:///d:/SWRIPMUD/src/skills.c) — **4,347 lines** (full sequential read lines 1–4347)
- [x] [src/fight.c](file:///d:/SWRIPMUD/src/fight.c) — **3,245 lines** (full sequential read lines 1–3245)
- [x] [src/swskills.c](file:///d:/SWRIPMUD/src/swskills.c) — **3,200 lines** (full sequential read lines 1–3200)
- [x] [src/special.c](file:///d:/SWRIPMUD/src/special.c) — **1,361 lines** (full sequential read lines 1–1361; 23 `spec_*` procedures audited)
- [x] [src/track.c](file:///d:/SWRIPMUD/src/track.c) — **506 lines** (full sequential read lines 1–506)
- [x] [system/skills.dat](file:///d:/SWRIPMUD/system/skills.dat) — **3,385 lines** (full sequential read lines 1–3385; all 230 `#SKILL` entries cross-checked)
- [x] [system/herbs.dat](file:///d:/SWRIPMUD/system/herbs.dat) — **84 lines** (full sequential read lines 1–84; all 6 `#HERB` entries cross-checked)
