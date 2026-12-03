# SWRIPMUD Master Stub & Unfinished Code Catalog

Complete canonical specification of all **252** verified findings (`STUB-001`..`STUB-252`) synthesized from Phase 1 Shards 01–09 and Phase 2 Adversarial Verifiers `10a-verify-code` & `10b-verify-world-e2e`. Zero deferrals.

## Subsystem Index

1. [Core Engine, DB & Persistence](#1-core-engine-db-persistence) (**19**)
2. [Networking, Telnet, GMCP & Comms](#2-networking-telnet-gmcp-comms) (**17**)
3. [OLC Engine & World Building](#3-olc-engine-world-building) (**17**)
4. [Crafting & Resource System](#4-crafting-resource-system) (**11**)
5. [World Tick, Staff Tools & MUDProg Engine](#5-world-tick-staff-tools-mudprog-engine) (**15**)
6. [Force Powers, Skills & Combat](#6-force-powers-skills-combat) (**34**)
7. [Gameplay, Quests, Economy & Clans](#7-gameplay-quests-economy-clans) (**23**)
8. [Space Systems, Transit & Planets](#8-space-systems-transit-planets) (**20**)
9. [World Areas, Resets & World MUDProgs](#9-world-areas-resets-world-mudprogs) (**31**)
10. [Help, System Config & Documentation](#10-help-system-config-documentation) (**12**)
11. [Build, Runtime Probe, Scanners & E2E Tests](#11-build-runtime-probe-scanners-e2e-tests) (**53**)

---

## 1. Core Engine, DB & Persistence (19 Findings)

### STUB-001: Synchronize 23-value sector_types enum with 14-entry movement_loss, sect_names, and sect_types tables
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `Critical` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S2-006` | **Prior Audit Ref:** None
- **Locations:** [src/mud.h:3180](file:///d:/SWRIPMUD/src/mud.h#L3180), [src/act_move.c:35](file:///d:/SWRIPMUD/src/act_move.c#L35)
- **Symbols:** `sector_types`, `SECT_MAX`, `movement_loss`, `sect_names`, `sect_types`, `SECT_INDUSTRIAL`, `SECT_WORLDCITY`, `SECT_LAVA`
- **Observed Behavior:** sector_types (mud.h:3180-3187) defines 23 values (SECT_INSIDE=0..SECT_LAVA=22, SECT_MAX=23) by inserting 9 new sectors (SECT_SPACE, SECT_WORLDCITY, SECT_INDUSTRIAL, SECT_OCEAN, SECT_WASTELAND, SECT_FROZEN, SECT_SWAMP, SECT_JUNGLE, SECT_LAVA), while movement_loss[SECT_MAX] (act_move.c:35-38) supplies only 14 legacy values and sect_names/sect_types (act_move.c:67-106) omit all 9 new sectors in legacy order (extended cross-shard by V1-002).
- **Why Unfinished:** New sector enum constants were inserted mid-enum in mud.h without updating the positional movement_loss[] array or flag_name tables in act_move.c, causing misindexed/zero movement costs for sector >= 2.
- **Fix Spec:** Expand movement_loss[SECT_MAX] in act_move.c:35-38 to exactly 23 entries aligned index-for-index with mud.h:3180-3187 (restoring original costs for legacy sectors and assigning explicit costs 1..10 for the 9 new sectors), and add all 9 sectors to sect_names and sect_types (act_move.c:67-106), coordinated with V1-002.

### STUB-002: Persist mob_index_data::perm_frc and obj_index_data::level across db.c boot and make_mobile/make_object
- **Class:** `PERSIST-GAP` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S2-013 (merged: S4-002, S4-005)` | **Prior Audit Ref:** None
- **Locations:** [src/mud.h:3444](file:///d:/SWRIPMUD/src/mud.h#L3444), [src/db.c:6725](file:///d:/SWRIPMUD/src/db.c#L6725), [src/olc2.c:471](file:///d:/SWRIPMUD/src/olc2.c#L471), [src/build.c:7243](file:///d:/SWRIPMUD/src/build.c#L7243)
- **Symbols:** `mob_index_data::perm_frc`, `obj_index_data::level`, `load_mobiles`, `load_objects`, `create_mobile`, `make_object`, `make_mobile`, `get_mobile_schema`, `get_object_schema`, `fold_area_file`
- **Observed Behavior:** Merged S2-013 + S4-002 + S4-005: (1) mob_index_data::perm_frc (mud.h:3444, editable via medit src/olc2.c:471,5929 and mset src/build.c:1965) is never written in fold_area_file (src/build.c:7243-7250), read in load_mobiles (src/db.c:1315-1342), or copied in create_mobile/make_mobile; (2) obj_index_data::level (mud.h:3773, editable in oedit src/olc2.c:391,3651) is never saved in fold_area_file (src/build.c:7300-7384) or parsed in load_objects (src/db.c:1544-1587); (3) make_object (db.c:6725-6752) drops value[4..5], layers, and level, while make_mobile (db.c:6836-6896) drops perm_frc, speaks, speaking, vip_flags, height, and weight.
- **Why Unfinished:** Object value[4..5]/layers/level and NPC perm_frc/OLC fields were added to structs and builders without updating make_object/make_mobile/create_mobile/area loaders.
- **Fix Spec:** 1) Add an 8th Force-affinity integer field (or versioned Z-mob extension defaulting to 0) in fold_area_file (src/build.c:7243-7250) and load_mobiles (src/db.c:1317-1323), and copy mob->perm_frc = pMobIndex->perm_frc in create_mobile(). 2) Persist non-zero pObjIndex->level via an optional 'L <level>' tag in fold_area_file (src/build.c:7360+) and load_objects (src/db.c:1623+). 3) Update make_object() (db.c:6725-6752) to copy value[0..5], layers, and level, and make_mobile() (db.c:6836-6896) to copy perm_frc, speaks, speaking, vip_flags, height, and weight.

### STUB-003: Persist pc_data::whoCloak, obj_data::blaster_setting, and PC height/weight in save.c
- **Class:** `PERSIST-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S2-017` | **Prior Audit Ref:** None
- **Locations:** [src/mud.h:3707](file:///d:/SWRIPMUD/src/mud.h#L3707), [src/save.c:727](file:///d:/SWRIPMUD/src/save.c#L727)
- **Symbols:** `pc_data::whoCloak`, `obj_data::blaster_setting`, `char_data::height`, `char_data::weight`, `fwrite_char`, `fread_char`, `fwrite_obj`, `fread_obj_versioned`
- **Observed Behavior:** pc_data::whoCloak (mud.h:3707, toggled in build.c:2746-2754), obj_data::blaster_setting (mud.h:3817, used in fight.c/player.c:844-854), and PC char_data::height/weight (defaulted to 72/180 in clear_char and editable on players via mset) are never written in fwrite_char/fwrite_obj or read in fread_char/fread_obj_versioned.
- **Why Unfinished:** Fields were added to runtime structs and gameplay/builder code without adding pfile KEY/fprintf persistence in save.c.
- **Fix Spec:** Write/read WhoCloak and PC Height/Weight in save.c:fwrite_char/fread_char (preserving 72/180 defaults for older pfiles), and write/read BlasterSetting on ITEM_WEAPON blaster objects in fwrite_obj/fread_obj_versioned.

### STUB-004: Complete retirement of half-removed AUD-102 wilderness flags and map stubs
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S2-001` | **Prior Audit Ref:** `AUD-102`
- **Locations:** [src/mud.h:3121](file:///d:/SWRIPMUD/src/mud.h#L3121), [src/db.c:819](file:///d:/SWRIPMUD/src/db.c#L819)
- **Symbols:** `PULSE_WILD`, `ROOM_WILDERNESS`, `ROOM_WILD_TEMP`, `ROOM_WILD_SITE_EDGE`, `ROOM_WILD_TRANSITION`, `EX_WILDERNESS`, `MAP_INDEX_DATA`, `first_map`, `get_map_index`, `init_maps`
- **Observed Behavior:** mud.h retains PULSE_WILD (line 854), ROOM_WILDERNESS..ROOM_WILD_TRANSITION (32..35, lines 3121-3125), EX_WILDERNESS (BV27, line 3173), and MAP_INDEX_DATA/get_map_index()/init_maps() (lines 7075-7084); db.c retains unpopulated first_map (line 98), commented /* init_maps ( ); */ (line 819), and 'M' MAP_DATA parsing (lines 2044-2060). Area scan found 0 rooms in area/*.are using 64-bit ROOM_WILD* or EX_WILDERNESS bits.
- **Why Unfinished:** AUD-102 removed incomplete WILDERNESS_* pointers from GameContext and room_index_data but deferred removing the accompanying room/exit flag bits, timing macro, and undefined map index loader API.
- **Fix Spec:** Delete PULSE_WILD, MAP_INDEX_DATA, first_map, get_map_index(), init_maps(), and db.c:819 commented call; replace ROOM_WILD* (32..35) and EX_WILDERNESS (BV27) with explicit _RESERVED slots in mud.h/tables/flag parsers only if binary/numeric compatibility is required, otherwise retire them alongside unused 'M' map lines after mapper confirmation.

### STUB-005: Retire commented-out load_production/load_depletion/load_supply stubs and dead area cargo arrays
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S2-014 (merged: S4-009)` | **Prior Audit Ref:** None
- **Locations:** [src/mud.h:3951](file:///d:/SWRIPMUD/src/mud.h#L3951), [src/db.c:2440](file:///d:/SWRIPMUD/src/db.c#L2440), [src/shops.c:629](file:///d:/SWRIPMUD/src/shops.c#L629), [src/build.c:8193](file:///d:/SWRIPMUD/src/build.c#L8193)
- **Symbols:** `load_production`, `load_depletion`, `load_supply`, `area_data::production`, `area_data::depletion`, `area_data::supply`, `area_update`, `do_astat`, `do_aset`, `do_buy`, `do_sell`
- **Observed Behavior:** Merged S2-014 + S4-009 (correcting S4-009's false db.c active-parser premise per 10a-verify-code.md): load_production, load_depletion, and load_supply (db.c:2440-2557) have all parsing commented out (/* Replaced by new cargo system - DV 3-24-04 */) so #PRODUCTION/#DEPLETION/#SUPPLY sections (db.c:7063-7065) are no-ops and fold_area_file omits them, yet mud.h:3951-3953 retains production[8]/depletion[8]/supply[8], db.c:2796-2799 (area_update) decays supply, build.c:8193-8201,8495-8541 (do_astat/do_aset) still inspect/edit them, and shops.c:629-649,735,941-978 (ITEM_CARGO buy/sell) still read/mutate them.
- **Why Unfinished:** Legacy area-level cargo system was replaced by planet cargo and commented out in db.c without removing the loader functions, #AREA dispatch entries, or area_data arrays.
- **Fix Spec:** Proposed default: remove load_production/load_depletion/load_supply, db.c:7063-7065 dispatch branches, area_data::production/depletion/supply (mud.h:3951-3953), area_update supply logic (db.c:2796-2799), do_astat/do_aset cargo arrays (build.c:8193,8495), and legacy area-supply ITEM_CARGO math in shops.c:629-649,735,941-978 (unless area-level cargo trading is restored with #PRODUCTION/#DEPLETION/#SUPPLY serialization in fold_area_file and db.c).

### STUB-006: Clean up no-op set_alarm(), empty call_to_stop(), and raw stderr DEBUG prints in save.c
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S2-018` | **Prior Audit Ref:** None
- **Locations:** [src/save.c:2811](file:///d:/SWRIPMUD/src/save.c#L2811), [src/db.c:3752](file:///d:/SWRIPMUD/src/db.c#L3752), [src/mud.h:6796](file:///d:/SWRIPMUD/src/mud.h#L6796)
- **Symbols:** `set_alarm`, `call_to_stop`, `fread_char`
- **Observed Behavior:** set_alarm(long) (save.c:2811-2815, called 17 times in comm.c) comments out alarm(seconds) and returns immediately; call_to_stop() (save.c:594-597, called at db.c:3752) is an empty ';' debugger trap; fread_char() emits 4 raw fprintf(stderr, "DEBUG: flags read = %d\r\n", legacy) prints (save.c:1831,1940,2091,2128).
- **Why Unfinished:** Porting/BitSet debugging scaffolding and commented-out POSIX alarm code remained in save.c after debugging.
- **Fix Spec:** Delete call_to_stop() across save.c/db.c/mud.h and remove the 4 fprintf(stderr,"DEBUG: ...") lines in fread_char; for set_alarm(), either restore POSIX alarm() behind #ifndef _WIN32 (for Unix hang protection) or remove the dead watchdog and its 17 comm.c calls.

### STUB-007: Remove SKILL_MAX sentinel from skill_tname[] and make tables.c .dat writes atomic
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S2-020` | **Prior Audit Ref:** None
- **Locations:** [src/tables.c:57](file:///d:/SWRIPMUD/src/tables.c#L57), [src/tables.c:1516](file:///d:/SWRIPMUD/src/tables.c#L1516)
- **Symbols:** `skill_tname`, `fwrite_skill`, `save_skill_table`, `save_herb_table`, `save_socials`, `save_commands`
- **Observed Behavior:** skill_tname[] exposes { SKILL_MAX, "Max" } as a valid flag_name entry (tables.c:57), which fwrite_skill (line 1430) uses as fallback when saving; additionally save_skill_table, save_herb_table, save_socials, and save_commands (tables.c:1516,1542,1569,1630) overwrite system/*.dat directly with fopen(..., "w") rather than atomic temp-file + rename.
- **Why Unfinished:** AUD-243 removed other exposed *_MAX sentinels but missed skill_tname[SKILL_MAX], and table savers were not updated to use save.c's atomic write pattern.
- **Fix Spec:** Remove { SKILL_MAX, "Max" } from skill_tname[] (tables.c:57) and validate skill->type < SKILL_MAX in fwrite_skill; route save_skill_table/save_herb_table/save_socials/save_commands through an atomic temp-file + rename helper matching save.c.

### STUB-008: Remove or calibrate unfinished lck_app[26] and all-zero frc_app[26] attribute tables
- **Class:** `EXPLICIT-STUB` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S2-021` | **Prior Audit Ref:** None
- **Locations:** [src/const.c:551](file:///d:/SWRIPMUD/src/const.c#L551), [src/mud.h:5209](file:///d:/SWRIPMUD/src/mud.h#L5209)
- **Symbols:** `lck_app`, `frc_app`, `lck_app_type`, `frc_app_type`
- **Observed Behavior:** lck_app[26] carries TODO comment /* Have to fix this up - not exactly sure how it works (Scryn) */ with uncalibrated descending values (+60 to -120, const.c:551-580), and frc_app[26] has { 0 } for all 26 entries (const.c:582-610); neither table has any caller in src/*.c.
- **Why Unfinished:** Luck and Force bonus tables were sketched for SWR stat modifiers but never calibrated or integrated into skill/combat formulas.
- **Fix Spec:** Remove lck_app, frc_app, lck_app_type, and frc_app_type from const.c and mud.h (lines 1286-1294,5209-5210), unless design elects to calibrate positive Luck/Force bonus progressions and wire them into Force/crit/loot rolls.

### STUB-009: Clean up npc_race -NPC placeholders and 31 dummy r60..r90 slots in const.c
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S2-022` | **Prior Audit Ref:** `AUD-243`
- **Locations:** [src/const.c:300](file:///d:/SWRIPMUD/src/const.c#L300), [src/const.c:318](file:///d:/SWRIPMUD/src/const.c#L318)
- **Symbols:** `npc_race`
- **Observed Behavior:** npc_race[] (const.c:253-350) still retains placeholder entries 43 "Gand-NPC" (line 300) and 59 "Noghri-NPC" (line 316) alongside playable races, plus 31 dummy placeholder slots { 60, "r60" } .. { 90, "r90" } (lines 318-348).
- **Why Unfinished:** AUD-243 fixed sentinel/table formatting while leaving unimplemented NPC race expansion slots r60..r90 and *-NPC placeholders intact.
- **Fix Spec:** Scan area/*.are mobs for race indices >= 60 and indices 43/59; replace unused r60..r90 slots by shrinking MAX_NPC_RACE to 60 (or naming real Star Wars species if mobs reference them) and unify Gand-NPC/Noghri-NPC labels.

### STUB-010: Remove dead entity struct fields (special_skills, openedtourney, mobthac0, rent)
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S2-011` | **Prior Audit Ref:** None
- **Locations:** [src/mud.h:3411](file:///d:/SWRIPMUD/src/mud.h#L3411), [src/db.c:1286](file:///d:/SWRIPMUD/src/db.c#L1286)
- **Symbols:** `mob_index_data::mobthac0`, `char_data::mobthac0`, `pc_data::special_skills`, `pc_data::openedtourney`, `obj_index_data::rent`
- **Observed Behavior:** pc_data::special_skills[5] (mud.h:3698) and pc_data::openedtourney (mud.h:3702) have 0 references in src/*.c; mob_index_data::mobthac0 (mud.h:3411 /* Unused */) and char_data::mobthac0 (mud.h:3580) are only read/zeroed/copied (db.c:1286,2918,6823,6867; handler.c:3335); obj_index_data::rent (mud.h:3784) is read as /* unused */ at db.c:1586.
- **Why Unfinished:** Legacy SMAUG/arena fields were left in core structs with zero active combat, quest, or persistence consumers.
- **Fix Spec:** Remove special_skills[5] and openedtourney from pc_data (mud.h:3698,3702); remove mobthac0 (keeping dummy sscanf field skip in db.c:1286 & fold_area if area schema stays fixed) and document or drop unused obj_index_data::rent storage.

### STUB-011: Remove stale/undefined mud.h prototypes, duplicate declarations, #if 0, and phantom file headers
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S2-012` | **Prior Audit Ref:** None
- **Locations:** [src/mud.h:5214](file:///d:/SWRIPMUD/src/mud.h#L5214)
- **Symbols:** `attack_table`, `requip_char`, `reboot_check`, `oprog_random_trigger`, `SHIP_DIR`, `first_spaceobject`
- **Observed Behavior:** mud.h declares undefined extern char * const attack_table[13] (line 5214), misspelled undefined requip_char (line 6807 vs re_equip_char at save.c:107), #if 0 void reboot_check(char *arg) (lines 6850-6852), phantom headers /* request.c */ (line 6790) and /* newscore.c */ (line 6875), unused #define CO/DE macros (lines 6140-6141), and duplicates first_spaceobject/last_spaceobject (lines 5305-5306,5325-5326), SHIP_DIR (lines 6074,6083), and oprog_random_trigger (lines 7104-7105).
- **Why Unfinished:** Header cleanups left orphaned declarations from removed modules, renamed functions, and copy-paste duplicate externs/defines.
- **Fix Spec:** Delete undefined declarations attack_table[13], requip_char, #if 0 reboot_check(char*), phantom /* request.c */ and /* newscore.c */ comments, unused CO/DE macros, and duplicate first_spaceobject/last_spaceobject/SHIP_DIR/oprog_random_trigger lines in mud.h.

### STUB-012: Remove db.c dead no-ops: tail_chain(), fake 'Initializing request pipe' log, and duplicate RANGES branch
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S2-015` | **Prior Audit Ref:** None
- **Locations:** [src/db.c:505](file:///d:/SWRIPMUD/src/db.c#L505), [src/db.c:8051](file:///d:/SWRIPMUD/src/db.c#L8051)
- **Symbols:** `boot_db`, `load_area_file`, `tail_chain`
- **Observed Behavior:** boot_db() logs "Initializing request pipe" (db.c:505) while opening no pipe; load_area_file() checks "RANGES" twice (db.c:7062,7066); tail_chain(GameContext*) (db.c:8051-8054) is an empty return; stub called at 7 locations.
- **Why Unfinished:** Diku/SMAUG tail_chain() no-op, deleted request.c boot log, and copy-pasted RANGES check were left in db.c.
- **Fix Spec:** Remove db.c:505 log_string("Initializing request pipe"), delete duplicate db.c:7066 "RANGES" check, and remove tail_chain() plus its declaration in mud.h:6474 and 7 no-op call sites (fight.c, interp.c, mud_comm.c, skills.c, update.c).

### STUB-013: Wire or prune implemented builder commands do_vnums and do_newzones missing from system/commands.dat
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Scanner`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S2-016` | **Prior Audit Ref:** `AUD-090`
- **Locations:** [src/db.c:7354](file:///d:/SWRIPMUD/src/db.c#L7354), [src/tables.c:481](file:///d:/SWRIPMUD/src/tables.c#L481), [src/mud.h:5703](file:///d:/SWRIPMUD/src/mud.h#L5703)
- **Symbols:** `do_vnums`, `do_newzones`
- **Observed Behavior:** do_vnums and do_newzones are defined in db.c:7354-7420, declared in mud.h:5703,5850, and registered in tables.c:481,727,1187,1368, yet command_skill_help_matrix.json confirms neither command exists in system/commands.dat.
- **Why Unfinished:** Command implementations and tables.c bindings exist in C++, but corresponding command table records were never added to (or were removed from) system/commands.dat.
- **Fix Spec:** Add vnums and newzones immortal command entries (plus help.are entries) to system/commands.dat, or remove do_vnums/do_newzones from db.c, tables.c, and mud.h if superseded by vassign and zones.

### STUB-014: Remove dead orphan write_char_mobile/read_char_mobile (and leaked fread_mobile result) in save.c
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S2-019` | **Prior Audit Ref:** None
- **Locations:** [src/save.c:3416](file:///d:/SWRIPMUD/src/save.c#L3416)
- **Symbols:** `write_char_mobile`, `read_char_mobile`
- **Observed Behavior:** write_char_mobile (save.c:3416-3438) and read_char_mobile (save.c:3443-3460) have zero callers in src/*.c; read_char_mobile comments out CHAR_DATA *mob (line 3446) and discards fread_mobile(game, fp)'s returned pointer (line 3456).
- **Why Unfinished:** Legacy standalone pet file helpers were never hooked up or cleaned up after pet saving moved inline into pfiles.
- **Fix Spec:** Remove the local declarations (save.c:68-69) and definitions of write_char_mobile and read_char_mobile (save.c:3416-3460).

### STUB-015: Remove commented attack_table[13], dead SKILL/SLOT/LI macros, and duplicate 'stab' in const.c
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S2-024` | **Prior Audit Ref:** None
- **Locations:** [src/const.c:664](file:///d:/SWRIPMUD/src/const.c#L664), [src/const.c:682](file:///d:/SWRIPMUD/src/const.c#L682)
- **Symbols:** `obj_attack_table`, `attack_table`, `SLOT`
- **Observed Behavior:** obj_attack_table (const.c:664-680) uses duplicate "stab" for both WEAPON_VIBRO_BLADE and WEAPON_BLADE; attack_table[13] (lines 682-690) is commented out; dead AM..AA, SLOT(n), and #undef LI macros (lines 27-34, 693-709) remain from removed hardcoded skill_table.
- **Why Unfinished:** Skill table externalization into system/skills.dat and weapon verb migration to flag_name left dead preprocessor macros and commented attack_table blocks behind.
- **Fix Spec:** Delete commented attack_table[13] (const.c:682-690) and dead AM..AA/SLOT/LI macros (const.c:27-34,693-709); distinguish WEAPON_VIBRO_BLADE vs WEAPON_BLADE attack verb in obj_attack_table if distinct combat messages are desired.

### STUB-016: Finish AUD-303 GameContext encapsulation of global world, persistence, table, and string-hash state
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `L` | **Design Confirm:** No
- **Source Provenance:** `S2-002` | **Prior Audit Ref:** `AUD-303`
- **Locations:** [src/mud.h:952](file:///d:/SWRIPMUD/src/mud.h#L952), [src/db.c:71](file:///d:/SWRIPMUD/src/db.c#L71), [src/save.c:47](file:///d:/SWRIPMUD/src/save.c#L47), [src/tables.c:42](file:///d:/SWRIPMUD/src/tables.c#L42), [src/hashstr.c:46](file:///d:/SWRIPMUD/src/hashstr.c#L46)
- **Symbols:** `GameContext`, `sysdata`, `first_char`, `quitting_char`, `loading_char`, `saving_char`, `skill_table`, `herb_table`, `string_hash`
- **Observed Behavior:** GameContext (mud.h:952-958) encapsulates only system_data sysdata; world lists and index hashes (mud.h:5305-5328, db.c:71-145), player I/O state (save.c:47 quitting_char/loading_char/saving_char), skill/herb registries (tables.c:42-46 where save/load functions ignore GameContext *game), and hashstr.c:46 string_hash[STR_HASH_SIZE] remain process globals.
- **Why Unfinished:** AUD-303 began threading GameContext *game through function signatures while leaving the actual mutable state in global variables.
- **Fix Spec:** Move first_*/last_* entity lists, index hash buckets, save.c I/O tracking pointers, skill_table/herb_table/top_sn/top_herb, and string_hash pool into GameContext-owned state, and update db.c/save.c/tables.c/hashstr.c to read/write via game instead of globals.

### STUB-017: Complete remaining integer-bitmask to FLAG_SET BitSet migrations documented in mud.h
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `L` | **Design Confirm:** No
- **Source Provenance:** `S2-007` | **Prior Audit Ref:** None
- **Locations:** [src/mud.h:298](file:///d:/SWRIPMUD/src/mud.h#L298)
- **Symbols:** `FLAG_SET`
- **Observed Behavior:** FLAG SYSTEM STATUS banner (mud.h:298-333) explicitly notes that multiple flag fields (area_data.flags, race_type.affected, exit_data.exit_info, char/mob attacks/defenses/xflags) remain unconverted integer bitmasks alongside migrated FLAG_SET fields.
- **Why Unfinished:** BitSet migration stopped partway after converting room, act, player, objflags, wear_flags, and RIS bitsets.
- **Fix Spec:** Convert remaining unconverted flag bitmasks listed in mud.h:298-333 (exit_data::exit_info, area_data::flags, char_data/mob_index_data xflags/attacks/defenses) to FLAG_SET with legacy int_to_bitset load shims in db.c/save.c, then delete the WIP banner.

### STUB-018: Reconcile race_table language mismatches (Dug/Gran/Selonian/LANG_DROID) and Firrerreo mana comment drift
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S2-023` | **Prior Audit Ref:** `AUD-091`
- **Locations:** [src/const.c:111](file:///d:/SWRIPMUD/src/const.c#L111), [src/mud.h:1395](file:///d:/SWRIPMUD/src/mud.h#L1395)
- **Symbols:** `race_table`, `LANG_DROID`
- **Observed Behavior:** In const.c:race_table, Dug (line 124) and Gran (line 133) default to LANG_HUTT, Selonian (line 130) defaults to LANG_COMMON, all 8 droid playable races default to LANG_BINARY leaving LANG_DROID (mud.h:1395) unused in race_table, and Firrerreo comment (line 112) claims "+1500 mana" while table entry (line 111) grants +1000.
- **Why Unfinished:** AUD-091 fixed runtime boot/GSN crashes without reconciling racial language placeholders and stale Firrerreo mana comments.
- **Fix Spec:** Update the Firrerreo comment at const.c:112 to +1000 (or change mana bonus to +1500 per design) and assign racial/droid languages consistently once design confirms whether Dug/Gran/Selonian/Droid races should switch from LANG_HUTT/LANG_COMMON/LANG_BINARY.

### STUB-019: Clean up unused EX_SWIM and EX_RES1..4 exit constants (retaining WEAR_RESERVED ABI guard)
- **Class:** `FEATURE-GATE` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S2-010` | **Prior Audit Ref:** None
- **Locations:** [src/mud.h:3150](file:///d:/SWRIPMUD/src/mud.h#L3150)
- **Symbols:** `EX_SWIM`, `EX_RES1`, `EX_RES2`, `EX_RES3`, `EX_RES4`
- **Observed Behavior:** EX_SWIM (BV04, mud.h:3150) and EX_RES1..EX_RES4 (mud.h:3155-3161) have zero gameplay consumers. (Per 10a-verify-code.md, WEAR_RESERVED=24 at mud.h:3200-3206 is rejected as a stub claim because it is an intentional AUD-168 ABI slot guard for WEAR_DISGUISE=25.)
- **Why Unfinished:** Reserved EX_SWIM and EX_RES1..EX_RES4 exit constants remain in mud.h and build.c:113 without implemented movement semantics.
- **Fix Spec:** Remove unused EX_SWIM and EX_RES1..EX_RES4 from mud.h:3150-3161 (preserving bit-position slots in ex_flags[] at build.c:113 only if persisted .are exit bit indices depend on them); leave WEAR_RESERVED=24 intact as an ABI compatibility guard.

---

## 2. Networking, Telnet, GMCP & Comms (17 Findings)

### STUB-020: Populate empty boards/boards.txt manifest for 38 placed world board/mail terminals
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S03-001` | **Prior Audit Ref:** `AUD-029`
- **Locations:** [boards/boards.txt:1](file:///d:/SWRIPMUD/boards/boards.txt#L1), [src/boards.c:1455](file:///d:/SWRIPMUD/src/boards.c#L1455)
- **Symbols:** `load_boards`, `find_board`
- **Observed Behavior:** boards/boards.txt contains only '$' so load_boards() loads 0 boards (first_board == NULL), causing all 38 board/mail terminal instances reset across 17 active areas (VNUMs 38, 90, 106, 1804, 6615, 7312, 10414, 11601, 32201) to fail with 'There is no bulletin board here to look at.' or 'There is no mail facility here.'
- **Why Unfinished:** AUD-029 guarded the empty '$' sentinel against creating a phantom board, leaving boards/boards.txt unpopulated with no board definitions or .brd files.
- **Fix Spec:** Populate boards/boards.txt with entries for placed VNUMs: mail.brd (Vnum 38, Type 1 BOARD_MAIL, Read 0, Post 0, Remove 103, Max_posts 100), suggestions.brd (Vnum 90, Type 0, Read 0, Post 0, Remove 103), multiplay.brd (Vnum 106, Type 0, Read 103, Post 103, Remove 104), xfs_msg.brd (Vnum 1804, Type 0, Read 0, Post 0, Remove 103), hunters.brd (Vnum 6615, Type 0, Read 0, Post 0, Remove 103), mall_ideas.brd (Vnum 7312, Type 0, Read 0, Post 0, Remove 103), academy.brd (Vnum 10414, Type 0, Read 0, Post 0, Remove 103), detention.brd (Vnum 11601, Type 0, Read 102, Post 102, Remove 104), and galactic_net.brd (Vnum 32201, Type 0, Read 0, Post 0, Remove 103).

### STUB-021: Wire CHANNEL_MUSIC and CHANNEL_QUEST into channel_table[]
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S03-002` | **Prior Audit Ref:** None
- **Locations:** [src/act_comm.c:1037](file:///d:/SWRIPMUD/src/act_comm.c#L1037), [src/act_comm.c:1052](file:///d:/SWRIPMUD/src/act_comm.c#L1052)
- **Symbols:** `do_music`, `do_quest`, `channel_table`, `get_channel_info`, `talk_channel`
- **Observed Behavior:** do_music and do_quest are wired in tables.c and system/commands.dat and call talk_channel() with CHANNEL_MUSIC and CHANNEL_QUEST, but neither channel is present in channel_table[] (act_comm.c:82-180), so get_channel_info() returns NULL and both commands silently do nothing.
- **Why Unfinished:** Channel consolidation into channel_table[] omitted CHANNEL_MUSIC and CHANNEL_QUEST even though their enum bits, commands, and do_channels toggles remained active.
- **Fix Spec:** Add CHANNEL_MUSIC (name "music", color AT_GOSSIP, no_scramble=false, use_drunk=true, uses_verb=true, self_fmt="You %s in %s, '%s'\n", other_fmt="$n %ss in $l, '$t'") and CHANNEL_QUEST (name "quest", color AT_GOSSIP, no_scramble=true, prefix_fmt="&z&Y(&WQuest&Y)&W", other_fmt="$n&Y: $t", use_act_to_char=true) rows to channel_table[] in src/act_comm.c.

### STUB-022: Unpopulated DESCRIPTOR_DATA::hostip passed unchecked to %s in act_wiz.c:do_users
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `V1-003` | **Prior Audit Ref:** None
- **Locations:** [src/comm.c:1068](file:///d:/SWRIPMUD/src/comm.c#L1068), [src/act_wiz.c:4173](file:///d:/SWRIPMUD/src/act_wiz.c#L4173)
- **Symbols:** `new_descriptor`, `do_users`, `descriptor_data::hostip`
- **Observed Behavior:** new_descriptor() (comm.c:1050-1105) zero-initializes dnew and never populates dnew->hostip anywhere in src/, whereas do_users() (act_wiz.c:4165-4173) passes td->hostip directly to str_printf(" %3d| %2d|%4d|%6d| %s@%s ", ..., td->hostip) without a NULL guard (unlike do_whois at act_info.c:4461 which guards hostip ? hostip : "(unknown)").
- **Why Unfinished:** Cross-module gap between comm.c descriptor creation (tracked in S03-011) and act_wiz.c:do_users formatting.
- **Fix Spec:** Populate dnew->hostip via inet_ntop()/STRALLOC in src/comm.c:new_descriptor() and guard td->hostip ? td->hostip : "(unknown)" in src/act_wiz.c:4173.

### STUB-023: Implement numeric start offset for mail list and fix mail vote/trust guards in do_note
- **Class:** `EXPLICIT-STUB` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S03-004` | **Prior Audit Ref:** None
- **Locations:** [src/boards.c:530](file:///d:/SWRIPMUD/src/boards.c#L530)
- **Symbols:** `do_note`
- **Observed Behavior:** Running 'mail list <number>' hits an explicit stub at boards.c:532-536 ('You cannot use a list number (at this time) with mail.'); 'mail vote' lacks an !IS_MAIL check (boards.c:694); and mail list/read use '>' read_all_mail (boards.c:583, 663) while the empty check uses '<' (boards.c:575).
- **Why Unfinished:** Mail list numeric offset filtering was stubbed out and IS_MAIL boundary checks remained incomplete.
- **Fix Spec:** Support first_list >= 1 in the IS_MAIL branch of src/boards.c:do_note by incrementing vnum for visible messages and displaying entries with vnum >= first_list; change '>' to '>=' at boards.c:583 and 663; reject 'vote' when IS_MAIL is true.

### STUB-024: Expand gmcp.c packages beyond initial Core/4-package subset and drop dead comments
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `L` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S03-006` | **Prior Audit Ref:** `AUD-269, AUD-270`
- **Locations:** [src/gmcp.c:111](file:///d:/SWRIPMUD/src/gmcp.c#L111), [src/gmcp.c:287](file:///d:/SWRIPMUD/src/gmcp.c#L287)
- **Symbols:** `gmcp_modules`, `build_room_info`, `build_char_status`, `gmcp_core_hello`
- **Observed Behavior:** gmcp_modules[] (gmcp.c:111-121) handles only 5 Core.* modules ('/* future modules go here */'), lines 39-64 list unimplemented Char/Combat/Ship/Room packages, Room.Info (gmcp.c:287-298) emits only num/name/rentship/serinstop (no area, sector, exits, or flags), Client.Name/Client.Version cached in gmcp_core_hello are never read, and lines 896 and 920 contain commented-out gmcp_send_from_cache calls.
- **Why Unfinished:** GMCP implementation stopped after initial Core, Char.Vitals/Status/Stats, and minimal Room.Info scaffolding.
- **Fix Spec:** Add area, sector, and exits map to build_room_info/gmcp_evt_room_change; add Char.Affects, Combat.Target, and Ship.Status emitters gated by gmcp_is_subscribed; register Core.Goodbye in gmcp_modules[]; remove commented calls at gmcp.c:896,920 (and unused gmcp_subs in mud.h).

### STUB-025: Fix TELOPT_MSSP registration, remove dead TS_DO ECHO/NAWS arms, and wire TTYPE capability flags
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `PARTIAL-FIX` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S03-007` | **Prior Audit Ref:** `AUD-203, AUD-204`
- **Locations:** [src/comm.c:1515](file:///d:/SWRIPMUD/src/comm.c#L1515), [src/comm.c:1894](file:///d:/SWRIPMUD/src/comm.c#L1894)
- **Symbols:** `telopt`, `is_known_telopt`, `telnet_process`, `telnet_policy`
- **Observed Behavior:** TELOPT_MSSP (70) is missing from telopt() and is_known_telopt() (comm.c:1515-1592); TS_DO has unreachable TELPOLICY_ACCEPT branches for TELOPT_ECHO (1894-1904) and TELOPT_NAWS (1958-1964) that telnet_policy() always rejects/ignores; and TTYPE capability flags (client_type, client_name, terminal_type, supports_256color, supports_truecolor, supports_utf8, supports_ansi) are populated at lines 2086-2146 but never read anywhere in src/.
- **Why Unfinished:** Telnet suboption state machine hardening left policy/switch inconsistencies and write-only TTYPE capability flags.
- **Fix Spec:** Add TELOPT_MSSP cases to telopt() and is_known_telopt() in src/comm.c; remove dead TELPOLICY_ACCEPT arms for TELOPT_ECHO and TELOPT_NAWS in TS_DO (lines 1894-1904, 1958-1964); wire TTYPE terminal_type/client_name/supports_utf8/supports_ansi into descriptor defaults/diagnostics (or remove unused 256color/truecolor flags if 16-color SGR remains standard).

### STUB-026: Replace hourly player_count and placeholder MSSP metadata in send_mssp()
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S03-008` | **Prior Audit Ref:** `AUD-040`
- **Locations:** [src/comm.c:7066](file:///d:/SWRIPMUD/src/comm.c#L7066), [src/comm.c:6244](file:///d:/SWRIPMUD/src/comm.c#L6244)
- **Symbols:** `send_mssp`, `whocount`, `player_count`
- **Observed Behavior:** new_descriptor notes '// Temporary for testing MSSP' (comm.c:1251); send_mssp() emits PLAYERS from player_count (comm.c:7086), which is only updated hourly in whocount() (comm.c:6244-6255) and stays 0 for the first hour after boot; and send_mssp() hardcodes "SWRIP2", "swrip.net", "Closed Beta", "2001?", "https://swrip.com", and "darrik@swrip.net" (comm.c:7100-7141).
- **Why Unfinished:** MSSP emitter was left with temporary testing literals and a stale hourly counter.
- **Fix Spec:** Compute live online player count directly in send_mssp() from active descriptors (CON_PLAYING/CON_EDITING); read NAME from sysdata->mud_name; confirm and configure STATUS, CREATED, HOSTNAME, WEBSITE, and CONTACT fields.

### STUB-027: Fix OLC/craft/alias hook ordering, raw argument in SUB_CRAFT_MENU, and dead code in interp.c
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S03-014` | **Prior Audit Ref:** None
- **Locations:** [src/interp.c:103](file:///d:/SWRIPMUD/src/interp.c#L103), [src/interp.c:459](file:///d:/SWRIPMUD/src/interp.c#L459)
- **Symbols:** `interpret`, `multicommand`, `number_argument_old`
- **Observed Behavior:** In interpret() (interp.c:459-504), SUB_CRAFT_MENU calls craft_interpret(ch, argument) using untrimmed/unsplit raw argument; check_alias(ch, command, arg) executes at line 476 before olc_try_inline_interpret(ch, command, arg, OlcInterpretStage::LATE) at line 502 so player aliases hijack inline OLC commands; line 275 hardcodes 126 instead of COMMAND_HASH_BUCKETS; and unused multicommand[MAX_INPUT_LENGTH] (line 103) and number_argument_old() (lines 754-773) remain.
- **Why Unfinished:** Incremental OLC/craft/std::string refactors in interp.c left old C-string symbols behind and misordered alias vs OLC LATE dispatch.
- **Fix Spec:** Pass trimmed/split logline (or command + arg) to craft_interpret() in SUB_CRAFT_MENU; run olc_try_inline_interpret(..., OlcInterpretStage::LATE) before check_alias() when OLC inline editing is active; replace 126 with COMMAND_HASH_BUCKETS at interp.c:275; remove multicommand (103) and number_argument_old() (754-773).

### STUB-028: Remove retired pray, council, guild, and order entries from channel_names[]
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `PARTIAL-FIX` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S03-003` | **Prior Audit Ref:** `AUD-318`
- **Locations:** [src/act_comm.c:3017](file:///d:/SWRIPMUD/src/act_comm.c#L3017)
- **Symbols:** `channel_names`, `CHANNEL_PRAY`, `CHANNEL_COUNCIL`, `CHANNEL_GUILD`, `CHANNEL_ORDER`
- **Observed Behavior:** channel_names[] (act_comm.c:3017-3022) still lists "pray", "council", "guild", and "order", even though AUD-318 retired do_ot/do_ordertalk/do_guildtalk and none of the four channels exist in channel_table[] or have live commands.
- **Why Unfinished:** AUD-318 removed the obsolete command table bindings without removing the corresponding channel_names[] entries or channel toggle options.
- **Fix Spec:** Remove CHANNEL_PRAY, CHANNEL_COUNCIL, CHANNEL_GUILD, and CHANNEL_ORDER from channel_names[] in src/act_comm.c (and align act_info.c:do_channels / mud.h ChannelFlags cleanup).

### STUB-029: Display extra_removers in do_bstat
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S03-005` | **Prior Audit Ref:** None
- **Locations:** [src/boards.c:1682](file:///d:/SWRIPMUD/src/boards.c#L1682)
- **Symbols:** `do_bstat`
- **Observed Behavior:** do_bstat (boards.c:1676-1684) prints Read_group, Post_group, and Extra_readers, omitting board->extra_removers even though do_bset (boards.c:1561) sets it and write_boards_txt/read_board persist it.
- **Why Unfinished:** do_bstat display output was never updated to match the editable and persisted BOARD_DATA::extra_removers field.
- **Fix Spec:** Extend src/boards.c:do_bstat (lines 1682-1684) to print Extra_removers: %-10s using board->extra_removers ? board->extra_removers : "".

### STUB-030: Remove dead fork/execl hooks to missing bin/scripts/whocount.pl and daily.sh in cron()
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S03-009` | **Prior Audit Ref:** `AUD-054`
- **Locations:** [src/comm.c:6259](file:///d:/SWRIPMUD/src/comm.c#L6259), [src/comm.c:6308](file:///d:/SWRIPMUD/src/comm.c#L6308)
- **Symbols:** `whocount`, `cron`
- **Observed Behavior:** whocount() (comm.c:6259-6262) and cron() (comm.c:6308-6311) fork child processes every hour and day to execl("../bin/scripts/whocount.pl") and execl("../bin/scripts/daily.sh"), neither of which exists in bin/.
- **Why Unfinished:** Legacy external cron script invocations remain active in C even though bin/scripts/ is absent from the repository.
- **Fix Spec:** Remove the fork/execl calls to ../bin/scripts/whocount.pl and ../bin/scripts/daily.sh from whocount() and cron() in src/comm.c.

### STUB-031: Remove bypassed CON_GET_MSP prompt and 9 unused CON_* connection states
- **Class:** `FEATURE-GATE` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S03-010 (merged: S2-008)` | **Prior Audit Ref:** None
- **Locations:** [src/comm.c:4068](file:///d:/SWRIPMUD/src/comm.c#L4068), [src/mud.h:1043](file:///d:/SWRIPMUD/src/mud.h#L1043)
- **Symbols:** `nanny_get_want_ripansi`, `nanny_get_msp`, `nanny`, `connection_types`
- **Observed Behavior:** nanny_get_want_ripansi() (comm.c:4068-4070) comments out the MSP question and immediately calls nanny_get_msp(d, "n") ('/* default to no MSP, because who uses it? DV 4-8-26*/'). Meanwhile connection_types (mud.h:1043-1047) declares 9 unused states (CON_GET_EMULATION, CON_TITLE, CON_WAIT_1..3, CON_ACCEPTED, CON_GET_PKILL, CON_READ_IMOTD, CON_GET_NEW_EMAIL) with zero cases in nanny() and zero references in src/.
- **Why Unfinished:** Login MSP selection was bypassed inline and obsolete SMAUG CON_* enum members were never removed.
- **Fix Spec:** Fold new-character initialization and show_title() directly into nanny_get_want_ripansi() in src/comm.c, remove nanny_get_msp() and case CON_GET_MSP, and delete CON_GET_MSP plus the 9 unused CON_* states from connection_types in src/mud.h.

### STUB-032: Finish GameContext descriptor propagation and remove deprecated/dead helpers in comm.c
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S3` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S03-011` | **Prior Audit Ref:** `AUD-303`
- **Locations:** [src/comm.c:645](file:///d:/SWRIPMUD/src/comm.c#L645), [src/comm.c:3323](file:///d:/SWRIPMUD/src/comm.c#L3323)
- **Symbols:** `game_loop`, `write_to_descriptor_depreciated`, `new_descriptor`, `main`, `dump_bytes`, `getcolor`, `send_eor`, `looks_preformatted`
- **Observed Behavior:** game_loop() (comm.c:645-653) runs '// Hack in game into this, just to make sure nothing is missing GameContext - DV 4-7-26' every tick; write_to_descriptor_depreciated() (comm.c:3323-3327) is an explicit stub logging a bug and returning FALSE; dump_bytes (2319), getcolor (5567), send_eor (5578), and looks_preformatted (6611) are unreferenced dead functions; #ifdef DNS_SLAVE (41, 195) references nonexistent dns_slave.h; new_descriptor duplicates terminal_type/ttype_count resets (1083-1096) and never sets d->hostip (read by act_info.c:4461/act_wiz.c:4173); and control2/conclient/conjava (369-371) open 3 undifferentiated extra ports.
- **Why Unfinished:** GameContext refactor left a defensive per-tick hack alongside leftover deprecated stubs, unreferenced utilities, and legacy socket/DNS scaffolding.
- **Fix Spec:** Ensure all descriptor/char/switch constructors assign GameContext* at creation and delete comm.c:645-653; set d->hostip in new_descriptor() (or remove hostip); delete write_to_descriptor_depreciated, dump_bytes, getcolor, send_eor, looks_preformatted, #ifdef DNS_SLAVE, #ifdef MALLOC_DEBUG, duplicate new_descriptor resets, and (subject to confirmation) control2/conclient/conjava listeners.

### STUB-033: Remove broken RIPscrip terminal command (do_rip) referencing missing system/mudrip.rip
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S03-012` | **Prior Audit Ref:** None
- **Locations:** [src/act_comm.c:2022](file:///d:/SWRIPMUD/src/act_comm.c#L2022), [src/act_comm.c:2047](file:///d:/SWRIPMUD/src/act_comm.c#L2047)
- **Symbols:** `send_rip_screen`, `do_rip`
- **Observed Behavior:** do_rip("on") (act_comm.c:2047-2071) calls send_rip_screen(ch), which opens RIPSCREEN_FILE (system/mudrip.rip) that does not exist on disk and silently does nothing, then sets PLR_ANSI; do_rip("off") emits '!|*' without clearing any PLR_RIP bit (PLR_RIP does not exist).
- **Why Unfinished:** RIPscrip support was removed from player flags and data files while leaving do_rip and send_rip_* functions wired.
- **Fix Spec:** Remove do_rip, send_rip_screen, and send_rip_title from src/act_comm.c along with their mud.h/tables.c/commands.dat/help.are bindings and RIPSCREEN_FILE/RIPTITLE_FILE macros (or restore system/mudrip.rip and PLR_RIP if RIP support is desired).

### STUB-034: Update stale 'cast identify' hint in do_ide and remove dead commented blocks in act_comm.c
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S03-013` | **Prior Audit Ref:** None
- **Locations:** [src/act_comm.c:1817](file:///d:/SWRIPMUD/src/act_comm.c#L1817), [src/act_comm.c:1859](file:///d:/SWRIPMUD/src/act_comm.c#L1859)
- **Symbols:** `do_ide`, `do_rent`, `lang_array`
- **Observed Behavior:** do_ide (act_comm.c:1817-1825) tells players "Type 'cast identify <object>'.", referencing a nonexistent Diku/SMAUG 'cast' command; act_comm.c also retains commented-out do_rent (1859-1866) and lang_array[] (2927-2937) blocks.
- **Why Unfinished:** Legacy SMAUG messaging and commented-out code were left behind during SWR and BitSet migrations.
- **Fix Spec:** Remove the "Type 'cast identify <object>'." line from do_ide in src/act_comm.c (replacing with valid SWR guidance if applicable) and delete the dead commented-out do_rent (1859-1866) and lang_array[] (2927-2937) blocks.

### STUB-035: Support offline comment targets, fix SUB_WRITING_NOTE mismatch recovery, and remove #ifdef NOTDEFD in comments.c
- **Class:** `FEATURE-GATE` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S03-015` | **Prior Audit Ref:** `AUD-026, AUD-264`
- **Locations:** [src/comments.c:188](file:///d:/SWRIPMUD/src/comments.c#L188), [src/comments.c:414](file:///d:/SWRIPMUD/src/comments.c#L414)
- **Symbols:** `do_comment`
- **Observed Behavior:** do_comment list/read/post/remove (comments.c:188, 234, 374, 445) reject offline players ('They're not logged on! /* maybe fix this? */'); SUB_WRITING_NOTE (comments.c:169-170) silently returns without calling stop_editing(ch) when dest_buf != pnote or !ch->editor; and lines 414-433 retain a dead #ifdef NOTDEFD block referencing undefined fpReserve/board/notefile.
- **Why Unfinished:** Offline comment access was never implemented, mismatched SUB_WRITING_NOTE exits were unrecovered, and legacy board #ifdef NOTDEFD code was never deleted.
- **Fix Spec:** Add offline pfile load/save support for do_comment list/read/post/remove (or confirm online-only policy with staff loadup); call stop_editing(ch) and log a bug on SUB_WRITING_NOTE mismatch at comments.c:169-170; remove the dead #ifdef NOTDEFD block at comments.c:414-433.

### STUB-036: Remove unused IDENT system buffer and dead commented workaround() in id.c
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S03-016` | **Prior Audit Ref:** `AUD-051`
- **Locations:** [src/id.c:273](file:///d:/SWRIPMUD/src/id.c#L273), [src/id.c:340](file:///d:/SWRIPMUD/src/id.c#L340)
- **Symbols:** `read_auth`, `workaround`
- **Observed Behavior:** read_auth() (id.c:273-275) copies and sanitizes the IDENT system field into system[8] and immediately discards it via '(void)system;', and lines 340-361 contain a dead commented-out workaround() function referencing removed ncsa_list and d->name.
- **Why Unfinished:** Legacy IDENT diagnostics and commented workaround code were never pruned.
- **Fix Spec:** Remove system[8] extraction (id.c:214, 223, 267-276) from read_auth() and delete the commented-out workaround() block at id.c:340-361.

---

## 3. OLC Engine & World Building (17 Findings)

### STUB-037: fold_area_file omits saving_* and resistant/immune/susceptible from complexmob ('Z') serialization check
- **Class:** `PERSIST-GAP` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-004` | **Prior Audit Ref:** None
- **Locations:** [src/build.c:7198](file:///d:/SWRIPMUD/src/build.c#L7198), [src/db.c:1315](file:///d:/SWRIPMUD/src/db.c#L1315)
- **Symbols:** `fold_area_file`, `load_mobiles`
- **Observed Behavior:** fold_area_file (src/build.c:7198-7209) only promotes a mob from 'S' to 'Z' (complexmob) for perm_str..lck != 13, hitroll/damroll != 0, race != 0, attacks/defenses != 0, height/weight != 0, speaks/speaking, xflags != 0, numattacks != 1, or vip_flags.any(). It omits saving_poison_death..saving_spell_staff and resistant/immune/susceptible bitsets.
- **Why Unfinished:** If a builder edits only sav1..sav5 or RIS flags on a mob whose other fields match defaults, fold_area_file emits 'S' and discards all saves and RIS bitsets on area reload.
- **Fix Spec:** Include saving_poison_death || saving_wand || saving_para_petri || saving_breath || saving_spell_staff || resistant.any() || immune.any() || susceptible.any() (and perm_frc != 0 once wired) in the complexmob condition at src/build.c:7198-7209.

### STUB-038: do_rset sector assigns strtoi(arg3) without 0..SECT_MAX-1 validation, risking OOB movement_loss[] read
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-024` | **Prior Audit Ref:** None
- **Locations:** [src/build.c:4665](file:///d:/SWRIPMUD/src/build.c#L4665), [src/mud.h:3180](file:///d:/SWRIPMUD/src/mud.h#L3180)
- **Symbols:** `do_rset`, `sector_types`, `movement_loss`
- **Observed Behavior:** do_rset sector (src/build.c:4665-4674) verifies is_number(arg3) then assigns location->sector_type = strtoi(arg3) directly without bounds checking against 0..SECT_MAX-1 (0..22 per mud.h:3180-3187). Invalid values cause out-of-bounds indexing into movement_loss[SECT_MAX] (mud.h:5219) and room display lookups.
- **Why Unfinished:** Bounds check present in do_redit sector (build.c:5269) and OLC2 schema was omitted in do_rset.
- **Fix Spec:** Validate val >= 0 && val < SECT_MAX in do_rset sector (src/build.c:4665-4674), printing valid range (0 to SECT_MAX - 1) and rejecting out-of-range integers.

### STUB-039: medit, shopset, and cfedit run at OlcInterpretStage::EARLY without skipping direction aliases (n/s/e/d hijack movement)
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-012` | **Prior Audit Ref:** None
- **Locations:** [src/olc2.c:6071](file:///d:/SWRIPMUD/src/olc2.c#L6071), [src/interp.c:465](file:///d:/SWRIPMUD/src/interp.c#L465)
- **Symbols:** `olc_mobile_edit_interpret`, `olc_shop_edit_interpret`, `olc_craft_edit_interpret`, `olc_is_direction_alias`
- **Observed Behavior:** olc_object_edit_interpret (4392) and olc_room_edit_interpret (2705) skip field matching when olc_is_direction_alias(command) is true, whereas olc_mobile_edit_interpret (6071), olc_shop_edit_interpret (6746), and olc_craft_edit_interpret (7280) execute at OlcInterpretStage::EARLY without checking olc_is_direction_alias. Typing 's', 'n', 'd', or 'e' matches schema field prefixes instead of walking. Additionally olc_craft_edit_interpret:7330 duplicates the 'revert' branch and lines 6067/6872 miss trailing newlines.
- **Why Unfinished:** Direction-alias bypass was added to room/object OLC2 interpreters and missed on mobile, shop, and craft interpreters.
- **Fix Spec:** Add 'if (olc_is_direction_alias(command)) return false;' (or move non-room movement pass-through before field prefix matching) in olc_mobile_edit_interpret, olc_shop_edit_interpret, and olc_craft_edit_interpret in src/olc2.c, remove the duplicate 'revert' check at 7330, and add missing \n at 6067/6872.

### STUB-040: Bare hedit allocates an empty-keyword HELP_DATA entry before opening the editor
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Runtime`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `V2-002` | **Prior Audit Ref:** None
- **Locations:** [src/act_info.c:2260](file:///d:/SWRIPMUD/src/act_info.c#L2260)
- **Symbols:** `do_hedit`
- **Observed Behavior:** Running bare `hedit` with no topic enters `Begin entering your text` (`S01-004`). Direct inspection of src/act_info.c:2260-2280 shows that when argument is empty, `get_help(ch, "")` returns NULL, causing do_hedit to CREATE a new HELP_DATA with `keyword = ""`, call `add_help(pHelp)` on the live help list, and enter `SUB_HELP_EDIT`.
- **Why Unfinished:** do_hedit lacks an empty-argument syntax guard prior to creating and registering a new HELP_DATA entry.
- **Fix Spec:** In do_hedit (src/act_info.c:2260), when `ch->substate != SUB_HELP_EDIT` and `(!argument || argument[0] == '\0')`, send `Syntax: hedit <keyword>\n` and return before calling `get_help` or `add_help`.

### STUB-041: medit exposes non-prototype CHAR_DATA fields (force/max_mana, move/max_move, carry_weight) with no MOB_INDEX_DATA persistence
- **Class:** `PERSIST-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S4-003` | **Prior Audit Ref:** None
- **Locations:** [src/olc2.c:480](file:///d:/SWRIPMUD/src/olc2.c#L480), [src/mud.h:3389](file:///d:/SWRIPMUD/src/mud.h#L3389), [src/build.c:7194](file:///d:/SWRIPMUD/src/build.c#L7194)
- **Symbols:** `get_mobile_schema`, `mob_index_data`, `olc_mobile_apply_prototype_changes`, `fold_area_file`
- **Observed Behavior:** get_mobile_schema() allows editing 'force' (max_mana, line 480), 'move' (max_move, line 481), and 'carry_weight' (line 483) in medit prototype sessions. None of these fields exist on struct mob_index_data (src/mud.h:3389-3451), olc_mobile_apply_prototype_changes never copies them, and fold_area_file never serializes them. (By contrast, the other 7 fields flagged on char_data by struct_field_persistence_matrix.json—numattacks, hitplus, damplus, defposition, height, weight, vip_flags—are stored on mob_index_data and serialized in build.c:7239-7275.)
- **Why Unfinished:** medit wraps live CHAR_DATA clones rather than MOB_INDEX_DATA, exposing runtime-only CHAR_DATA fields as if they were persistent mob prototype attributes.
- **Fix Spec:** Either gate force/move/carry_weight in get_mobile_schema() behind instance-only editing (hide/reject in prototype mode and compute carry_weight from inventory), or add persistent prototype overrides to MOB_INDEX_DATA + fold_area_file/load_mobiles if custom NPC mana/move pools are desired.

### STUB-042: oedit schema omits layers (and rent), while legacy do_oset omits value4/value5 and shortcut spicing gaps
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-006` | **Prior Audit Ref:** None
- **Locations:** [src/olc2.c:359](file:///d:/SWRIPMUD/src/olc2.c#L359), [src/build.c:4019](file:///d:/SWRIPMUD/src/build.c#L4019)
- **Symbols:** `get_object_schema`, `do_oset`, `olc_object_clone`, `olc_object_apply_prototype_changes`
- **Observed Behavior:** Legacy do_oset supports 'layers' (src/build.c:4019-4034), 'rent' (4008-4018), and named shortcuts (gemtype, spicetype, spell1/2/3, slevel, weapontype at 4460-4572), whereas get_object_schema() (src/olc2.c:359-420) omits 'layers' entirely (leaving no OLC2 way to set layered armor). Conversely do_oset only accepts value0..value3 (src/build.c:3566) despite OBJ_DATA::value[6] and omits lumni/lycin from spicetype usage help (4495).
- **Why Unfinished:** Object field parity between legacy do_oset and OLC2 oedit was left incomplete during migration.
- **Fix Spec:** Add 'layers' (0..INT_MAX / bitmask helper) to get_object_schema() in src/olc2.c plus prototype sync in olc_object_apply_prototype_changes; decide whether legacy 'rent' (marked Unused in mud.h:3784) should be removed from do_oset, and extend do_oset to accept value4/value5 and list lumni/lycin.

### STUB-043: 5 item types (ITEM_RESOURCE..ITEM_SALVAGE) missing from g_olc_item_value_info table
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-007` | **Prior Audit Ref:** None
- **Locations:** [src/olc2.c:840](file:///d:/SWRIPMUD/src/olc2.c#L840), [src/mud.h:2697](file:///d:/SWRIPMUD/src/mud.h#L2697), [src/build.c:331](file:///d:/SWRIPMUD/src/build.c#L331)
- **Symbols:** `g_olc_item_value_info`, `find_olc_item_value_info`, `item_types`, `o_types`
- **Observed Behavior:** mud.h:2697 defines 5 item types (ITEM_RESOURCE, ITEM_MATERIAL, ITEM_COMPOUND, ITEM_SPECIMEN, ITEM_SALVAGE) registered in build.c:331-335 (o_types), making 103 total item types. g_olc_item_value_info (src/olc2.c:742-844) only defines 98 entries before its {-1} sentinel, so find_olc_item_value_info() returns nullptr for all 5 types.
- **Why Unfinished:** New crafting/gathering resource item types were added to mud.h and build.c without updating the OLC2 item-value metadata table.
- **Fix Spec:** Add entries for ITEM_RESOURCE, ITEM_MATERIAL, ITEM_COMPOUND, ITEM_SPECIMEN, and ITEM_SALVAGE to g_olc_item_value_info in src/olc2.c:842 with their exact value[0..5] semantics (resource class, purity/grade, quantity, etc.) once gameplay handlers are verified.

### STUB-044: room_olc_save and prototype object_olc_save do nothing (commented-out fold_area) while olc_stop claims 'Changes saved.'
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S4-010` | **Prior Audit Ref:** None
- **Locations:** [src/olc2.c:884](file:///d:/SWRIPMUD/src/olc2.c#L884), [src/olc.c:1525](file:///d:/SWRIPMUD/src/olc.c#L1525)
- **Symbols:** `room_olc_save`, `object_olc_save`, `olc_stop`
- **Observed Behavior:** room_olc_save (src/olc2.c:884-886) comments out fold_area ('To be consistent, taking out the area save for rooms since i'm not doing it for mobs/objects - DV 4-5-26') and performs no work or reminder; object_olc_save (3192-3194) is empty whenever ITEM_PROTOTYPE is set. Yet olc_stop (src/olc.c:1525) unconditionally outputs 'Changes saved.\n'.
- **Why Unfinished:** Area disk persistence on OLC2 'save' exit was disabled inconsistently without updating room/object user messaging to warn that foldarea/savearea is still required.
- **Fix Spec:** Standardize OLC2 disk persistence across all area-backed entities: either warn uniformly on room/object/mob/shop prototype save that changes are in-memory until foldarea/savearea (matching mobile_olc_save/shop_olc_save) or auto-save prototype areas via fold_area_file behind an explicit flag.

### STUB-045: Missing concurrent editor lock on redit2/oedit/medit/shopset, plus strtoi vnum-0 fallback and dead arg2 locals in do_shopset
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-013` | **Prior Audit Ref:** None
- **Locations:** [src/olc2.c:9216](file:///d:/SWRIPMUD/src/olc2.c#L9216), [src/olc2.c:9467](file:///d:/SWRIPMUD/src/olc2.c#L9467)
- **Symbols:** `do_cfedit`, `do_redit2`, `do_oedit`, `do_medit`, `do_shopset`
- **Observed Behavior:** Only do_cfedit (src/olc2.c:9216-9223) scans first_descriptor to prevent two builders from editing the same target simultaneously; do_redit2, do_oedit, do_medit, and do_shopset allow concurrent conflicting sessions on the same entity. Furthermore do_shopset (9467) uses strtoi(arg1) without checking is_number(arg1) (non-numeric strings silently resolve to keeper vnum 0), and do_medit (9325/9350) + do_shopset (9427/9454) declare unused arg2 strings.
- **Why Unfinished:** Target lock checks and numeric validation added to cfedit were not backported to the older OLC2 entry commands.
- **Fix Spec:** Extract a shared olc_find_concurrent_editor(OlcEditMode, const void* target, CHAR_DATA* self) helper and call it in do_redit2/do_oedit/do_medit/do_shopset/do_cfedit; validate is_number(arg1) in do_shopset (or support mob keyword lookup via get_char_world) and remove dead arg2 locals.

### STUB-046: olc room drops arguments, bitset_apply_from_string ignores bad flags if mixed with valid ones, craft_flag_vector_from_string rejects +/-
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-014` | **Prior Audit Ref:** None
- **Locations:** [src/olc.c:1703](file:///d:/SWRIPMUD/src/olc.c#L1703), [src/olc2.c:268](file:///d:/SWRIPMUD/src/olc2.c#L268), [src/olc.h:1150](file:///d:/SWRIPMUD/src/olc.h#L1150)
- **Symbols:** `olc_dispatch_entry_command`, `bitset_apply_from_string`, `craft_flag_vector_from_string`, `olc_send_value_error`
- **Observed Behavior:** 1) olc_dispatch_entry_command (src/olc.c:1703-1713) allocates zeroed buf and passes it to do_redit2, ignoring rest. 2) bitset_apply_from_string (src/olc.c:246) notes '// Not currently handling this as there's nobody to send it to' and drops unknown flag tokens silently if another valid token succeeded. 3) craft_flag_vector_from_string (src/olc2.c:268-289) overwrites std::vector<int> and rejects +/-/! prefixes even though olc_send_value_error (src/olc.h:1150) prompts users with '(+ to add, - to remove)'.
- **Why Unfinished:** Flag parser error reporting and prefix semantics were left inconsistent across BitSet fields and craft int-vector flag fields.
- **Fix Spec:** Forward 'rest' in olc room -> do_redit2; fail bitset_apply_from_string (or return unknown token list to olc_set_typed) when any token is unrecognized; support +/-/! add/remove/toggle prefixes in craft_flag_vector_from_string (src/olc2.c:268-289).

### STUB-047: Shifted/wrong builder help and error diagnostics in build.c (redit sector table off by 2, exflags no_mob, mset bounds/typo, oset rmaffect silent)
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-025` | **Prior Audit Ref:** None
- **Locations:** [src/build.c:5263](file:///d:/SWRIPMUD/src/build.c#L5263), [src/mud.h:3180](file:///d:/SWRIPMUD/src/mud.h#L3180)
- **Symbols:** `do_redit`, `do_mset`, `do_oset`, `do_aset`, `ex_flags`
- **Observed Behavior:** 1) do_redit sector (5263-5264) prints 0..13 with shifted names (2:field..13:underground) whereas mud.h:3182-3186 inserts SECT_SPACE=2, SECT_WORLDCITY=3, SECT_INDUSTRIAL=5 and defines 0..22; line 5272 has 'Out of range\n.'. 2) do_redit exflags (5348) documents 'no_mob' + retired 'wilderness', while ex_flags[24] (115) is 'nomob'. 3) do_mset frc (1960) checks 0..20 but prints minattr..maxattr; 3280/3300/3320 check 0..32767 but print '0 to 30000'; 2245 misses \n; 2614 warns to adjust clan->members after lines 2601/2611 already did it. 4) do_oset rmaffect (4242-4290) prints nothing when prototype affect is missing; spicetype (4495) omits lumni/lycin. 5) do_aset (8257-8260, 8320-8338) omits low_economy/high_economy/supply/depletion/production from syntax text and fails silently on unknown planet.
- **Why Unfinished:** Multiple enum insertions and refactors in mud.h and tables were not synced back into legacy build.c usage prompts and error branches.
- **Fix Spec:** Generate or update do_redit sector help from actual sector enum names (0..22), fix exflags help ('nomob', remove 'wilderness'), fix do_mset range strings/typo/stale clan warning, emit 'Not found.' in do_oset rmaffect prototype branch, list all spicetypes, and complete do_aset usage text + unknown-planet feedback.

### STUB-048: Support 'B' bitvector resets in reset.c:place_reset
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `STUB-S05-012` | **Prior Audit Ref:** None
- **Locations:** [src/reset.c:2300](file:///d:/SWRIPMUD/src/reset.c#L2300), [src/reset.c:569](file:///d:/SWRIPMUD/src/reset.c#L569)
- **Symbols:** `place_reset`, `edit_reset`
- **Observed Behavior:** place_reset() at src/reset.c:2300 validates '!strchr("DROMGEPTH", letter)' and omits 'B' from its placement switch (lines 2311-2457), even though 'B' (BIT_RESET_*) is supported by edit_reset, is_room_reset, delete_reset, reset_area, and list_resets.
- **Why Unfinished:** Bitvector ('B') reset support was added elsewhere in reset.c without updating place_reset().
- **Fix Spec:** Add 'B' to the allowed command set at src/reset.c:2300 ('DROMGEPTHB') and add a 'case \'B\':' placement arm in place_reset() handling BIT_RESET_DOOR/BIT_RESET_ROOM (by arg1 room vnum), BIT_RESET_OBJECT (after parent object reset), and BIT_RESET_MOBILE (after last_mob_reset).

### STUB-049: get_room_schema() and do_redit omit room_index_data::home_generation despite #ROOMS 'G' persistence
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-008` | **Prior Audit Ref:** None
- **Locations:** [src/olc2.c:328](file:///d:/SWRIPMUD/src/olc2.c#L328), [src/build.c:7409](file:///d:/SWRIPMUD/src/build.c#L7409), [src/db.c:2037](file:///d:/SWRIPMUD/src/db.c#L2037)
- **Symbols:** `get_room_schema`, `do_redit`, `fold_area_file`, `load_rooms`
- **Observed Behavior:** room_index_data::home_generation (mud.h:4068) is saved by fold_area_file as 'G %d' (src/build.c:7409-7410) and read by load_rooms (src/db.c:2037-2040), but neither redit2 (src/olc2.c:328-357) nor do_redit (src/build.c:4954-5855) lets builders inspect or set it.
- **Why Unfinished:** Player-home generation metadata was added to the room struct and #ROOMS serializer without OLC exposure.
- **Fix Spec:** Expose 'homegen' (or read-only/admin-settable int field home_generation) in get_room_schema() and olc_show_room() in src/olc2.c, cloning/committing it alongside room_flags.

### STUB-050: Dead unreachable help code in olc_room_edit_help and zero-statement no-op object_olc_after_revert / duplicate revert message
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Scanner`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-011` | **Prior Audit Ref:** None
- **Locations:** [src/olc2.c:2669](file:///d:/SWRIPMUD/src/olc2.c#L2669), [src/olc2.c:3223](file:///d:/SWRIPMUD/src/olc2.c#L3223)
- **Symbols:** `olc_room_edit_help`, `object_olc_after_revert`, `mobile_olc_after_revert`, `olc_mobile_edit_revert`
- **Observed Behavior:** olc_room_edit_help (src/olc2.c:2666-2694) returns unconditionally at line 2669, making 24 lines of room editor help dead unreachable code. object_olc_after_revert (3223-3225) has an empty body ('/* nothing needed yet */'), while mobile_olc_after_revert (4569-4573) prints a duplicate 'Reverted to original mob.' message already printed by olc_mobile_edit_revert (6046).
- **Why Unfinished:** Leftover debug return and placeholder/duplicated lifecycle callbacks from OLC2 refactoring.
- **Fix Spec:** Remove the early return or dead block in olc_room_edit_help (decide whether schema help or legacy text is canonical), remove empty after_revert wiring on object_olc_ops when no post-revert hook is needed, and deduplicate the revert message in olc_mobile_edit_revert/mobile_olc_after_revert.

### STUB-051: CRAFT_INLINE lacks olc_show_craft() (commented out in olc.h) and olc_show_shop() omits 4 repair fields and closes bracket wrongly
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-015` | **Prior Audit Ref:** None
- **Locations:** [src/olc.h:1807](file:///d:/SWRIPMUD/src/olc.h#L1807), [src/olc2.c:6980](file:///d:/SWRIPMUD/src/olc2.c#L6980)
- **Symbols:** `olc_show_typed`, `olc_show_shop`, `get_shop_schema`
- **Observed Behavior:** olc_show_typed (src/olc.h:1807, 1817-1855) comments out CRAFT_INLINE, so 'show' in cfedit falls back to generic raw schema dump (olc.c:1927-1960). In olc_show_shop (src/olc2.c:6980-7019), the formatted shop display omits separate_repair, repair_type, repair_open_hour, and repair_close_hour (added to get_shop_schema at 565-572), and line 6997 prints an unclosed '[Buy: ...'.
- **Why Unfinished:** Craft inline show formatter was stubbed/commented out and olc_show_shop was not updated when #REPAIRS split-repair fields were added.
- **Fix Spec:** Implement olc_show_craft(CHAR_DATA* ch, const CraftRecipe* recipe) and enable CRAFT_INLINE in src/olc.h:1807-1855; add splitrepair/repairtypes/repairopen/repairclose lines to olc_show_shop (src/olc2.c:6980-7019) and close the bracket on line 6997.

### STUB-052: Legacy build.c carries dead commented-out SUB_REPEATCMD blocks and uncalled redit ex_* interactive exit stubs
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-023` | **Prior Audit Ref:** None
- **Locations:** [src/build.c:1822](file:///d:/SWRIPMUD/src/build.c#L1822), [src/build.c:5512](file:///d:/SWRIPMUD/src/build.c#L5512)
- **Symbols:** `do_mset`, `do_oset`, `do_redit`
- **Observed Behavior:** In do_mset (src/build.c:1822-1842), the 'on' block entering SUB_REPEATCMD is commented out while 'done'/'off' and fallback repeatcmd branches remain in do_mset (3506-3520), do_oset (4586-4602), and do_redit (5832-5848). do_redit also retains ex_flags/ex_to_room/ex_key/ex_exdesc/ex_keywords handlers (5064-5099, 5398-5539) annotated '/* not called yet */' (5512) where ex_to_room sets xit->vnum without linking xit->to_room.
- **Why Unfinished:** Legacy interactive SUB_REPEATCMD building mode was partially disabled when OLC2 inline editing was introduced, leaving orphaned unreachable code paths.
- **Fix Spec:** Remove the dead SUB_REPEATCMD repeat-mode cleanup/off/on remnants in do_mset/do_oset/do_redit and strip the uncalled ex_* interactive exit substate blocks in do_redit (src/build.c:5064-5099, 5398-5539), directing builders to redit2/olc room or direct redit exit subcommands.

### STUB-053: OLC2 entity coverage covers only 5 of 14 buildable entity types (9 subsystems lack schema editors)
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S4` | **Effort:** `L` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S4-001` | **Prior Audit Ref:** None
- **Locations:** [src/olc.c:1671](file:///d:/SWRIPMUD/src/olc.c#L1671), [src/olc2.c:9001](file:///d:/SWRIPMUD/src/olc2.c#L9001), [src/build.c:8240](file:///d:/SWRIPMUD/src/build.c#L8240)
- **Symbols:** `olc_dispatch_entry_command`, `do_olc`, `do_cfedit`, `do_aset`, `do_mpedit`, `do_opedit`, `do_rpedit`
- **Observed Behavior:** do_olc/olc2.c exposes schema-driven OLC editors only for room (redit2), object (oedit), mobile (medit), shop (shopset), and craft (cfedit/cfcreate). Areas (do_aset/do_astat), resets (do_reset), MUDProgs (do_mpedit/do_opedit/do_rpedit), clans (setclan/makeclan), planets (setplanet/makeplanet), ships/spaceobjects (setship/makeship/setspaceobject), skills (sset), commands (cedit), and help entries (hedit/hset) remain legacy-only or lack inline OLC2 schemas.
- **Why Unfinished:** The modern OLC2 schema engine was built around 5 entities (rooms, objects, mobs, shops, craft recipes) and never extended to the remaining 9 builder/admin entity domains.
- **Fix Spec:** Define OlcField schemas and OlcOps adapters (clone/commit/revert/save/help) in olc2.c for areas (AREA_DATA) and resets first, then mudprogs, clans, planets, ships, skills, commands, and helps, registering subcommands under olc_dispatch_entry_command in src/olc.c.

---

## 4. Crafting & Resource System (11 Findings)

### STUB-054: craft_cmd_name and craft_cmd_set omit smash_tilde, allowing tilde injection into pfiles and object fields
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-018` | **Prior Audit Ref:** None
- **Locations:** [src/craft.c:2671](file:///d:/SWRIPMUD/src/craft.c#L2671), [src/craft.c:2720](file:///d:/SWRIPMUD/src/craft.c#L2720)
- **Symbols:** `craft_cmd_name`, `craft_cmd_set`, `craft_create_result_object`
- **Observed Behavior:** craft_cmd_name (src/craft.c:2671) copies raw arg into sess->custom_name and craft_cmd_set (2720) copies extra_arg without smash_tilde(). craft_create_result_object (1752-1768) expands those values directly into obj->name/short_descr/description, which are serialized with '~' delimiters in player save files.
- **Why Unfinished:** Input sanitization applied across build.c/olc commands was overlooked in the crafting menu subcommands.
- **Fix Spec:** Call smash_tilde() (and reject/truncate overly long names matching MUD limits) on custom_name in craft_cmd_name (src/craft.c:2671) and on extra_arg/value in craft_cmd_set (2720).

### STUB-055: Author missing help.are topics for 9/18 craft recipes and align Batch D prototypes (#61, #10432, #10433)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Scanner`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S4-022` | **Prior Audit Ref:** `AUD-021`
- **Locations:** [system/craft_recipes.dat:500](file:///d:/SWRIPMUD/system/craft_recipes.dat#L500), [area/limbo.are:1153](file:///d:/SWRIPMUD/area/limbo.are#L1153), [area/newacad.are:793](file:///d:/SWRIPMUD/area/newacad.are#L793)
- **Symbols:** `chair`, `couch`, `forcepike`, `disguise`
- **Observed Behavior:** Tracked in REMEDIATION_LEDGER.md (AUD-021/AUD-127) and ACTIVE_WORLD_RESTORATION.md Batch D: command_skill_help_matrix.json shows 9/18 recipes lack help.are topics (vibroblade, forcepike, grenade, landmine, light, jewelry, comlink, chair, couch), and prototypes #61 (chair/couch, limbo.are:1153), #10432 (forcepike, newacad.are:793), and #10433 (disguise, newacad.are:801) require unified Batch D ratification (coordinated with S09-025..027).
- **Why Unfinished:** Deferred during Batch D world restoration pending replacement prototype VNUMs/templates and missing recipe documentation.
- **Fix Spec:** Author help.are entries for all 9 undocumented craft recipes, and apply the confirmed Batch D prototype decision from S09-025..027 (proposed default: keep shared create_proto #61 for chair/couch and populate stats on #10432/#10433, or replace with dedicated non-academy templates).

### STUB-056: Ratify shared furniture prototype #61 in limbo.are (Batch D)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-025` | **Prior Audit Ref:** `AUD-021`
- **Locations:** [area/limbo.are:1153](file:///d:/SWRIPMUD/area/limbo.are#L1153), [system/craft_recipes.dat:507](file:///d:/SWRIPMUD/system/craft_recipes.dat#L507)
- **Symbols:** `O#61`
- **Observed Behavior:** area/limbo.are:1153 adds generic object #61 ('a piece of furniture', ITEM_FURNITURE, flags 0, wear 1, weight 10) referenced as ResultVnum 61 by both 'chair' (craft_recipes.dat:507) and 'couch' (craft_recipes.dat:531) recipes.
- **Why Unfinished:** Marked pending design confirmation in Batch D of ACTIVE_WORLD_RESTORATION.md.
- **Fix Spec:** Unified Batch D decision (reconciling S09-025 vs S4-022): Proposed default — ratify #61 as the shared create_proto template for chair and couch (craft_recipes.dat overwrites name/short/desc/weight/values at build time) and refine its default long desc to 'A handcrafted piece of furniture is here.'; alternative — split into dedicated chair and couch templates in limbo.are.

### STUB-057: Populate base weapon stats on prototype forcepike #10432 (Batch D)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-026` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/newacad.are:793](file:///d:/SWRIPMUD/area/newacad.are#L793), [system/craft_recipes.dat:105](file:///d:/SWRIPMUD/system/craft_recipes.dat#L105)
- **Symbols:** `O#10432`
- **Observed Behavior:** area/newacad.are:793 defines #10432 ('a prototype forcepike', ITEM_WEAPON, wear 8193) with zeroed damage/condition values '0 0 0 11' and weight 1; craft_recipes.dat:105 uses ResultVnum 10432 for the 'forcepike' recipe.
- **Why Unfinished:** Added as a bare placeholder prototype for craft_recipes.dat without base weapon stats or confirmed non-craft acquisition rules.
- **Fix Spec:** Unified Batch D decision (reconciling S09-026 vs S4-022): Proposed default — set fallback weapon values '12 1 6 11' (condition 12, 1d6 pierce) and weight 3 on #10432 in area/newacad.are:799-800 matching craft_recipes.dat:122-125 (keeping craft-only acquisition); alternative — move prototype to a dedicated non-academy VNUM.

### STUB-058: Confirm ITEM_DISGUISE prototype #10433 stats and wear flags (Batch D)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-027` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/newacad.are:801](file:///d:/SWRIPMUD/area/newacad.are#L801), [system/craft_recipes.dat:559](file:///d:/SWRIPMUD/system/craft_recipes.dat#L559), [src/mud.h:2695](file:///d:/SWRIPMUD/src/mud.h#L2695)
- **Symbols:** `O#10433`, `ITEM_DISGUISE`
- **Observed Behavior:** area/newacad.are:801 defines #10433 ('a prototype disguise', type 92 = ITEM_DISGUISE per mud.h:2695, NOT ITEM_ARMOR as noted in ACTIVE_WORLD_RESTORATION.md:90) with '0 0 0 0' values and wear 1, referenced by craft_recipes.dat:559 ('disguise').
- **Why Unfinished:** Added as a bare craft prototype pending confirmation of base values and wear flags.
- **Fix Spec:** Unified Batch D decision (reconciling S09-027 vs S4-022): Proposed default — set fallback values '12 12 0 0' and cost 5000 on ITEM_DISGUISE (type 92) prototype #10433 at area/newacad.are:807-808 matching craft_recipes.dat:573-575; alternative — move prototype to a dedicated non-academy VNUM.

### STUB-059: cfedit craft_slot_summary and craft_dump_recipe hide slot item_vnum, disabled, and blocked_wear_flags; add slot skips vnum validation
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-016` | **Prior Audit Ref:** None
- **Locations:** [src/olc2.c:8750](file:///d:/SWRIPMUD/src/olc2.c#L8750), [src/craft.c:2279](file:///d:/SWRIPMUD/src/craft.c#L2279)
- **Symbols:** `craft_slot_summary`, `olc_craft_edit_slots_field`, `craft_dump_recipe`
- **Observed Behavior:** craft_slot_summary (src/olc2.c:8750-8785) omits slot.item_vnum; craft_dump_recipe (src/craft.c:2279-2418) omits slot.item_vnum, recipe.disabled, and recipe.blocked_wear_flags. Furthermore olc_craft_edit_slots_field add (src/olc2.c:8887-8961) accepts negative integers from craft_item_type_from_string and stores arbitrary item_vnum values without checking get_obj_index.
- **Why Unfinished:** Slot VNUM matching and blocked-wear/disabled flags were added to CraftRecipe without updating the inspection summaries or slot add validator.
- **Fix Spec:** Display item_vnum in craft_slot_summary and craft_dump_recipe (plus disabled and blocked_wear_flags in craft_dump_recipe); reject item_type < 0 unless intentionally unset and warn/reject missing get_obj_index(vnum) when item_vnum > 0 in olc_craft_edit_slots_field.

### STUB-060: Unimplemented Resource/Gathering taxonomy (RESCLASS/RESRARITY/RST) and undefined resource_*_names externs across mud.h/db.c/build.c/olc2.c
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S3` | **Effort:** `L` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `V1-001` | **Prior Audit Ref:** None
- **Locations:** [src/mud.h:2701](file:///d:/SWRIPMUD/src/mud.h#L2701), [src/db.c:3020](file:///d:/SWRIPMUD/src/db.c#L3020), [src/build.c:331](file:///d:/SWRIPMUD/src/build.c#L331), [src/olc2.c:842](file:///d:/SWRIPMUD/src/olc2.c#L842)
- **Symbols:** `ITEM_RESOURCE`, `ITEM_MATERIAL`, `ITEM_COMPOUND`, `ITEM_SPECIMEN`, `ITEM_SALVAGE`, `RESOURCE_CLASS_TYPE`, `RESOURCE_RARITY_TYPE`, `RESOURCE_SUBTYPE_TYPE`, `resource_class_names`, `resource_rarity_names`, `resource_subtype_names`
- **Observed Behavior:** src/mud.h:2697 defines 5 resource item types (ITEM_RESOURCE..ITEM_SALVAGE) and lines 2701-2882 define 80+ RESCLASS_*, RESRARITY_*, RST_* constants, RST_IS_* macros, and extern const flag_name resource_class_names/resource_rarity_names/resource_subtype_names (lines 2868-2870). db.c:3020-3024 has empty create_object fallthroughs and build.c:331-335 registers them in o_types, yet zero gameplay .c files or craft_recipes.dat entries reference any of the 5 item types or any RESCLASS_/RESRARITY_/RST_/resource_*_names symbol (and resource_*_names are never defined in any .c file).
- **Why Unfinished:** A full resource/gathering header taxonomy was added to mud.h alongside empty create_object/o_types stubs without defining the name tables, OLC2 value info (S4-007), gathering skills, or crafting integration.
- **Fix Spec:** Proposed default: remove the unlinked resource_class_names/resource_rarity_names/resource_subtype_names externs, RESCLASS_*/RESRARITY_*/RST_*/RST_IS_* taxonomy (mud.h:2701-2882), and ITEM_RESOURCE..ITEM_SALVAGE entries (mud.h:2697, db.c:3020-3024, build.c:331-335) — or, if resource harvesting is scheduled for completion, define the 3 flag_name tables in const.c, add the 5 g_olc_item_value_info rows in olc2.c (S4-007), and implement gathering/refining handlers and craft_recipes.dat slots.

### STUB-061: Crafting wearloc lacks blocked-wear guards on armor/jewelry/container/comlink and silently falls back to ITEM_WEAR_BODY
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S4-019` | **Prior Audit Ref:** None
- **Locations:** [src/craft.c:1609](file:///d:/SWRIPMUD/src/craft.c#L1609), [system/craft_recipes.dat:1](file:///d:/SWRIPMUD/system/craft_recipes.dat#L1)
- **Symbols:** `craft_apply_extra_wearloc`, `craft_cmd_set`
- **Observed Behavior:** craft_recipes.dat defines zero BlockedWearFlag rows on armor (lines 1-22) and omits BlockedWearFlag 0 ('take') on jewelry/container/comlink and BlockedWearFlag 21 ('disguise') on container (456-466), letting crafters produce 'wield'-flagged armor or non-equippable 'take'-only jewelry. Also craft_apply_extra_wearloc (src/craft.c:1609-1613) silently sets ITEM_WEAR_BODY when extra_arg is empty/invalid.
- **Why Unfinished:** Recipe blocked_wear_flags data was only populated on some recipes (e.g. jewelry) and missing take/disguise exclusions elsewhere.
- **Fix Spec:** Populate BlockedWearFlag exclusions (including bit 0 take and invalid equipment slots like wield/hold/disguise) on armor/jewelry/container/comlink in system/craft_recipes.dat, reject 'take' in craft_cmd_set wearloc validation, and fail validation rather than silently defaulting in craft_apply_extra_wearloc.

### STUB-062: do_craft_build hardcodes magic substate 1, leaves custom_name/extra_arg uncleared, leaks mutating cmds to abort, and fails 1% at skill 100
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-020` | **Prior Audit Ref:** None
- **Locations:** [src/craft.c:3088](file:///d:/SWRIPMUD/src/craft.c#L3088), [src/interp.c:437](file:///d:/SWRIPMUD/src/interp.c#L437)
- **Symbols:** `do_craft_build`, `craft_begin_build`, `craft_interpret_during_build`, `craft_cleanup_session_after_build`
- **Observed Behavior:** do_craft_build (src/craft.c:3088) compares ch->substate != 1 (literal magic number matching SUB_PAUSE=1 rather than enum symbol or SUB_CRAFT_MENU=19 in mud.h:1060) and craft_cleanup_session_after_build (2976-3016) leaves custom_name/extra_arg uncleared. (Per 10a-verify-code.md, fight.c:269-274 already saves/restores tempsub = ch->substate on normal timer completion unless paused first via craft pause.) craft_begin_build (3258) rolls number_percent() >= chance (skill 100 fails 1% of the time), and craft_interpret_during_build (3279-3332) returns false for use/base/name/set/list/help, falling into interp.c:442-450 which aborts the timer.
- **Why Unfinished:** Crafting timer state machine mixes numeric substate constants, off-by-one roll bounds, and incomplete active-build command filtering.
- **Fix Spec:** Use SUB_PAUSE explicitly (and ensure SUB_CRAFT_MENU restoration after paused-resume completion), clear custom_name/extra_arg in craft_cleanup_session_after_build, change failure check to number_percent() > chance, and intercept list/help/mutating craft subcommands in craft_interpret_during_build without accidentally triggering timer abort.

### STUB-063: Craft UX & loader gaps: craft_show_session hides slot types/vnums/items, list/select name mismatch, silent loader fallbacks, 2/18 hardcoded fallback
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S4-021` | **Prior Audit Ref:** None
- **Locations:** [src/craft.c:2171](file:///d:/SWRIPMUD/src/craft.c#L2171), [src/craft.c:697](file:///d:/SWRIPMUD/src/craft.c#L697)
- **Symbols:** `craft_show_session`, `craft_show_recipe_list`, `craft_find_recipe`, `craft_load_recipes`, `build_craft_recipes`
- **Observed Behavior:** craft_show_session (2171-2200) hides slot item_type/item_vnum constraints and currently assigned objects; craft_show_recipe_list (2256-2272) lists display_name ('Energy Shield') while craft_find_recipe (2245-2254) matches only internal name ('shield'); craft_load_recipes (697-786) turns invalid Gsn strings silently into -1 (unrestricted) and defaults bad RoomReq/OutputMode/bool values without bug(); build_craft_recipes() fallback (1931-2067) populates only 2 of 18 recipes (armor, bowcaster).
- **Why Unfinished:** Recipe display, lookup UX, and file parser diagnostics were left minimal during initial craft data-driven refactor.
- **Fix Spec:** Show slot requirements (type/vnum) and selected item names in craft_show_session; support matching both name and display_name (and display both in list) in craft_find_recipe/craft_show_recipe_list; log bug() and skip/flag malformed Gsn/enum/bool lines in craft_load_recipes; either remove stale build_craft_recipes() fallback or sync/warn loudly when craft_recipes.dat fails to load.

### STUB-064: Unused CraftAffectTarget enum in craft.h
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-017` | **Prior Audit Ref:** None
- **Locations:** [src/craft.h:38](file:///d:/SWRIPMUD/src/craft.h#L38)
- **Symbols:** `CraftAffectTarget`, `CraftAffectDef`
- **Observed Behavior:** enum class CraftAffectTarget { AffectValue, AffectDuration }; at src/craft.h:38-42 has zero references anywhere in src/; CraftAffectDef instead uses bool use_duration = false (line 50).
- **Why Unfinished:** Superseded design enum left behind in header after switching CraftAffectDef to a boolean flag.
- **Fix Spec:** Remove the unused CraftAffectTarget enum definition from src/craft.h:38-42.

---

## 5. World Tick, Staff Tools & MUDProg Engine (15 Findings)

### STUB-065: Fix hardcoded spell SN 52 mismatch in mapper.c:do_draw that breaks world scanner #32232
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `STUB-S05-013` | **Prior Audit Ref:** `AUD-293`
- **Locations:** [src/mapper.c:115](file:///d:/SWRIPMUD/src/mapper.c#L115), [area/space.are:2099](file:///d:/SWRIPMUD/area/space.are#L2099), [system/skills.dat:993](file:///d:/SWRIPMUD/system/skills.dat#L993)
- **Symbols:** `do_draw`, `render_room_map`
- **Observed Behavior:** do_draw() at src/mapper.c:115 checks 'if (device->value[3] != 52)'. In system/skills.dat, sn 52 is 'poison' (Slot 33), whereas 'know essence' (Slot 53, system/skills.dat:993) is sn 50. The only scanner object in the active world (area/space.are:2093-2100, #32232) has value[3]=53 (Slot 53), which db.c:1691 converts via slot_lookup(53) to sn 50—so do_draw always rejects #32232. Additionally, render_room_map() at src/mapper.c:46 skips vertical exits (DIR_UP/DIR_DOWN) with no indicator.
- **Why Unfinished:** Hardcoded skill index 52 drifted from skills.dat and AUD-293 repaired map rendering without fixing the SN check.
- **Fix Spec:** Replace 'device->value[3] != 52' at src/mapper.c:115 with 'device->value[3] != skill_lookup("know essence")' (guarding against -1), and optionally annotate 'X'/'O' cells or borders when DIR_UP/DIR_DOWN exits exist.

### STUB-066: Remove #if 0 legacy do_owhere implementation in act_wiz.c
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `STUB-S05-001` | **Prior Audit Ref:** None
- **Locations:** [src/act_wiz.c:1879](file:///d:/SWRIPMUD/src/act_wiz.c#L1879)
- **Symbols:** `do_owhere`
- **Observed Behavior:** src/act_wiz.c:1879-1973 contains a 95-line #if 0 block defining an older Altrag do_owhere (with nesthunt), immediately followed by the active tabular do_owhere at src/act_wiz.c:1981-2058.
- **Why Unfinished:** Legacy #if 0 implementation was left in place after the active do_owhere replaced it.
- **Fix Spec:** Delete the #if 0..#endif block at src/act_wiz.c:1879-1973.

### STUB-067: Remove #if 0 legacy reboot_check and disabled tick comments in update.c
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `STUB-S05-002` | **Prior Audit Ref:** None
- **Locations:** [src/update.c:2631](file:///d:/SWRIPMUD/src/update.c#L2631), [src/update.c:2431](file:///d:/SWRIPMUD/src/update.c#L2431), [src/update.c:1316](file:///d:/SWRIPMUD/src/update.c#L1316)
- **Symbols:** `reboot_check`, `update_handler`, `char_update`
- **Observed Behavior:** src/update.c:2631-2817 holds a 187-line #if 0 legacy reboot_check(GameContext*, char*) referencing stale DENY_NEW_PLAYERS, while src/update.c:2431 keeps a stale /*reboot_check( game, "" ); Disabled...*/ comment above the active reboot_check(game, 0) call (lines 2435, 2536-2629), and lines 1316-1331 and 2420 retain commented-out bank/salary and auth_update calls.
- **Why Unfinished:** Superseded reboot_check and char_update blocks were disabled via #if 0 and comments instead of deleted.
- **Fix Spec:** Delete the #if 0..#endif block at src/update.c:2631-2817 and remove stale disabled comments at src/update.c:1316-1331, 2420, and 2431-2434.

### STUB-068: Remove dead #ifdef UNDEFD mob_act loop in aggr_update
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `STUB-S05-003` | **Prior Audit Ref:** None
- **Locations:** [src/update.c:2057](file:///d:/SWRIPMUD/src/update.c#L2057)
- **Symbols:** `aggr_update`
- **Observed Behavior:** src/update.c:2057-2081 contains a 25-line #ifdef UNDEFD /* GRUNT! To do */ block calling oprog_wordlist_check with mismatched signature inside aggr_update, superseded by the live mob_act_list loop at src/update.c:2084-2147.
- **Why Unfinished:** Unfinished #ifdef UNDEFD prototype loop was left behind when mob_act_list processing was implemented below it.
- **Fix Spec:** Delete the #ifdef UNDEFD..#endif block at src/update.c:2057-2081.

### STUB-069: Remove dead #ifdef and commented-out MUDProg blocks in mud_prog.c
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `STUB-S05-004` | **Prior Audit Ref:** None
- **Locations:** [src/mud_prog.c:208](file:///d:/SWRIPMUD/src/mud_prog.c#L208), [src/mud_prog.c:230](file:///d:/SWRIPMUD/src/mud_prog.c#L230), [src/mud_prog.c:2495](file:///d:/SWRIPMUD/src/mud_prog.c#L2495)
- **Symbols:** `strstr`, `init_supermob`, `oprog_act_trigger`
- **Observed Behavior:** src/mud_prog.c:208-218 defines #ifdef DUNNO_STRSTR fallback strstr, src/mud_prog.c:230-242 keeps an uncompilable #ifdef NOTDEFD supermob_index stub inside init_supermob, and src/mud_prog.c:2495-2509 keeps a commented-out oprog_act_trigger stub superseded by lines 2875-2896.
- **Why Unfinished:** Dead preprocessor and commented-out stubs remain in mud_prog.c after replacements were implemented.
- **Fix Spec:** Remove the #ifdef DUNNO_STRSTR block (src/mud_prog.c:208-218), #ifdef NOTDEFD block (src/mud_prog.c:230-242), and commented-out oprog_act_trigger block (src/mud_prog.c:2495-2509).

### STUB-070: Remove empty name_stamp_stats no-op function and call site
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `STUB-S05-005` | **Prior Audit Ref:** None
- **Locations:** [src/handler.c:3382](file:///d:/SWRIPMUD/src/handler.c#L3382), [src/comm.c:4233](file:///d:/SWRIPMUD/src/comm.c#L4233), [src/mud.h:6705](file:///d:/SWRIPMUD/src/mud.h#L6705)
- **Symbols:** `name_stamp_stats`
- **Observed Behavior:** void name_stamp_stats( CHAR_DATA *ch ) at src/handler.c:3382-3384 has a zero-statement empty body (/* no more silliness */) yet remains declared in src/mud.h:6705 and invoked during character creation at src/comm.c:4233.
- **Why Unfinished:** Function body was emptied without removing its prototype or remaining call site.
- **Fix Spec:** Delete name_stamp_stats from src/handler.c:3381-3384, its declaration at src/mud.h:6705, and its call at src/comm.c:4233.

### STUB-071: Remove obsolete affect_bit_name_obs stub returning empty string
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `STUB-S05-006` | **Prior Audit Ref:** None
- **Locations:** [src/handler.c:2901](file:///d:/SWRIPMUD/src/handler.c#L2901)
- **Symbols:** `affect_bit_name_obs`
- **Observed Behavior:** const std::string affect_bit_name_obs( int vector ) at src/handler.c:2901-2905 unconditionally returns "" with comment '// Obsolete, use bitset_to_string.c_str()' and has zero callers across src/.
- **Why Unfinished:** Legacy wrapper stubbed out during BitSet migration was never deleted.
- **Fix Spec:** Delete affect_bit_name_obs at src/handler.c:2898-2905.

### STUB-072: Remove unfinished debug subcommand xxxobxxx and hidden snoop mm from do_diagnose
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `STUB-S05-016` | **Prior Audit Ref:** None
- **Locations:** [src/grub.c:1602](file:///d:/SWRIPMUD/src/grub.c#L1602), [src/grub.c:1513](file:///d:/SWRIPMUD/src/grub.c#L1513)
- **Symbols:** `do_diagnose`, `diagnose_help`
- **Observed Behavior:** do_diagnose retains an undocumented 'xxxobxxx' branch (src/grub.c:1602-1685) containing five large commented-out diagnostic blocks (lines 1617-1622, 1648-1680) and an undocumented 'mm' subcommand (lines 1513-1559) duplicating do_snoop without loop/min_snoop checks; diagnose_help() (lines 1364-1380) omits time, mm, visit, and xxxobxxx.
- **Why Unfinished:** Author's temporary object debugging scaffold and backdoor snoop copy were left in production code.
- **Fix Spec:** Delete the 'xxxobxxx' (src/grub.c:1602-1685) and 'mm' (src/grub.c:1513-1559) branches from do_diagnose, and document 'time' and 'visit' in diagnose_help() (src/grub.c:1364-1380).

### STUB-073: Implement missing COMMANDO_ABILITY formula in update.c:max_level or retire ability 8
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `STUB-S05-008` | **Prior Audit Ref:** None
- **Locations:** [src/update.c:101](file:///d:/SWRIPMUD/src/update.c#L101), [src/comm.c:3968](file:///d:/SWRIPMUD/src/comm.c#L3968), [src/mud.h:1306](file:///d:/SWRIPMUD/src/mud.h#L1306)
- **Symbols:** `max_level`, `nanny_get_new_class`, `COMMANDO_ABILITY`
- **Observed Behavior:** MAX_ABILITY is 9 (src/mud.h:760) with COMMANDO_ABILITY=8 (src/mud.h:1306) and ability_name[8]="commando" (src/const.c). Character creation (src/comm.c:3914-3974) offers and accepts 'commando', and update.c:116,152,231 grant bonuses when main_ability == COMMANDO_ABILITY. However, max_level() (src/update.c:101-331) has no 'if ( ability == COMMANDO_ABILITY )' branch, so URANGE(1, level, 150) at line 319 clamps Commando max level to 1, and system/skills.dat has 0 Guild 8 skills.
- **Why Unfinished:** Commando was half-added as a 9th ability (chargen, ability_name, cross-ability bonuses) and skipped in act_info.c:4601,4724 without a max_level formula or guild skills.
- **Fix Spec:** Add 'if ( ability == COMMANDO_ABILITY )' in src/update.c:max_level() (proposed default: base 100 when main_ability==COMMANDO_ABILITY, 50 for COMBAT_ABILITY, 25 for HUNTING/SMUGGLING, plus perm_str+perm_dex+perm_con and combat racial offsets), remove the COMMANDO_ABILITY skips at act_info.c:4601,4724, and assign commando skills in system/skills.dat (or cleanly remove COMMANDO_ABILITY from mud.h, const.c, comm.c, and update.c).

### STUB-074: Complete removal of half-disabled COND_FULL/COND_THIRST branches in gain_condition
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `STUB-S05-009` | **Prior Audit Ref:** None
- **Locations:** [src/update.c:611](file:///d:/SWRIPMUD/src/update.c#L611), [src/update.c:687](file:///d:/SWRIPMUD/src/update.c#L687), [src/misc.c:1718](file:///d:/SWRIPMUD/src/misc.c#L1718)
- **Symbols:** `gain_condition`, `char_update`
- **Observed Behavior:** Hunger/thirst decay and regen penalties are commented out in hit_gain/mana_gain/move_gain (src/update.c:406-412,452-458,493-500), char_update (lines 1440-1452), and gain_condition cases 0 and 1 (lines 613-634,656-676), yet gain_condition lines 687-731 still emit hunger/thirst warnings at 2 and 3, callers in misc.c:737,1718,1808 still invoke gain_condition, and reaching 0 hits bug("Gain_condition: invalid condition type %d") at line 643.
- **Why Unfinished:** Hunger and thirst mechanics were only partially commented out in 2004, leaving orphaned switch arms and an error-logging gap at condition 0.
- **Fix Spec:** Aligned COND_FULL/COND_THIRST decision (with S07-002): Proposed default — Remove the orphaned COND_FULL/COND_THIRST switch cases at src/update.c:687-731 and commented-out blocks (406-412, 452-458, 493-500, 613-634, 656-676, 1440-1452), returning early in gain_condition for COND_FULL/COND_THIRST (alternative: restore hunger/thirst decay and regen penalties across update.c and misc.c).

### STUB-075: Remove dead norecall($n) FALSE stub from mprog_do_ifcheck and help.are
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `STUB-S05-010` | **Prior Audit Ref:** None
- **Locations:** [src/mud_prog.c:889](file:///d:/SWRIPMUD/src/mud_prog.c#L889), [area/help.are:5727](file:///d:/SWRIPMUD/area/help.are#L5727)
- **Symbols:** `mprog_do_ifcheck`
- **Observed Behavior:** mprog_do_ifcheck() at src/mud_prog.c:889-890 implements 'if ( !str_cmp( chck, "norecall" ) ) return FALSE;' unconditionally while area/help.are:5727 still lists Norecall as a valid MUDProg ifcheck.
- **Why Unfinished:** ROOM_NO_RECALL was removed from RoomFlags in SWR, leaving the ifcheck as an always-false stub.
- **Fix Spec:** Remove the dead 'norecall' ifcheck arm at src/mud_prog.c:889-890 and remove the stale Norecall/Isdevoted entries from area/help.are:5727 (unless ROOM_NO_RECALL is reintroduced).

### STUB-076: Implement or remove RANDIW_PROG and SPEECHIW_PROG trigger flags
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `STUB-S05-011` | **Prior Audit Ref:** None
- **Locations:** [src/mud_comm.c:48](file:///d:/SWRIPMUD/src/mud_comm.c#L48), [src/mud.h:7150](file:///d:/SWRIPMUD/src/mud.h#L7150), [src/db.c:5727](file:///d:/SWRIPMUD/src/db.c#L5727)
- **Symbols:** `mprog_type_to_name`, `RANDIW_PROG`, `SPEECHIW_PROG`
- **Observed Behavior:** RANDIW_PROG (BV23) and SPEECHIW_PROG (BV24) are defined in src/mud.h:7150-7151 and parsed by mprog_name_to_type() in src/db.c:5727-5728, but are missing from mprog_type_to_name() in src/mud_comm.c:48-82 (returning 'ERROR_PROG') and have no trigger dispatchers in src/mud_prog.c.
- **Why Unfinished:** Worn/in-world object MUDProg flags were defined and wired into the area loader but never wired to mprog_type_to_name or runtime triggers.
- **Fix Spec:** Add RANDIW_PROG/SPEECHIW_PROG cases to src/mud_comm.c:mprog_type_to_name() and dispatch worn-object random/speech triggers in src/mud_prog.c & src/update.c (or remove RANDIW_PROG/SPEECHIW_PROG from mud.h:7150-7151 and db.c:5727-5728 since 0 areas currently use them).

### STUB-077: Retire inert APPLY_PALM affect slot from builder tables or handle legacy loads cleanly
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `PARTIAL-FIX` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `STUB-S05-007` | **Prior Audit Ref:** `AUD-320`
- **Locations:** [src/handler.c:949](file:///d:/SWRIPMUD/src/handler.c#L949), [src/handler.c:2859](file:///d:/SWRIPMUD/src/handler.c#L2859), [src/mud.h:3019](file:///d:/SWRIPMUD/src/mud.h#L3019)
- **Symbols:** `affect_modify`, `affect_loc_name`, `APPLY_PALM`
- **Observed Behavior:** affect_modify() at src/handler.c:949 has 'case APPLY_PALM: /* Reserved in saved affects; no active modifier. */ break;' while mud.h:3019, handler.c:2859, build.c:381, and player.c:441 still expose 'palm' with no gsn_palm skill in SWRIPMUD.
- **Why Unfinished:** AUD-320 silenced the unknown-location bug log with a no-op break, leaving builders able to attach a non-functional APPLY_PALM affect.
- **Fix Spec:** Remove 'palm' from builder-editable a_types (src/build.c:381) and reject APPLY_PALM in affect creation while mapping any legacy numeric 38 on load to APPLY_NONE, or remove APPLY_PALM completely from mud.h:3019, handler.c:949,2859, and player.c:441 if no saved objects/pfiles reference 38.

### STUB-078: Implement SWR pfile backing and lookup tables for do_grub
- **Class:** `FEATURE-GATE` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `STUB-S05-014` | **Prior Audit Ref:** None
- **Locations:** [src/grub.c:1161](file:///d:/SWRIPMUD/src/grub.c#L1161), [src/grub.c:1149](file:///d:/SWRIPMUD/src/grub.c#L1149)
- **Symbols:** `do_grub`, `gr_read`
- **Observed Behavior:** gr_read() at src/grub.c:1161 opens SYSTEM_DIR "grub.dat", which does not exist anywhere in system/ and has no writer in src/, so 'grub' always prints 'Grub data file is not available.' Furthermore, gr_read() lines 1149-1159 use hardcoded SMAUG 1.4 medieval fantasy race ('Hu','El','Dw'), class ('MCTWVDRAPN'), clan ('Gui','DS '), and council arrays.
- **Why Unfinished:** SMAUG pfile query command was imported without SWR data tables or a grub.dat builder/live pfile scanner.
- **Fix Spec:** Replace the hardcoded SMAUG race/class/clan/council arrays in src/grub.c:1149-1159 with race_table, ability_name, and clan lookups, and implement a 'grub rebuild' subcommand (or direct PLAYER_DIR scan) generating GR_STRUCT records from saved player files.

### STUB-079: Expand ogrub item type and affect tables for all 104 SWR ITEM_* types
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `STUB-S05-015` | **Prior Audit Ref:** None
- **Locations:** [src/grub.c:218](file:///d:/SWRIPMUD/src/grub.c#L218), [src/grub.c:367](file:///d:/SWRIPMUD/src/grub.c#L367), [src/mud.h:2678](file:///d:/SWRIPMUD/src/mud.h#L2678)
- **Symbols:** `go_otype_to_disp`, `go_accum_aff`
- **Observed Behavior:** go_otype_to_disp() at src/grub.c:218-257 maps only 36 ITEM_* constants and returns '??' for 68 of the 104 item types defined in src/mud.h:2678 (e.g., ITEM_LANDMINE, ITEM_RAWSPICE, ITEM_DURAPLAST, ITEM_BATTERY, ITEM_TOOLKIT, ITEM_DISGUISE, ITEM_CARGO, ITEM_RESOURCE, ITEM_MATERIAL, ITEM_SALVAGE). go_accum_aff() at src/grub.c:367-392 omits APPLY_CHA and APPLY_MOVE.
- **Why Unfinished:** ogrub display and affect tables were not updated when SWRIPMUD added 60+ Star Wars item types.
- **Fix Spec:** Add distinct 2-character display codes for all ITEM_* entries up to ITEMTYPE_MAX in src/grub.c:218-257, and add CHA/MOVE fields to GO_STRUCT, go_init(), go_accum_aff(), and go_display().

---

## 6. Force Powers, Skills & Combat (34 Findings)

### STUB-080: Implement check_illegal_psteal protection in do_steal
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-012` | **Prior Audit Ref:** None
- **Locations:** [src/skills.c:1866](file:///d:/SWRIPMUD/src/skills.c#L1866), [src/skills.c:4027](file:///d:/SWRIPMUD/src/skills.c#L4027)
- **Symbols:** `check_illegal_psteal`, `do_steal`
- **Observed Behavior:** check_illegal_psteal (skills.c:4027-4030) unconditionally returns FALSE, allowing players to steal from unauthed newbies, immortals, or protected targets.
- **Why Unfinished:** SMAUG pkill-based psteal check was stripped down to return FALSE without replacing it with SWR newbie/immortal/consent guards.
- **Fix Spec:** In check_illegal_psteal (skills.c:4027), return TRUE when !IS_NPC(victim) and (NOT_AUTHED(victim) || IS_IMMORTAL(victim) || (!IS_NPC(ch) && BV_IS_SET(ch->act, PLR_NICE))).

### STUB-081: Remove 28 dormant legacy fantasy spell_* functions from magic.c, tables.c, and mud.h
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-001 (merged: S2-003 (partial))` | **Prior Audit Ref:** `AUD-302`
- **Locations:** [src/magic.c:1791](file:///d:/SWRIPMUD/src/magic.c#L1791), [src/magic.c:3573](file:///d:/SWRIPMUD/src/magic.c#L3573), [src/magic.c:5991](file:///d:/SWRIPMUD/src/magic.c#L5991)
- **Symbols:** `spell_acid_blast`, `spell_burning_hands`, `spell_call_lightning`, `spell_change_sex`, `spell_chill_touch`, `spell_colour_spray`, `spell_control_weather`, `spell_create_food`, `spell_create_water`, `spell_enchant_weapon`, `spell_faerie_fire`, `spell_faerie_fog`, `spell_magic_missile`, `spell_word_of_recall`, `spell_acid_breath`, `spell_fire_breath`, `spell_frost_breath`, `spell_gas_breath`, `spell_lightning_breath`, `spell_animate_dead`, `spell_polymorph`, `make_poly_mob`, `spell_ethereal_fist`, `spell_spectral_furor`, `spell_disruption`, `spell_sulfurous_spray`, `spell_caustic_fount`, `spell_acetum_primus`, `spell_midas_touch`
- **Observed Behavior:** 28 fantasy/D&D spell_* functions are declared in mud.h, registered in tables.c spell tables, and compiled in magic.c, but have zero entries in system/skills.dat and zero callers in src/ or area/.
- **Why Unfinished:** Legacy SMAUG/D&D spells were left compiled and registered as dormant dead code rather than wired or removed.
- **Fix Spec:** Delete the 28 fantasy spell_* definitions from src/magic.c (including make_poly_mob at magic.c:4460), remove their DECLARE_SPELL_FUN declarations from src/mud.h, remove their entries from skill_function/spell_function/spell_name tables in src/tables.c, and prune orphaned help.are topic 'create water'.

### STUB-082: Add missing ch->in_room guard and fix container value[2] write in spec_customs_alcohol
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `PARTIAL-FIX` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S06-027` | **Prior Audit Ref:** `AUD-252`
- **Locations:** [src/special.c:501](file:///d:/SWRIPMUD/src/special.c#L501), [src/special.c:587](file:///d:/SWRIPMUD/src/special.c#L587)
- **Symbols:** `spec_customs_alcohol`
- **Observed Behavior:** spec_customs_alcohol lacks the if (!ch || !ch->in_room) return FALSE guard added to the other customs specs under AUD-252, and line 587 writes obj->value[2] = 0 instead of content->value[2] = 0 when clamping an invalid liquid inside a container.
- **Why Unfinished:** AUD-252 guarded the sibling customs procs and missed spec_customs_alcohol, leaving an old copy-paste bug on line 587.
- **Fix Spec:** Add if (!ch || !ch->in_room) return FALSE; at special.c:503 and change obj->value[2] = 0 to content->value[2] = 0 at special.c:587.

### STUB-083: Make spell_cause_critical static and remove its unused tables.c/mud.h registration
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S06-003 (merged: S2-003 (partial))` | **Prior Audit Ref:** `AUD-302`
- **Locations:** [src/magic.c:1980](file:///d:/SWRIPMUD/src/magic.c#L1980), [src/magic.c:1995](file:///d:/SWRIPMUD/src/magic.c#L1995)
- **Symbols:** `spell_cause_critical`, `spell_cause_critical_no_fighting`
- **Observed Behavior:** spell_cause_critical is declared in mud.h and registered in tables.c, yet is never wired in skills.dat; its only caller is spell_cause_critical_no_fighting (magic.c:1995, wired as 'choke') for NPC targets.
- **Why Unfinished:** Choke switched to spell_cause_critical_no_fighting while leaving spell_cause_critical exported in the spell dispatch tables.
- **Fix Spec:** Mark spell_cause_critical static in src/magic.c and remove its DECLARE_SPELL_FUN from src/mud.h and entry from src/tables.c.

### STUB-084: Remove dead commented-out say_spell no-op and call site
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S06-006` | **Prior Audit Ref:** None
- **Locations:** [src/magic.c:450](file:///d:/SWRIPMUD/src/magic.c#L450), [src/magic.c:1471](file:///d:/SWRIPMUD/src/magic.c#L1471)
- **Symbols:** `say_spell`, `do_cast`
- **Observed Behavior:** say_spell (magic.c:450-463) has its entire body commented out and immediately returns; do_cast still calls it at magic.c:1471.
- **Why Unfinished:** Legacy SMAUG arcane chant output was commented out for SWR without removing the stub function and call site.
- **Fix Spec:** Remove say_spell definition/prototype in src/magic.c and its call in do_cast (magic.c:1470-1471), since successful_casting/Hitroom already emit room flavor.

### STUB-085: Remove unimplemented personal_lookup stub returning -1
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S06-007` | **Prior Audit Ref:** None
- **Locations:** [src/magic.c:103](file:///d:/SWRIPMUD/src/magic.c#L103)
- **Symbols:** `personal_lookup`
- **Observed Behavior:** personal_lookup (magic.c:103-106) unconditionally returns -1; TYPE_PERSONAL skills are unimplemented and get_skilltype returns NULL for TYPE_PERSONAL.
- **Why Unfinished:** Placeholder lookup function from SMAUG personal-skill stubs.
- **Fix Spec:** Delete personal_lookup from src/magic.c and any declaration in src/mud.h.

### STUB-086: Return rSPELL_FAILED in spell_create_mob when skill->value is 0
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S06-009` | **Prior Audit Ref:** None
- **Locations:** [src/magic.c:5400](file:///d:/SWRIPMUD/src/magic.c#L5400)
- **Symbols:** `spell_create_mob`
- **Observed Behavior:** spell_create_mob returns rNONE without creating any mob when vnum == 0 (magic.c:5400-5403), causing do_cast to treat a missing-vnum mob spell as successful and grant Force XP.
- **Why Unfinished:** Placeholder comment 'Add predetermined mobiles here' returns rNONE on vnum == 0.
- **Fix Spec:** Log bug("spell_create_mob: missing vnum for sn %d", sn) and return rSPELL_FAILED when vnum <= 0.

### STUB-087: Fix identical SF_PKSENSITIVE branches in spell_blindness and spell_sleep
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S06-010` | **Prior Audit Ref:** None
- **Locations:** [src/magic.c:1824](file:///d:/SWRIPMUD/src/magic.c#L1824), [src/magic.c:3441](file:///d:/SWRIPMUD/src/magic.c#L3441)
- **Symbols:** `spell_blindness`, `spell_sleep`
- **Observed Behavior:** Both spell_blindness (magic.c:1824-1828) and spell_sleep (magic.c:3441-3445) execute tmp = level in both the SF_PKSENSITIVE if-branch and else-branch.
- **Why Unfinished:** PK-sensitive save level scaling was flattened to level without removing or completing the conditional.
- **Fix Spec:** Set tmp = level / 2 in the SF_PKSENSITIVE !IS_NPC(ch) && !IS_NPC(victim) branch of spell_blindness and spell_sleep, matching check_save (magic.c:4681).

### STUB-088: Remove dead 'adept' no-op branch and syntax token from do_sset
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S06-011` | **Prior Audit Ref:** None
- **Locations:** [src/skills.c:623](file:///d:/SWRIPMUD/src/skills.c#L623), [src/skills.c:1021](file:///d:/SWRIPMUD/src/skills.c#L1021)
- **Symbols:** `do_sset`
- **Observed Behavior:** do_sset advertises 'adept' in its field help text (skills.c:623), yet the handler at skills.c:1021-1024 silently returns without modifying anything or sending feedback.
- **Why Unfinished:** SKILLTYPE has no adept field (adept is computed dynamically in learn_from_success), leaving a stale no-op branch.
- **Fix Spec:** Remove 'adept' from do_sset syntax help at skills.c:623 and delete the empty if (!str_cmp(arg2, "adept")) branch at skills.c:1021-1024.

### STUB-089: Remove empty learn_from_failure no-op and its 35+ dead call sites
- **Class:** `EMPTY-NOOP` | **Origin:** `PARTIAL-FIX` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-013` | **Prior Audit Ref:** `AUD-309`
- **Locations:** [src/skills.c:1316](file:///d:/SWRIPMUD/src/skills.c#L1316)
- **Symbols:** `learn_from_failure`
- **Observed Behavior:** learn_from_failure (skills.c:1316-1319) is a 0-statement function that does nothing, while 35+ call sites across skills.c, swskills.c, magic.c, track.c, and space2.c still invoke it.
- **Why Unfinished:** Failure learning was disabled via an empty body rather than removing the unused function and call sites.
- **Fix Spec:** Delete learn_from_failure from src/skills.c and src/mud.h and remove its no-op call sites across src/*.c (unless design opts to restore 1-point failure gains).

### STUB-090: Restore ROOM_NO_RECALL check in do_recall for non-immortals
- **Class:** `FEATURE-GATE` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S06-014` | **Prior Audit Ref:** None
- **Locations:** [src/skills.c:3027](file:///d:/SWRIPMUD/src/skills.c#L3027)
- **Symbols:** `do_recall`
- **Observed Behavior:** Lines 3027-3031 comment out the ROOM_NO_RECALL check in do_recall, permitting builders/casters to recall out of ROOM_NO_RECALL rooms.
- **Why Unfinished:** ROOM_NO_RECALL guard was commented out instead of gated on !IS_IMMORTAL(ch).
- **Fix Spec:** Uncomment lines 3027-3031 in src/skills.c gated by if (get_trust(ch) < LEVEL_IMMORTAL && BV_IS_SET(ch->in_room->room_flags, ROOM_NO_RECALL)).

### STUB-091: Remove empty death_cry stub and its mud_prog.c call site
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-019` | **Prior Audit Ref:** None
- **Locations:** [src/fight.c:2164](file:///d:/SWRIPMUD/src/fight.c#L2164), [src/mud_prog.c:2110](file:///d:/SWRIPMUD/src/mud_prog.c#L2110)
- **Symbols:** `death_cry`
- **Observed Behavior:** death_cry (fight.c:2164-2168) is an empty { return; } function still invoked by mud_prog.c:2110.
- **Why Unfinished:** SMAUG death-cry broadcast was gutted in SWR without removing the stub or its remaining caller.
- **Fix Spec:** Delete death_cry from src/fight.c and src/mud.h, and remove the death_cry(mob) call at src/mud_prog.c:2110 (or restore directional room death cries).

### STUB-092: Add WEAPON_VIBRO_AXE battery charge check in one_hit
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S06-022` | **Prior Audit Ref:** None
- **Locations:** [src/fight.c:1017](file:///d:/SWRIPMUD/src/fight.c#L1017), [src/update.c:1661](file:///d:/SWRIPMUD/src/update.c#L1661)
- **Symbols:** `one_hit`
- **Observed Behavior:** update.c:1661 drains value[4] on both WEAPON_VIBRO_BLADE and WEAPON_VIBRO_AXE and magic.c:2924 displays charges for both, yet fight.c:1017 only checks WEAPON_VIBRO_BLADE for uncharged damage penalty (dam /= 3).
- **Why Unfinished:** WEAPON_VIBRO_AXE was omitted from the melee charge check in one_hit.
- **Fix Spec:** Extend the check at fight.c:1016-1026 to `(dt == (TYPE_HIT + WEAPON_VIBRO_BLADE) || dt == (TYPE_HIT + WEAPON_VIBRO_AXE))` and adjust message text for vibro-axe vs vibro-blade.

### STUB-093: Remove unreachable !victim descriptor close, empty !npcvict branch, and commented legacy block in raw_kill
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S06-023` | **Prior Audit Ref:** None
- **Locations:** [src/fight.c:1735](file:///d:/SWRIPMUD/src/fight.c#L1735), [src/fight.c:2397](file:///d:/SWRIPMUD/src/fight.c#L2397), [src/fight.c:2458](file:///d:/SWRIPMUD/src/fight.c#L2458)
- **Symbols:** `raw_kill`, `damage_optional_fighting`
- **Observed Behavior:** raw_kill returns at :2188 if !victim and never nulls victim until :2414, making :2397-2407 dead unreachable code (which would close the first PC descriptor if ever reached); :1735-1738 is an empty if (!npcvict) {} block; :2458-2497 is a 40-line commented-out block.
- **Why Unfinished:** Leftover Merc/SMAUG death refactor remnants.
- **Fix Spec:** Delete the empty if (!npcvict) {} at fight.c:1735-1738, the unreachable if (!victim) block at fight.c:2397-2407, and the commented legacy block at fight.c:2458-2497.

### STUB-094: Remove commented-out dead spec_random_pop stub in special.c
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S06-028` | **Prior Audit Ref:** None
- **Locations:** [src/special.c:1350](file:///d:/SWRIPMUD/src/special.c#L1350)
- **Symbols:** `spec_random_pop`
- **Observed Behavior:** Lines 1350-1361 contain an unfinished, commented-out spec_random_pop function body.
- **Why Unfinished:** Abandoned draft special proc left commented at EOF.
- **Fix Spec:** Delete the commented-out spec_random_pop block at src/special.c:1350-1361.

### STUB-095: Remove 6 inert legacy skill rows (gemcutting, bite, claw, sting, tail, brew) from skills.dat
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-030` | **Prior Audit Ref:** None
- **Locations:** [system/skills.dat:1824](file:///d:/SWRIPMUD/system/skills.dat#L1824), [system/skills.dat:3281](file:///d:/SWRIPMUD/system/skills.dat#L3281), [system/skills.dat:3321](file:///d:/SWRIPMUD/system/skills.dat#L3321)
- **Symbols:** `gsn_gemcutting`, `gsn_bite`, `gsn_claw`, `gsn_sting`, `gsn_tail`, `gsn_brew`
- **Observed Behavior:** gemcutting (:1824), bite (:3281), claw (:3291), sting (:3301), tail (:3311), and brew (:3321) exist in skills.dat with Code spell_null and zero runtime handlers, combat checks, or craft recipes.
- **Why Unfinished:** Legacy SMAUG/unimplemented placeholder skills retained in skills.dat and db.c ASSIGN_GSN.
- **Fix Spec:** Remove those 6 #SKILL blocks from system/skills.dat and clean up their unused gsn_* declarations/ASSIGN_GSN/APPLY_BREW references in src/db.c, src/mud.h, and src/handler.c.

### STUB-096: Fix 5 Tongue entries in skills.dat having Code spell_smaug instead of spell_null
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S06-031` | **Prior Audit Ref:** None
- **Locations:** [system/skills.dat:2999](file:///d:/SWRIPMUD/system/skills.dat#L2999), [system/skills.dat:3056](file:///d:/SWRIPMUD/system/skills.dat#L3056), [system/skills.dat:3159](file:///d:/SWRIPMUD/system/skills.dat#L3159)
- **Symbols:** `binary`, `devaronese`, `falleen`, `gotalse`, `ithorese`
- **Observed Behavior:** Tongue entries binary (:2999), devaronese (:3056), falleen (:3094), gotalse (:3131), and ithorese (:3159) have Code spell_smaug instead of Code spell_null.
- **Why Unfinished:** Created online via do_sset create skill (skills.c:693 defaults spell_fun = spell_smaug) without resetting Code to spell_null.
- **Fix Spec:** Change Code spell_smaug to Code spell_null on binary, devaronese, falleen, gotalse, and ithorese in system/skills.dat.

### STUB-097: Wire Code do_cutdoor in system/skills.dat (study tracked in S06-015)
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S06-033` | **Prior Audit Ref:** None
- **Locations:** [system/skills.dat:1596](file:///d:/SWRIPMUD/system/skills.dat#L1596)
- **Symbols:** `do_cutdoor`
- **Observed Behavior:** cutdoor (system/skills.dat:1596) lists Code spell_null even though do_cutdoor exists and is registered in tables.c and commands.dat (study at :2763 is tracked in S06-015).
- **Why Unfinished:** skills.dat Code field was left as spell_null instead of naming the skill's do_* handler.
- **Fix Spec:** Set Code do_cutdoor at system/skills.dat:1596 (do_study at :2763 is covered by S06-015).

### STUB-098: Wire 15 dormant Force-compatible spell_* powers into system/skills.dat
- **Class:** `FEATURE-GATE` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-002 (merged: S2-003 (partial))` | **Prior Audit Ref:** `AUD-302`
- **Locations:** [src/magic.c:2342](file:///d:/SWRIPMUD/src/magic.c#L2342), [src/magic.c:4545](file:///d:/SWRIPMUD/src/magic.c#L4545), [system/skills.dat:1371](file:///d:/SWRIPMUD/system/skills.dat#L1371)
- **Symbols:** `spell_curse`, `spell_locate_object`, `spell_pass_door`, `spell_recharge`, `spell_knock`, `spell_spiral_blast`, `spell_sonic_resonance`, `spell_mind_wrack`, `spell_mind_wrench`, `spell_revive`, `spell_galvanic_whip`, `spell_magnetic_thrust`, `spell_quantum_spike`, `spell_black_hand`, `spell_black_fist`
- **Observed Behavior:** 15 implemented Force-compatible spell_* handlers (4 of which already have help.are topics: curse, pass door, recharge, revive) are registered in tables.c and mud.h but have no system/skills.dat rows, making them unlearnable and uncastable.
- **Why Unfinished:** Abilities were gated out of skills.dat in prior cleanup without adding Force-guild entries or fixing minor typos (magic.c:4560 'You fail to breathe.').
- **Fix Spec:** Add 15 #SKILL Type Spell entries in system/skills.dat (Guild 7) for curse (Slot 304, L25), locate object (Slot 305, L22), pass door (Slot 306, L30), recharge (Slot 308, L25), knock (Slot 309, L20), spiral blast (Slot 310, L65, Align -1001), sonic resonance (Slot 311, L40, Align -1001), mind wrack (Slot 312, L30, Align -1001), mind wrench (Slot 313, L38, Align -1001), revive (Slot 314, L18), galvanic whip (Slot 315, L16, Align -1001), magnetic thrust (Slot 316, L35, Align -1001), quantum spike (Slot 317, L92, Align -1001), black hand (Slot 318, L12, Align -1001), black fist (Slot 319, L32, Align -1001), and replace 'You fail to breathe.' at magic.c:4560 with 'You cannot channel that energy here.'.

### STUB-099: Implement PC target affect stripping in spell_dispel_magic
- **Class:** `EXPLICIT-STUB` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-004` | **Prior Audit Ref:** None
- **Locations:** [src/magic.c:2469](file:///d:/SWRIPMUD/src/magic.c#L2469)
- **Symbols:** `spell_dispel_magic`
- **Observed Behavior:** Casting 'dispel force' (spell_dispel_magic) on another player prints 'You can't do that... yet.' and returns rSPELL_FAILED.
- **Why Unfinished:** Lines 2469-2473 explicitly stub out non-NPC targets before the affect-removal logic.
- **Fix Spec:** Replace the !IS_NPC(victim) stub at magic.c:2469-2473 with safe/PK-validated PC affect removal using affect_remove() on a randomly chosen non-intrinsic affect (preserving racial race_table[victim->race].affected bits) and emitting successful_casting.

### STUB-100: Fix ITEM_BOOK check and mortal gating on do_study
- **Class:** `FEATURE-GATE` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-015` | **Prior Audit Ref:** None
- **Locations:** [src/skills.c:4263](file:///d:/SWRIPMUD/src/skills.c#L4263), [src/skills.c:4274](file:///d:/SWRIPMUD/src/skills.c#L4274), [system/skills.dat:2763](file:///d:/SWRIPMUD/system/skills.dat#L2763)
- **Symbols:** `do_study`
- **Observed Behavior:** do_study checks ITEM_BOOK at skills.c:4274, but earlier guard at skills.c:4263-4268 rejects anything not ITEM_STAFF/WAND/SCROLL; additionally commands.dat:4163 gates 'study' at Level 105 and skills.dat:2763 sets Code spell_null.
- **Why Unfinished:** Partial edit added ITEM_BOOK to the inner condition without updating the early type guard or command/skill wiring.
- **Fix Spec:** Add obj->item_type != ITEM_BOOK to the guard at skills.c:4263-4264, set Code do_study in system/skills.dat:2763, and lower study Level in system/commands.dat:4163 from 105 to 1.

### STUB-101: Fix do_bind silent return and unreachable NPC handling in aff_paralysis
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-016` | **Prior Audit Ref:** None
- **Locations:** [src/swskills.c:3017](file:///d:/SWRIPMUD/src/swskills.c#L3017), [src/swskills.c:3023](file:///d:/SWRIPMUD/src/swskills.c#L3023), [src/swskills.c:3048](file:///d:/SWRIPMUD/src/swskills.c#L3048)
- **Symbols:** `do_bind`, `aff_paralysis`
- **Observed Behavior:** do_bind deducts 10 alignment and applies WAIT_STATE at swskills.c:3013-3015, then silently returns with no output at swskills.c:3023-3024 if victim->position != POS_STUNNED; line 3017 also rejects all NPCs, making IS_NPC(victim) handling in aff_paralysis (swskills.c:3048-3053) dead code.
- **Why Unfinished:** Incomplete guard ordering and contradictory NPC rejection between do_bind and aff_paralysis.
- **Fix Spec:** Check if (victim->position != POS_STUNNED) { send_to_char("You will have to stun them first.\n", ch); return; } before deducting alignment/WAIT_STATE at swskills.c:3013, and either allow binding non-exempt NPCs (removing IS_NPC(victim) from :3017) or prune dead IS_NPC(victim) code in aff_paralysis:3048-3053.

### STUB-102: Unify or separate do_disguise/cloak and integrate ITEM_DISGUISE crafting
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-017` | **Prior Audit Ref:** None
- **Locations:** [src/swskills.c:609](file:///d:/SWRIPMUD/src/swskills.c#L609), [system/skills.dat:1581](file:///d:/SWRIPMUD/system/skills.dat#L1581), [system/skills.dat:1644](file:///d:/SWRIPMUD/system/skills.dat#L1644)
- **Symbols:** `do_disguise`
- **Observed Behavior:** Both 'cloak' (Guild 7 Force) and 'disguise' (Guild 4 Smuggling) in skills.dat point to do_disguise (swskills.c:594), which only sets pcdata->title, ignores ITEM_DISGUISE objects crafted via craft_recipes.dat:553, and hardcodes gsn_disguise precedence at swskills.c:609.
- **Why Unfinished:** Crafted disguise items and dual Force/Smuggling skill rows were never reconciled with do_disguise.
- **Fix Spec:** Give 'cloak' a dedicated do_cloak Force-skill or pass distinct command context so Force cloak trains gsn_cloak, and update do_disguise to either require/consume an equipped/carried ITEM_DISGUISE or use ITEM_DISGUISE objects directly to set DISGUISE(ch).

### STUB-103: Add AFF_ICESHIELD retaliation and remove duplicate check in one_hit
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-021` | **Prior Audit Ref:** None
- **Locations:** [src/fight.c:1152](file:///d:/SWRIPMUD/src/fight.c#L1152), [src/mud.h:2295](file:///d:/SWRIPMUD/src/mud.h#L2295)
- **Symbols:** `one_hit`
- **Observed Behavior:** one_hit (fight.c:1152-1166) retaliates for AFF_FIRESHIELD and AFF_SHOCKSHIELD, omits AFF_ICESHIELD (mud.h:2295, editable in build.c:186), and duplicates the return guard at lines 1158-1159.
- **Why Unfinished:** AFF_ICESHIELD was added to mud.h, build.c, and handler.c without wiring combat retaliation in fight.c.
- **Fix Spec:** Remove the duplicate retcode check at fight.c:1158-1159 and add an AFF_ICESHIELD retaliation block using off_shld_lvl(victim, ch) to deal cold spell damage (e.g. cold RIS_COLD hit or spell_chill_touch/frost effect).

### STUB-104: Fix swapped punch/stun wiring between skills.dat and commands.dat
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-029` | **Prior Audit Ref:** None
- **Locations:** [system/skills.dat:2387](file:///d:/SWRIPMUD/system/skills.dat#L2387), [system/skills.dat:2775](file:///d:/SWRIPMUD/system/skills.dat#L2775), [system/commands.dat:4097](file:///d:/SWRIPMUD/system/commands.dat#L4097)
- **Symbols:** `do_punch`, `do_stun`
- **Observed Behavior:** 'punch' in skills.dat:2387 has Code spell_null and no commands.dat entry (making punch unexecutable by players), while 'stun' in skills.dat:2775 has Code do_punch (Minlevel 105, no Guild) and commands.dat:4097 gates do_stun at Level 101.
- **Why Unfinished:** Swapped Code pointers and immortal-level gate left both combat skills miswired.
- **Fix Spec:** Set Code do_punch on 'punch' in system/skills.dat:2387 (and register 'punch' -> do_punch at Level 1 in system/commands.dat), set Code do_stun and Guild 0 (Minlevel 55) on 'stun' in system/skills.dat:2775, and lower 'stun' Level in system/commands.dat:4100 from 101 to 1.

### STUB-105: Unlock 5 mortal-gated live skills/spells in system/skills.dat
- **Class:** `FEATURE-GATE` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-032` | **Prior Audit Ref:** `AUD-021`
- **Locations:** [system/skills.dat:70](file:///d:/SWRIPMUD/system/skills.dat#L70), [system/skills.dat:2124](file:///d:/SWRIPMUD/system/skills.dat#L2124), [system/skills.dat:2582](file:///d:/SWRIPMUD/system/skills.dat#L2582)
- **Symbols:** `gsn_makefurniture`, `gsn_slicing`, `gsn_fake_signal`
- **Observed Behavior:** Live subsystems are gated above mortal level 100 or lack a Guild in skills.dat: makefurniture (:2131 Minlevel 101 blocks craft chair/couch), slicing (:2590 Minlevel 105, Guild 7 Force despite engineering teachers 32010 206), fake signal (:1747 Minlevel 105), aqua breath (:87 Minlevel 101, no Guild), dispel dark (:26 Minlevel 105).
- **Why Unfinished:** Thresholds were set >= 101 or assigned to wrong/missing Guild, locking mortals out of live C features.
- **Fix Spec:** Update system/skills.dat: makefurniture Minlevel 30; slicing Guild 2, Minlevel 45; fake signal Minlevel 60; aqua breath Guild 7, Minlevel 20; dispel dark Minlevel 40.

### STUB-106: Handle remaining SA_* action arms in spell_obj_inv
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-008` | **Prior Audit Ref:** None
- **Locations:** [src/magic.c:5197](file:///d:/SWRIPMUD/src/magic.c#L5197), [src/magic.c:5283](file:///d:/SWRIPMUD/src/magic.c#L5283)
- **Symbols:** `spell_obj_inv`
- **Observed Behavior:** spell_obj_inv has empty/pass-through arms for SA_DESTROY, SA_RESIST, SA_SUSCEPT, SA_CHANGE (all return rNONE without effect), and a commented-out SD_FIRE check under SA_CREATE.
- **Why Unfinished:** Generic SMAUG TAR_OBJ_INV dispatcher left several SA_* switch arms unimplemented.
- **Fix Spec:** Return rSPELL_FAILED (with bug() log for unsupported SA_* combinations) on unhandled SA_DESTROY/SA_RESIST/SA_SUSCEPT/SA_CHANGE/SD_FIRE paths in spell_obj_inv so misconfigured spell_smaug object spells fail cleanly instead of awarding Force XP.

### STUB-107: Wire or clean up remaining Force skill help gaps and check_skill/study alignment
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-035` | **Prior Audit Ref:** None
- **Locations:** [system/skills.dat:173](file:///d:/SWRIPMUD/system/skills.dat#L173), [src/magic.c:596](file:///d:/SWRIPMUD/src/magic.c#L596)
- **Symbols:** `spell_smaug`
- **Observed Behavior:** 'create fire' (skills.dat:172-193) is actually an energy-resistance Force buff (AffectEx 'l*5' 28 '3' -1, Hitvict 'You prepare to absorb incoming energy.') with legacy name 'create fire', Flags 512 (SP_MINOR << 9 / SPOW_MASK bits 9..10 per mud.h:2572,2580 — ignored by spell_affect), Value 30, and 'Dice none~'.
- **Why Unfinished:** Renamed/repurposed SMAUG slot left with mismatched 'create fire' name, unused Flags 512, and 'Dice none~'.
- **Fix Spec:** Confirm whether 'create fire' should keep its legacy name or be renamed/aliased to 'energy absorb' (updating help.are and area/ references), clear 'Dice none~', and clarify SP_MINOR Flags 512 handling in spell_affect.

### STUB-108: Handle remaining 28 ATCK_* and 18 DFND_* mob combat flags in fight.c
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `L` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-020` | **Prior Audit Ref:** None
- **Locations:** [src/fight.c:803](file:///d:/SWRIPMUD/src/fight.c#L803), [src/fight.c:1428](file:///d:/SWRIPMUD/src/fight.c#L1428), [src/mud.h:2338](file:///d:/SWRIPMUD/src/mud.h#L2338)
- **Symbols:** `one_hit`, `damage_optional_fighting`
- **Observed Behavior:** one_hit rolls only number_range(0,6) and handles only ATCK_PUNCH and ATCK_KICK (plus ATCK_TRIP at fight.c:1440 and ATCK_BACKSTAB in update.c:2198), leaving 28 of 32 ATCK_* flags (ATCK_BITE..ATCK_SPIRALBLAST) dead; only 4 of 22 DFND_* flags (PARRY, DODGE, DISARM, GRIP) have runtime readers.
- **Why Unfinished:** SMAUG mob attack/defense bitflags were declared and OLC-editable without implementing their combat dispatch in fight.c.
- **Fix Spec:** Expand one_hit (fight.c:803-830) to sample all set bits in ch->attacks (0..31) and dispatch natural attacks (bite/claw/tail/sting/bash/stun/gouge) and spell attacks (breaths/poison/harm/fireball/colorspray/weaken/spiral_blast) via spell_lookup/do_fun, and add DFND_* healing/buff/iceshield checks in violence_update/damage_optional_fighting (or remove unsupported flags from mud.h/build.c).

### STUB-109: Fix missing/zero ROOM_JAIL_* VNUMs and PLANET_CORUSCANT gap in spec_police / spec_police_jail
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-026` | **Prior Audit Ref:** None
- **Locations:** [src/special.c:33](file:///d:/SWRIPMUD/src/special.c#L33), [src/special.c:728](file:///d:/SWRIPMUD/src/special.c#L728), [src/special.c:906](file:///d:/SWRIPMUD/src/special.c#L906)
- **Symbols:** `spec_police`, `spec_police_jail`
- **Observed Behavior:** 13 ROOM_JAIL_* macros (special.c:33-45) are defined as 0; ROOM_JAIL_ADARI (29108) and ROOM_JAIL_MON_CALAMARI_1/2 (21148/21149) do not exist in active area files; spec_police (:728-746) omits PLANET_CORUSCANT (despite #9000 existing in area/corus.jail); spec_police_jail (:906-933) silently skips all other planets.
- **Why Unfinished:** Planetary jail VNUMs were never populated or mapped for most planets and Adari/Mon Calamari areas lack those room VNUMs.
- **Fix Spec:** Add PLANET_CORUSCANT case to spec_police (special.c:728), map valid existing jail/detention room VNUMs (or fine fallback when no planet jail room exists) for the remaining planets, and resolve/remove nonexistent VNUMs 29108/21148/21149.

### STUB-110: Un-gate process_spell_components or provide Force focus item #43
- **Class:** `FEATURE-GATE` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-005` | **Prior Audit Ref:** None
- **Locations:** [src/magic.c:889](file:///d:/SWRIPMUD/src/magic.c#L889), [system/skills.dat:609](file:///d:/SWRIPMUD/system/skills.dat#L609), [system/skills.dat:1151](file:///d:/SWRIPMUD/system/skills.dat#L1151)
- **Symbols:** `process_spell_components`
- **Observed Behavior:** process_spell_components hardcodes constexpr bool require_spell_components = false (magic.c:889), skipping ~150 lines of component checks and ignoring Components V@43~ on 'force blast wrath' and 'restoration'.
- **Why Unfinished:** A hardcoded false flag bypasses the entire component parser at compile time.
- **Fix Spec:** Set require_spell_components = true in src/magic.c:889 (or remove the gate) and verify Jedi/Sith trainers/shops stock VNUM #43 (limbo.are:940) or replace V@43~ with a Force focus crystal.

### STUB-111: Retain and verify raw_kill questmob completion hook against restored AUD-220 quest system
- **Class:** `FEATURE-GATE` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S06-024` | **Prior Audit Ref:** `AUD-220`
- **Locations:** [src/fight.c:2300](file:///d:/SWRIPMUD/src/fight.c#L2300)
- **Symbols:** `raw_kill`
- **Observed Behavior:** raw_kill (fight.c:2300-2305) checks victim->pIndexData->vnum == ch->questmob and notifies ch of quest completion, but ch->questmob is never assigned while do_aquest (misc.c) is disabled under AUD-220.
- **Why Unfinished:** Depends on AUD-220 quest issuance restoration in Shard 07.
- **Fix Spec:** Keep raw_kill:2300-2305 intact, add char_died(ch) guard if needed, and verify questmob completion E2E alongside AUD-220 restoration in src/misc.c.

### STUB-112: Implement spec_questmaster behavior or wire marker mob for AUD-220
- **Class:** `EMPTY-NOOP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-025` | **Prior Audit Ref:** `AUD-220`
- **Locations:** [src/special.c:140](file:///d:/SWRIPMUD/src/special.c#L140)
- **Symbols:** `spec_questmaster`
- **Observed Behavior:** spec_questmaster (special.c:140-142) is an empty { return FALSE; } stub; no active area mob assigns spec_questmaster and misc.c:3995 checks for it in disabled do_aquest.
- **Why Unfinished:** Left as a trivial empty stub while aquest (AUD-220) was disabled.
- **Fix Spec:** Implement periodic quest-available barks/prompts in spec_questmaster (respecting !IS_AWAKE/fighting/in_room) and assign spec_questmaster to the designated questmaster mob in area/ when restoring AUD-220.

### STUB-113: Populate world ITEM_PIPE/ITEM_HERB prototypes and fix pipeweed in system/herbs.dat
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S06-034` | **Prior Audit Ref:** None
- **Locations:** [system/herbs.dat:1](file:///d:/SWRIPMUD/system/herbs.dat#L1), [system/herbs.dat:10](file:///d:/SWRIPMUD/system/herbs.dat#L10)
- **Symbols:** `herb_table`, `do_smoke`
- **Observed Behavior:** system/herbs.dat loads 6 herbs into herb_table and do_smoke (misc.c:2460) casts them via spell_smaug, but zero ITEM_PIPE (30), ITEM_HERB_CON (31), or ITEM_HERB (32) objects exist in any active area file; pipeweed (herbs.dat:1-7) also omits Code/Target/Affect.
- **Why Unfinished:** Herb/pipe code and data table exist without any active world prototypes or shops selling pipes/herbs.
- **Fix Spec:** Add pipeweed Target 3, Code spell_smaug, and mild Hitvict/Hitroom flavor (or minor move/mental_state effect) in system/herbs.dat, and author at least one ITEM_PIPE, ITEM_HERB_CON, and ITEM_HERB prototype stocked by a cantina/merchant in active area/.

---

## 7. Gameplay, Quests, Economy & Clans (23 Findings)

### STUB-114: Replace hardcoded Lck: ?? and Frc: ?? stubs in do_score and do_oldscore
- **Class:** `EXPLICIT-STUB` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S2-005` | **Prior Audit Ref:** None
- **Locations:** [src/player.c:150](file:///d:/SWRIPMUD/src/player.c#L150), [src/player.c:523](file:///d:/SWRIPMUD/src/player.c#L523)
- **Symbols:** `do_score`, `do_oldscore`, `get_curr_lck`, `get_curr_frc`
- **Observed Behavior:** Both do_score (player.c:150-151) and do_oldscore (player.c:522-529) print literal "Lck: ??  Frc: ??" placeholders rather than calling get_curr_lck(ch) and get_curr_frc(ch).
- **Why Unfinished:** Luck and Force current-stat getters were never wired into the character sheet formatting strings.
- **Fix Spec:** Format %2d with get_curr_lck(ch) and get_curr_frc(ch) in both do_score (player.c:150) and do_oldscore (player.c:523), preserving Frc masking only if design confirms Force stat should stay hidden until FORCE_ABILITY awakening.

### STUB-115: Cross-shard sector_types (SECT_MAX=23) desync across act_move.c sent_total/room_sents/boats, update.c, skills.c, swskills.c, act_obj.c, and space.c
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `V1-002` | **Prior Audit Ref:** None
- **Locations:** [src/act_move.c:109](file:///d:/SWRIPMUD/src/act_move.c#L109), [src/act_move.c:806](file:///d:/SWRIPMUD/src/act_move.c#L806), [src/skills.c:4118](file:///d:/SWRIPMUD/src/skills.c#L4118), [src/swskills.c:693](file:///d:/SWRIPMUD/src/swskills.c#L693), [src/act_obj.c:2521](file:///d:/SWRIPMUD/src/act_obj.c#L2521), [src/update.c:1978](file:///d:/SWRIPMUD/src/update.c#L1978), [src/space.c:10796](file:///d:/SWRIPMUD/src/space.c#L10796)
- **Symbols:** `sent_total`, `room_sents`, `move_char`, `do_scan`, `do_dig`, `do_mine`, `do_bury`, `char_update`
- **Observed Behavior:** Beyond S2-006 (movement_loss[] and sect_names/sect_types), mud.h:3180-3187 inserted 9 new sectors mid-enum (SECT_SPACE=2, SECT_WORLDCITY=3, SECT_INDUSTRIAL=5, SECT_OCEAN=11, SECT_WASTELAND=15, SECT_FROZEN=19, SECT_SWAMP=20, SECT_JUNGLE=21, SECT_LAVA=22, SECT_MAX=23): (1) act_move.c:109-209 initializes sent_total[SECT_MAX] and room_sents[SECT_MAX][26] with only 14 legacy rows, misaligning ambient room descriptions (e.g. SECT_SPACE gets tall-grass field text) and zeroing indices 14..22; (2) act_move.c:806-807, update.c:1978-1979, and space.c:10796-10800 check SECT_WATER_NOSWIM without SECT_OCEAN; (3) do_scan (skills.c:4118-4140), do_dig (skills.c:1564-1575), do_bury (act_obj.c:2521-2535), and do_mine (swskills.c:693-707) omit all 9 new sectors (allowing digging/burying/mining in SECT_OCEAN, SECT_SPACE, and SECT_LAVA).
- **Why Unfinished:** 9 sectors were inserted mid-enum in mud.h without updating positional arrays in act_move.c or sector switches across S5/S6/S7/S8.
- **Fix Spec:** Expand sent_total[SECT_MAX] and room_sents[SECT_MAX][26] (act_move.c:109-209) to 23 aligned rows matching mud.h:3180-3187; add SECT_OCEAN to boat/drowning/vehicle water checks (act_move.c:806, update.c:1978, space.c:10796); add SECT_SPACE/SECT_WORLDCITY/SECT_INDUSTRIAL/SECT_OCEAN/SECT_WASTELAND/SECT_FROZEN/SECT_SWAMP/SECT_JUNGLE/SECT_LAVA cases to do_scan (skills.c:4118), do_dig (skills.c:1564), do_bury (act_obj.c:2521), and do_mine (swskills.c:693).

### STUB-116: Handle ITEM_BLOOD in do_drink and fix ITEM_DROID_CORPSE duplicate in do_fill
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S07-003` | **Prior Audit Ref:** None
- **Locations:** [src/misc.c:1474](file:///d:/SWRIPMUD/src/misc.c#L1474), [src/misc.c:1071](file:///d:/SWRIPMUD/src/misc.c#L1071)
- **Symbols:** `do_drink`, `do_fill`
- **Observed Behavior:** do_drink searches for ITEM_BLOOD when called with no argument (src/misc.c:1447) but has no case ITEM_BLOOD in its switch (src/misc.c:1474), falling through to default; do_fill (src/misc.c:1070-1071) assigns ITEM_CORPSE_NPC twice (src_item2 and src_item4) instead of ITEM_DROID_CORPSE despite handling case ITEM_DROID_CORPSE at src/misc.c:1301.
- **Why Unfinished:** Copy-paste enum omission in do_fill and missing switch arm in do_drink leave blood pools undrinkable and droid corpses unfillable into containers.
- **Fix Spec:** Add case ITEM_BLOOD: to do_drink (src/misc.c:1474) checking obj->value[1] > 0, blocking droids, decrementing value[1], and calling extract_obj(obj) + make_bloodstain(ch) when depleted; change src_item4 = ITEM_CORPSE_NPC at src/misc.c:1071 to src_item4 = ITEM_DROID_CORPSE.

### STUB-117: Wire missing outcast entry into do_empower bestowments table
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S07-006` | **Prior Audit Ref:** None
- **Locations:** [src/clans.c:3095](file:///d:/SWRIPMUD/src/clans.c#L3095)
- **Symbols:** `do_empower`, `do_outcast`
- **Observed Behavior:** do_outcast (src/clans.c:1053) checks is_name("outcast", ch->pcdata->bestowments), but empower_table[] in do_empower (src/clans.c:3095-3103) omits "outcast", making it impossible for clan leaders to bestow outcast permission.
- **Why Unfinished:** Refactor of do_empower into empower_table[] omitted the "outcast" ability checked by do_outcast.
- **Fix Spec:** Add { "outcast", "has given you permission to outcast members.", "Ok, they now have the ability to outcast members.\n" } to empower_table[] (src/clans.c:3095-3103) and document "outcast" in the usage block (src/clans.c:3124-3131).

### STUB-118: Fix do_members delete disk desync, update_member dead branch, and do_showplanet omissions
- **Class:** `PERSIST-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S07-007` | **Prior Audit Ref:** None
- **Locations:** [src/clans.c:3508](file:///d:/SWRIPMUD/src/clans.c#L3508), [src/clans.c:3730](file:///d:/SWRIPMUD/src/clans.c#L3730), [src/clans.c:1673](file:///d:/SWRIPMUD/src/clans.c#L1673)
- **Symbols:** `do_members`, `update_member`, `do_showplanet`
- **Observed Behavior:** do_members delete frees the in-memory MEMBER_LIST without removing clans/<file>.mem on disk; update_member repeats identical kills/deaths assignments in both CLAN_PLAIN and else arms; do_showplanet prints only name, filename, and starsystem while omitting governed_by, base_value, flags, pop_support, population, and areas.
- **Why Unfinished:** Roster deletion does not persist to disk, clan-type stat tracking was collapsed to identical code without cleanup, and planet inspection omits most persisted planet fields.
- **Fix Spec:** In do_members delete (src/clans.c:3508-3538), unlink CLAN_DIR + clan->filename + ".mem" when deleting a clan roster and print usage syntax on empty args; collapse the duplicate CLAN_PLAIN branch in update_member (src/clans.c:3730-3739,3759-3768); update do_showplanet (src/clans.c:1673-1701) to display governed_by, base_value, flags, pop_support, population, and linked areas.

### STUB-119: Fix do_rembounty silent no-op, remove unused first_bounty globals, and review hunter clan check
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S07-015` | **Prior Audit Ref:** None
- **Locations:** [src/bounty.c:530](file:///d:/SWRIPMUD/src/bounty.c#L530), [src/bounty.c:39](file:///d:/SWRIPMUD/src/bounty.c#L39), [src/bounty.c:244](file:///d:/SWRIPMUD/src/bounty.c#L244)
- **Symbols:** `do_rembounty`, `first_bounty`, `last_bounty`, `is_bounty_hunter`
- **Observed Behavior:** do_rembounty (src/bounty.c:530-543) prints a message when recover_bounty_transaction() fails (lines 532-536), but returns silently with zero feedback on empty args, unknown target, and successful removal; first_bounty/last_bounty (src/bounty.c:39-40, src/mud.h:5331-5332) are unused everywhere; is_bounty_hunter (src/bounty.c:244-251) hardcodes 3 clan names rather than checking clan_type == CLAN_GUILD.
- **Why Unfinished:** Unfinished admin command feedback, orphaned legacy list globals, and hardcoded clan strings.
- **Fix Spec:** Have remove_disintigration return bool and make do_rembounty (src/bounty.c:530-543) validate empty args, missing target, and save failure with clear messages; remove dead first_bounty/last_bounty from src/bounty.c:39-40 and src/mud.h:5331-5332; extend is_bounty_hunter (src/bounty.c:244-251) to match clan->clan_type == CLAN_GUILD in addition to legacy names (confirm if non-hunter guilds exist).

### STUB-120: Fix do_score/do_level FORCE_ABILITY > 1 gate, parity gaps vs do_oldscore, and duplicated language loop
- **Class:** `FEATURE-GATE` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S2-026` | **Prior Audit Ref:** None
- **Locations:** [src/player.c:160](file:///d:/SWRIPMUD/src/player.c#L160), [src/player.c:699](file:///d:/SWRIPMUD/src/player.c#L699)
- **Symbols:** `do_score`, `do_oldscore`, `do_level`
- **Observed Behavior:** (1) do_score (player.c:160) and do_level (player.c:699) check skill_level[FORCE_ABILITY] > 1, displaying Max/Next as "???" even at Force level 1; (2) do_score omits quest_curr/quest_accum (glory), PLR_AUTOGOLD (Autocred), pdeaths/mdeaths, and POS_SHOVE/POS_DRAG shown by do_oldscore (lines 534-616); (3) do_score("lang") (lines 76-104) duplicates lines 285-306 with dead IS_NPC(ch) checks after line 66.
- **Why Unfinished:** The newer do_score sheet was built separately from do_oldscore without migrating all status/glory/death/position fields or sharing the language-printing helper.
- **Fix Spec:** Extract a shared show_player_languages() helper (dropping dead IS_NPC branches after player.c:66), add glory/autocred/pdeaths/mdeaths/POS_SHOVE/POS_DRAG parity to do_score, and gate Force Max/Next display cleanly on Force sensitivity (ch->perm_frc > 0 || skill_level[FORCE_ABILITY] >= 1, pending design confirmation).

### STUB-121: do_members silently falls through with zero output on unknown subcommands
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Runtime`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `V2-001` | **Prior Audit Ref:** None
- **Locations:** [src/clans.c:3538](file:///d:/SWRIPMUD/src/clans.c#L3538)
- **Symbols:** `do_members`
- **Observed Behavior:** Running `members The Empire` at runtime returns zero domain output (`S01-002`). Direct inspection of src/clans.c:3476-3539 shows do_members handles only `show`, `create`, and `delete` and exits the function silently without printing syntax when arg1 is anything else.
- **Why Unfinished:** The subcommand dispatch chain ends after the `delete` branch with no fallback usage message.
- **Fix Spec:** Add a fallback usage message (`Syntax: members show <clan|all> | create <clan> | delete <clan>`) at src/clans.c:3538 before returning from do_members.

### STUB-122: Remove dead do_make stub in clans.c, mud.h, and tables.c
- **Class:** `EMPTY-NOOP` | **Origin:** `PARTIAL-FIX` | **Impact:** `Low` | **Verification:** `Confirmed-Scanner`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S07-005 (merged: S2-004)` | **Prior Audit Ref:** `AUD-090`
- **Locations:** [src/clans.c:917](file:///d:/SWRIPMUD/src/clans.c#L917)
- **Symbols:** `do_make`
- **Observed Behavior:** do_make consists solely of send_to_char("Huh?\n", ch); return; and is still declared in src/mud.h:5681 and mapped in src/tables.c:414,1131 while omitted from system/commands.dat and area/help.are.
- **Why Unfinished:** Legacy stub was acknowledged as harmlessly retained under AUD-090 instead of being removed.
- **Fix Spec:** Delete do_make from src/clans.c:917-921, remove DECLARE_DO_FUN(do_make) from src/mud.h:5681, and remove do_make entries from src/tables.c:414,1131.

### STUB-123: Tighten wear_obj ITEM_LIGHT wear_flags check and ITEM_HOLD consumable skip list
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S07-011` | **Prior Audit Ref:** None
- **Locations:** [src/act_obj.c:1670](file:///d:/SWRIPMUD/src/act_obj.c#L1670), [src/act_obj.c:2278](file:///d:/SWRIPMUD/src/act_obj.c#L2278)
- **Symbols:** `wear_obj`
- **Observed Behavior:** wear_obj equips ITEM_LIGHT before checking bit == -1 or ITEM_TAKE (src/act_obj.c:1670-1692), and case ITEM_HOLD (src/act_obj.c:2278-2288) skips oprog_use_trigger on consumables but omits ITEM_WAND, ITEM_STAFF, ITEM_SCROLL, ITEM_AMMO, ITEM_BATTERY, and ITEM_BOLT.
- **Why Unfinished:** Legacy wear_obj ordering bypasses wearability validation on lights and triggers use_progs prematurely on held wands/staves/scrolls/ammo.
- **Fix Spec:** Validate bit != -1 (or CAN_WEAR(obj, ITEM_TAKE) when wear_bit is -1 or ITEM_HOLD) before equipping ITEM_LIGHT at src/act_obj.c:1670; add ITEM_WAND, ITEM_STAFF, ITEM_SCROLL, ITEM_AMMO, ITEM_BATTERY, and ITEM_BOLT to the case ITEM_HOLD skip-trigger list at src/act_obj.c:2278-2288.

### STUB-124: Remove dead brief variable and stale exit-trap comment in move_char
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S07-012` | **Prior Audit Ref:** None
- **Locations:** [src/act_move.c:999](file:///d:/SWRIPMUD/src/act_move.c#L999), [src/act_move.c:1188](file:///d:/SWRIPMUD/src/act_move.c#L1188)
- **Symbols:** `move_char`
- **Observed Behavior:** move_char contains an unimplemented "/* check for traps on exit - later */" comment (src/act_move.c:999) and declares bool brief = FALSE (src/act_move.c:617) that is never set true, leaving "if ( brief ) BV_SET_BIT( ch->act, PLR_BRIEF );" (src/act_move.c:1188-1189) unreachable.
- **Why Unfinished:** Leftover SMAUG placeholder comment and dead brief restoration guard.
- **Fix Spec:** Proposed default: remove the dead brief variable and branch (src/act_move.c:617,1188-1189) and remove the stale comment at src/act_move.c:999 (or wire check_room_for_traps(ch, trap_door[door]) before moving if directional movement traps are desired).

### STUB-125: Persist vendor Description in fwrite_vendor and display repair fields in do_shops
- **Class:** `PERSIST-GAP` | **Origin:** `PARTIAL-FIX` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S07-013` | **Prior Audit Ref:** `AUD-221,AUD-032`
- **Locations:** [src/shops.c:1711](file:///d:/SWRIPMUD/src/shops.c#L1711), [src/shops.c:1835](file:///d:/SWRIPMUD/src/shops.c#L1835), [src/shops.c:1421](file:///d:/SWRIPMUD/src/shops.c#L1421)
- **Symbols:** `fwrite_vendor`, `fread_vendor`, `do_shops`
- **Observed Behavior:** fread_vendor parses "Description" (src/shops.c:1782) and has empty case 'L'/'N' branches (src/shops.c:1835-1838), while fwrite_vendor never writes Description; do_shops (src/shops.c:1421-1439) omits repair_type, repair_open_hour, and repair_close_hour when separate_repair is true.
- **Why Unfinished:** Save/load asymmetry on player vendors and incomplete unified-shop migration in do_shops.
- **Fix Spec:** Write Description in fwrite_vendor (src/shops.c:1723) when mob->description differs from prototype; remove empty case 'L'/'N' arms in fread_vendor (src/shops.c:1835-1838); print repair_open_hour/repair_close_hour/repair_type in do_shops (src/shops.c:1433-1437) when shop->separate_repair is true.

### STUB-126: Fix do_accept stale challenge return, show_jack_pot zero-padding, and dead if(1==1)
- **Class:** `EMPTY-NOOP` | **Origin:** `PARTIAL-FIX` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S07-014` | **Prior Audit Ref:** `AUD-012,AUD-247`
- **Locations:** [src/krearena.c:955](file:///d:/SWRIPMUD/src/krearena.c#L955), [src/krearena.c:540](file:///d:/SWRIPMUD/src/krearena.c#L540)
- **Symbols:** `do_accept`, `show_jack_pot`, `start_game`
- **Observed Behavior:** do_accept (src/krearena.c:955-956) returns silently without clearing ch->challenged when the challenger died or lacks a room/name; show_jack_pot (src/krearena.c:540-542) formats pots with %.60d (60 zero-padded digits); start_game (src/krearena.c:415) has a dead if (1==1) block.
- **Why Unfinished:** Safety guard added to do_accept returned silently without invalidating ch->challenged, and legacy formatting/dead branch remain.
- **Fix Spec:** In do_accept (src/krearena.c:955-956), set ch->challenged = NULL and notify ch ("Your challenger is no longer available.\n") before returning; fix %.40s/%.60d/%.120s in show_jack_pot (src/krearena.c:540-542) to %s/%d; unwrap if (1==1) in start_game (src/krearena.c:415).

### STUB-127: Display PLR_NICE in do_config and clean up do_channels retired/all/newbieasst handling
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `PARTIAL-FIX` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S07-016` | **Prior Audit Ref:** `AUD-318`
- **Locations:** [src/act_info.c:3970](file:///d:/SWRIPMUD/src/act_info.c#L3970), [src/act_info.c:3814](file:///d:/SWRIPMUD/src/act_info.c#L3814)
- **Symbols:** `do_config`, `do_channels`
- **Observed Behavior:** do_config toggles PLR_NICE (src/act_info.c:4140) but omits it from config status output (src/act_info.c:3970-4106); do_channels still parses retired "guild" and "order" toggles (src/act_info.c:3858,3873,3903), gates CHANNEL_NEWBIEASST display behind log_level (src/act_info.c:3814) while +all enables it for everyone (3896), and -all omits 8 channels (3912-3931).
- **Why Unfinished:** Partial channel retirement under AUD-318 and inconsistent toggle/display sets in do_config and do_channels.
- **Fix Spec:** Add [+NICE ] / [-nice ] status output to do_config (src/act_info.c:4068); remove "guild" and "order" toggles from do_channels (src/act_info.c:3858,3873,3903); move CHANNEL_NEWBIEASST display outside the log_level check (src/act_info.c:3814); make channels +all and -all toggle the same player-visible channel bitset.

### STUB-128: Remove leftover do_score("test") debug branch and TODO preset-prompt comment in player.c
- **Class:** `EXPLICIT-STUB` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S2-025` | **Prior Audit Ref:** None
- **Locations:** [src/player.c:105](file:///d:/SWRIPMUD/src/player.c#L105), [src/player.c:1118](file:///d:/SWRIPMUD/src/player.c#L1118)
- **Symbols:** `do_score`, `do_prompt`
- **Observed Behavior:** do_score() (player.c:105-124) intercepts "score test" to print an aborted 5-line prototype header and return early; do_prompt() (player.c:1118-1119) contains an unimplemented TODO comment for preset prompts ('prompt 1').
- **Why Unfinished:** Developer score layout testing code and an unimplemented prompt-preset stub note remained in player.c.
- **Fix Spec:** Remove the if (!str_cmp(argument, "test")) block at player.c:105-124 and delete the unimplemented TODO comment at player.c:1118-1119 (or implement preset prompts 1..3 cleanly).

### STUB-129: Re-enable and complete do_aquest request and generate_quest loop
- **Class:** `FEATURE-GATE` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S07-001` | **Prior Audit Ref:** `AUD-220`
- **Locations:** [src/misc.c:4188](file:///d:/SWRIPMUD/src/misc.c#L4188)
- **Symbols:** `do_aquest`, `generate_quest`
- **Observed Behavior:** do_aquest("request") replies "Quest requests are currently disabled." and returns; generate_quest() exists below but never sets PLR_QUESTOR, questgiver, or countdown, comments out AFLAG_NOQUEST, filters solely on IS_EVIL across 99,999 random VNUM rolls, lacks a NULL check on get_obj_index(objvnum), and zero active area mobs have spec_questmaster.
- **Why Unfinished:** Quest issuance was gated off under Wave 4 (AUD-220), leaving do_aquest info/points/time/list/buy/complete, quest_update(), and fight.c:2300 kill hooks half-wired and unusable.
- **Fix Spec:** 1) In do_aquest request (src/misc.c:4188-4193), verify !BV_IS_SET(ch->act, PLR_QUESTOR) and ch->nextquest <= 0 (reporting remaining cooldown if > 0) and invoke generate_quest(ch, questman). 2) In generate_quest (src/misc.c:4287-4445), iterate live loaded NPCs in first_char excluding ACT_TRAIN, ACT_PRACTICE, ACT_IMMORTAL, pShop != NULL, ROOM_SAFE, and AFLAG_NOQUEST (uncommenting src/misc.c:4318-4322); replace IS_EVIL-only gate with level-appropriate hostiles; NULL-check get_obj_index(objvnum) before create_object; set BV_SET_BIT(ch->act, PLR_QUESTOR), ch->questgiver = questman, and ch->countdown = number_range(15, 30); update Moongate fantasy/gold text (src/misc.c:4052,4395-4404) to Star Wars credits/lore. 3) Assign spec_questmaster to mission-broker NPCs and replace placeholder #72/#74 items in area/limbo.are (Wave S3).

### STUB-130: Expand do_auction item_type allowlist and type-specific item inspection
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S07-010` | **Prior Audit Ref:** None
- **Locations:** [src/act_obj.c:3248](file:///d:/SWRIPMUD/src/act_obj.c#L3248), [src/act_obj.c:3016](file:///d:/SWRIPMUD/src/act_obj.c#L3016)
- **Symbols:** `do_auction`
- **Observed Behavior:** do_auction (src/act_obj.c:3248-3286) permits only 8 item types (excluding ITEM_WEAPON, ITEM_DEVICE, ITEM_TOOLKIT, ITEM_MEDPAC, ITEM_COMLINK, ITEM_AMMO, ITEM_BATTERY, ITEM_DISGUISE, ship components, etc.) with a "/* insert any more item types here... */" comment, and auction inspection (src/act_obj.c:3016-3023) only prints stats for ITEM_ARMOR.
- **Why Unfinished:** Inherited SMAUG item-type switch was never updated for Star Wars gear or weapon stats.
- **Fix Spec:** Proposed default: add ITEM_WEAPON, ITEM_DEVICE, ITEM_TOOLKIT, ITEM_MEDPAC, ITEM_COMLINK, ITEM_AMMO, ITEM_BATTERY, ITEM_SCOPE, ITEM_DISGUISE, ITEM_FIGHTERCOMP, ITEM_MIDCOMP, ITEM_CAPITALCOMP, ITEM_FURNITURE, ITEM_SPICE, ITEM_SALVE, ITEM_DRINK_CON, and ITEM_FOOD to do_auction's switch (src/act_obj.c:3258); add ITEM_WEAPON (damage dice/weapon type), ITEM_DEVICE (charges/spell), ITEM_CONTAINER (capacity), and ship-component inspection cases at src/act_obj.c:3016.

### STUB-131: Reconcile commented-out COND_FULL/COND_THIRST gates in do_eat and do_drink
- **Class:** `FEATURE-GATE` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S07-002` | **Prior Audit Ref:** None
- **Locations:** [src/misc.c:1542](file:///d:/SWRIPMUD/src/misc.c#L1542), [src/misc.c:1672](file:///d:/SWRIPMUD/src/misc.c#L1672)
- **Symbols:** `do_drink`, `do_eat`
- **Observed Behavior:** do_drink (ITEM_DRINK_CON) comments out gain_condition for COND_FULL/COND_THIRST and thirst feedback, and do_eat (ITEM_FOOD) comments out fullness limit checks and gain_condition(ch, COND_FULL, ...), while ITEM_FOUNTAIN, ITEM_PILL, do_quaff, and do_takedrug still read/mutate COND_FULL and COND_THIRST.
- **Why Unfinished:** Hunger and thirst updates were partially commented out in eat/drink without removing or unifying condition checks across consumables.
- **Fix Spec:** Aligned COND_FULL/COND_THIRST decision (with STUB-S05-009): Proposed default — Remove remaining COND_FULL/COND_THIRST mutations and commented-out survival gates across do_drink, do_eat, fountains, pills, and salves in src/misc.c (1542-1575, 1631-1680, 737, 1718, 1808) so all consumables match update.c; alternative — restore fullness/thirst gain_condition and decay across both misc.c and update.c.

### STUB-132: Replace do_fill ITEM_MONEY stub and fix silent ITEM_PIPE drop in actiondesc
- **Class:** `EXPLICIT-STUB` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S07-004` | **Prior Audit Ref:** None
- **Locations:** [src/misc.c:1255](file:///d:/SWRIPMUD/src/misc.c#L1255), [src/misc.c:2875](file:///d:/SWRIPMUD/src/misc.c#L2875)
- **Symbols:** `do_fill`, `actiondesc`
- **Observed Behavior:** do_fill handles case ITEM_MONEY with "You can't do that... yet.\n"; actiondesc formats charbuf/roombuf for obj->action_desc and then returns silently on case ITEM_PIPE without calling act().
- **Why Unfinished:** Placeholder message left in do_fill and incomplete switch arm in actiondesc silently suppress custom pipe action descriptions.
- **Fix Spec:** In do_fill (src/misc.c:1255-1257), replace the stub with "You cannot fill a container with loose credits.\n"; in actiondesc (src/misc.c:2875-2876), emit act(AT_ACTION, charbuf.c_str(), ch, obj, ch, TO_CHAR) and TO_ROOM matching ITEM_LIGHT/ITEM_FOOD.

### STUB-133: Fix do_who empty name fallback and remove dead RIS block in do_showstatistic_web
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S07-017` | **Prior Audit Ref:** None
- **Locations:** [src/act_info.c:2744](file:///d:/SWRIPMUD/src/act_info.c#L2744), [src/act_info.c:4585](file:///d:/SWRIPMUD/src/act_info.c#L4585)
- **Symbols:** `do_who`, `do_showstatistic_web`
- **Observed Behavior:** do_who sets char_name="" when !fShowHomepage (src/act_info.c:2749-2750) and only adds extra_title=[name] if ch->top_level > wch->top_level (2783) — an intentional concealment guard for disguised players (do_disguise, S06-017) that also hides plain custom titles when a player omits their name; do_showstatistic_web retains commented-out flag_string(..., ris_flags) code (src/act_info.c:4585-4590).
- **Why Unfinished:** Incomplete name fallback in do_who and leftover commented SMAUG flag_string call.
- **Fix Spec:** Confirm design rule so disguised players (S06-017) keep real name hidden from peers/lower-level characters while non-disguised players who omit their name from pcdata->title still show wch->name in do_who (src/act_info.c:2749-2750,2783); remove the dead commented flag_string block at src/act_info.c:4585-4590.

### STUB-134: Configure clan enlist rooms and reconcile Rebel Alliance / Imperial recruitment
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S07-009` | **Prior Audit Ref:** None
- **Locations:** [clans/clan.lst:1](file:///d:/SWRIPMUD/clans/clan.lst#L1), [clans/empire.clan:1](file:///d:/SWRIPMUD/clans/empire.clan#L1), [clans/hunters-guild.clan:1](file:///d:/SWRIPMUD/clans/hunters-guild.clan#L1)
- **Symbols:** `do_enlist`, `load_clans`
- **Observed Behavior:** clans/empire.clan and clans/hunters-guild.clan omit Enlist1/Enlist2, Leader, Storeroom, Board, Funds, and guard fields, and both .mem files are empty; meanwhile area/space.are:3944-3968 (#32044) has ROOM_RECRUIT prompting "To join the Rebel Alliance type ENLIST" with no Rebel Alliance clan in clans/clan.lst, and #32096 (area/space.are:5104-5135) says "To join the empire type ENLIST." without ROOM_RECRUIT or Enlist1 configured.
- **Why Unfinished:** Clan data files and area recruiting rooms are out of sync, causing do_enlist to fail in every recruiting room.
- **Fix Spec:** Proposed default: add Enlist1 32096 to clans/empire.clan and ROOM_RECRUIT (BV27) to room #32096 in area/space.are; either add rebel-alliance.clan (Type 0, Enlist1 32044) to clans/clan.lst or update #32044's recruiting desk and ROOM_RECRUIT flag if Rebel Alliance is not an active faction; configure Enlist1/Board/Storeroom for hunters-guild.clan.

### STUB-135: 23+ declared ITEM_* types (stungrenade, trackingdevice, lockpick, fantasy bows/runes) have zero gameplay handlers
- **Class:** `ENUM-SWITCH-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S3` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `V1-004` | **Prior Audit Ref:** None
- **Locations:** [src/mud.h:2678](file:///d:/SWRIPMUD/src/mud.h#L2678), [src/build.c:236](file:///d:/SWRIPMUD/src/build.c#L236), [src/olc2.c:742](file:///d:/SWRIPMUD/src/olc2.c#L742)
- **Symbols:** `item_types`, `o_types`, `g_olc_item_value_info`, `ITEM_STUNGRENADE`, `ITEM_TRACKINGDEVICE`
- **Observed Behavior:** Cross-checking mud.h:2678-2698 against all gameplay .c files (act_obj, misc, skills, swskills, fight, magic, shops, update, act_move, space, space2, special, craft, handler, act_info, act_comm) and system/craft_recipes.dat shows 23 ITEM_* types have zero gameplay consumers and zero recipe references: ITEM_FIREWEAPON, ITEM_MISSILE, ITEM_OLDTRAP, ITEM_NOTE, ITEM_PEN, ITEM_INCENSE, ITEM_DIAL, ITEM_RUNE, ITEM_RUNEPOUCH, ITEM_MATCH, ITEM_MAP, ITEM_PAPER, ITEM_LOCKPICK, ITEM_SPIKE, ITEM_DISEASE, ITEM_FUEL, ITEM_SHORT_BOW, ITEM_LONG_BOW, ITEM_QUIVER, ITEM_MAGNET, ITEM_GOVERNMENT, ITEM_STUNGRENADE, ITEM_TRACKINGDEVICE (plus ITEM_SCOPE used only as a recipe slot type with zero runtime combat effect).
- **Why Unfinished:** Inherited SMAUG fantasy types (_fireweapon/_shortbow/_longbow/_quiver/_rune/_runepouch/_incense/_disease) and unimplemented Star Wars stubs (ITEM_STUNGRENADE, ITEM_TRACKINGDEVICE, ITEM_SCOPE) remain in item_types, o_types, and g_olc_item_value_info without runtime behavior.
- **Fix Spec:** Proposed default: verify area/*.are numeric item_type occurrences first; implement ITEM_STUNGRENADE stun-grenade detonation in update.c/act_obj.c/swskills.c if desired, and retire unused fantasy/stub ITEM_* constants from mud.h, db.c, build.c, olc2.c, and grub.c (retaining _reserved_ indices where area files still store numeric IDs).

### STUB-136: Remove orphaned first_senator/last_senator and first_guard/last_guard globals
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `PARTIAL-FIX` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S07-008` | **Prior Audit Ref:** `AUD-323`
- **Locations:** [src/clans.c:41](file:///d:/SWRIPMUD/src/clans.c#L41), [src/clans.c:47](file:///d:/SWRIPMUD/src/clans.c#L47)
- **Symbols:** `first_senator`, `last_senator`, `first_guard`, `last_guard`
- **Observed Behavior:** SENATE_DATA *first_senator/*last_senator and GUARD_DATA *first_guard/*last_guard are defined in src/clans.c:41-48 and never populated, loaded, or saved anywhere in the codebase.
- **Why Unfinished:** Senate commands were retired under AUD-323 and planetary guard spawning was never wired, leaving dead global list heads.
- **Fix Spec:** Remove first_senator/last_senator and SENATE_DATA (plus dead issenator mprog check in src/mud_prog.c:946-955) and remove first_guard/last_guard and GUARD_DATA (plus dead list loops in src/act_wiz.c:5695, src/db.c:6398, src/mud.h) unless planetary guard spawning is approved for implementation.

---

## 8. Space Systems, Transit & Planets (20 Findings)

### STUB-137: Rebel shipyard #1900 and three non-core shipyards fail ordering due to missing space/*.space dock records
- **Class:** `FEATURE-GATE` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S08-001` | **Prior Audit Ref:** `AUD-217`
- **Locations:** [src/space2.c:3064](file:///d:/SWRIPMUD/src/space2.c#L3064), [area/xfscolony.are:1387](file:///d:/SWRIPMUD/area/xfscolony.are#L1387), [space/space.lst:1](file:///d:/SWRIPMUD/space/space.lst#L1)
- **Symbols:** `do_ordership`, `spaceobject_from_vnum`
- **Observed Behavior:** do_ordership (src/space2.c:3064) gates custom ship orders to six shipyard VNUMs: 32000, 32050, 1900, 1102, 100, and 5993. Only 32000 (space/coruscant-shipyard.space) and 32050 (space/kuat.space) have matching space/*.space docking records. Room #1900 (Rebel Alliance Shipyard in area/xfscolony.are:1387) has ROOM_SPACECRAFT|ROOM_CAN_LAND (536870928) and bidirectional exit to #1800, yet lacks a space/*.space dock entry, causing spaceobject_from_vnum (src/space2.c:3089-3092) to return NULL and fail launch/docking. Rooms #1102 and #5993 do not exist in active area/area.lst rooms, and #100 (omni_complex) has flags 0x820008 without ROOM_CAN_LAND or a spaceobject dock.
- **Why Unfinished:** AUD-217 was marked Deferred by decision after restoring Rebel shipyard room #1900; the corresponding orbital space/*.space dock definition and cleanup/restoration of #1102, #5993, and #100 were never completed.
- **Fix Spec:** Add a space/*.space orbital dock record (e.g., space/rebel-shipyard.space registered in space/space.lst) with Doca 1900 so Rebel Alliance Shipyard #1900 resolves via spaceobject_from_vnum; confirm with design whether legacy yards #1102, #5993, and #100 should be removed from do_ordership at src/space2.c:3064 or given active rooms with ROOM_CAN_LAND and .space docks.

### STUB-138: Coruscant turbocar #226 and 5 Serin public shuttle routes are inactive or missing world rooms
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S08-002` | **Prior Audit Ref:** `AUD-178`
- **Locations:** [src/space.c:138](file:///d:/SWRIPMUD/src/space.c#L138), [space/ship.lst:1](file:///d:/SWRIPMUD/space/ship.lst#L1), [space/turbocar.menar1.coruscant:1](file:///d:/SWRIPMUD/space/turbocar.menar1.coruscant#L1), [space/serin6.ship:1](file:///d:/SWRIPMUD/space/serin6.ship#L1)
- **Symbols:** `station_vnum`, `update_traffic`, `serin`, `active_serin_ship`, `do_pluogus`
- **Observed Behavior:** update_traffic (src/space.c:410-434) aborts Coruscant turbocar movement unless turbocar ship #226 (ROOM_CORUSCANT_TURBOCAR) is loaded and all ten station_vnum[10] rooms (215..224, src/space.c:138-149) exist. space/turbocar.menar1.coruscant (Cockpit 226, Entrance 225, Firstroom 225, Lastroom 226, Lastdoc 222) exists on disk but is omitted from space/ship.lst, and area/coruscant_streets contains only rooms 199..200 in the 190..240 range (215..226 missing). Similarly, src/space.c:91-135 defines 7 Serin routes, but space/ship.lst loads only serin.pluogus and serin.tocca; five route ships exist on disk with valid interior rooms 32425..32455 in area/space.are (serin3.ship 3/7 stops loaded, serin4.ship 3/7 stops loaded, serin6.ship only 1/8 stop loaded failing active_serin_ship's loaded_stops < 2 guard at src/space.c:346 and Owner ~, filename.ship 4/7 stops loaded and Owner ~, serin.odani 3/7 stops loaded). Meanwhile do_pluogus (src/space.c:10500) still hardcodes "pluogus" dispatch.
- **Why Unfinished:** AUD-178 deferred restoring inactive ship/route world data after Wave 4 stabilized active routes (Pluogus and Tocca) with null-safe stop guards.
- **Fix Spec:** With design confirmation on which transit lines should be active: (1) restore rooms 215..226 in Coruscant streets and register space/turbocar.menar1.coruscant in space/ship.lst (or remove update_traffic/turbocar if retired); (2) normalize Owner fields on serin6.ship/filename.ship, prune or restore missing destination dock VNUMs across serin3.ship, serin4.ship, serin6.ship, filename.ship, and serin.odani so each has >=2 valid stops, and add desired routes to space/ship.lst.

### STUB-139: Cargo search is mortal-blocked, spaceobjects have zero Cargo data, and ship->maxcargo is ignored
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S08-004` | **Prior Audit Ref:** `AUD-306`
- **Locations:** [src/space2.c:3936](file:///d:/SWRIPMUD/src/space2.c#L3936), [system/commands.dat:957](file:///d:/SWRIPMUD/system/commands.dat#L957), [src/space.c:5909](file:///d:/SWRIPMUD/src/space.c#L5909), [area/help.are:942](file:///d:/SWRIPMUD/area/help.are#L942)
- **Symbols:** `do_cargo`, `randomize_spaceobject_cargo`, `do_loadcargo`, `do_transfercargo`, `do_showship`
- **Observed Behavior:** Multiple overlapping seams break the cargo system: (1) system/commands.dat:957 gates cargo at Level 110 (immortal-only); (2) do_cargo (src/space2.c:3936-4177) has an unreachable syntax guard at 4166 on bare `cargo search` because arg2.empty() already returned at 3967 (4166 is reachable only on `cargo search <invalid>`); (3) zero of the 11 active space/*.space files contain Cargo entries and randomize_spaceobject_cargo (src/space2.c:3914) is never called on boot or tick; (4) ship->maxcargo (src/space.c:3818, 4138, 5596, 5909; src/space2.h:889) is ignored by module_type_install2, do_loadcargo, and do_transfercargo (src/space2.c:2448, 3406, 3600) which hardcode a fixed 2000 limit or ignore capacity, while do_showship (src/space.c:5909) prints ship->maxcargo but hardcodes 0 for Current Cargo; (5) area/help.are:942 states 'A new cargo system is being worked on at this very moment.'
- **Why Unfinished:** AUD-306 and AUD-307 deferred cargo market seeding and unfinished do_cargo/maxcargo migration after the partial newspace rewrite.
- **Fix Spec:** Unify cargo capacity on ship->maxcargo (populated by cargo bay modules/templates and enforced in do_loadcargo/do_transfercargo, displayed in do_showship), seed Cargo definitions or boot/periodic randomize_spaceobject_cargo calls across active space/*.space markets, fix do_cargo unreachable search syntax at src/space2.c:3967/4166, lower commands.dat:957 level to mortal gameplay level if cargo trading is enabled, and update area/help.are:942.

### STUB-140: launchship lacks planetary system fallback on null fromLocation and do_land/landship ignore docking security flags
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `PARTIAL-FIX` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S08-007` | **Prior Audit Ref:** `AUD-306`
- **Locations:** [src/space.c:7541](file:///d:/SWRIPMUD/src/space.c#L7541), [src/space.c:7595](file:///d:/SWRIPMUD/src/space.c#L7595), [src/space.c:7742](file:///d:/SWRIPMUD/src/space.c#L7742), [src/space2.h:784](file:///d:/SWRIPMUD/src/space2.h#L784)
- **Symbols:** `launchship`, `do_land`, `landship`, `space_show_landing_choices`
- **Observed Behavior:** Wave 4 partially resolved launchship's TODO by using ship_from_hanger (src/space.c:7541-7551), but if fromLocation is NULL outside a hanger no planetary pad/system name fallback is populated and the launch message/spaceobject lookup degrades. Separately, do_land (src/space.c:7595) outputs malformed prompt 'Land where?\n\n)' and retains dead commented code (7658-7662), and both do_land (7604-7606) and landship (7742-7748) omit seca/secb/secc security flag checks that space_show_landing_choices (src/space2.h:784-798) checks when listing pads.
- **Why Unfinished:** Only the hanger-room check in launchship was patched for AUD-306; landing security parity and pad/prompt cleanup were missed.
- **Fix Spec:** In launchship (src/space.c:7541-7551), fall back to starsystem_from_vnum / spaceobject_from_vnum on ship->location when fromLocation is NULL so system/pad naming remains valid; enforce seca/secb/secc landing restrictions consistently in do_land (7604-7606) and landship (7742-7748) matching space_show_landing_choices (src/space2.h:784-798); fix 'Land where?\n\n)' at src/space.c:7595 and delete dead comments at 7658-7662.

### STUB-141: do_sabotage and do_repair_module are missing from commands.dat, immortal-gated in skills.dat, and have bug()/penalties
- **Class:** `FEATURE-GATE` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S08-008` | **Prior Audit Ref:** None
- **Locations:** [src/space2.c:1413](file:///d:/SWRIPMUD/src/space2.c#L1413), [src/space2.c:4179](file:///d:/SWRIPMUD/src/space2.c#L4179), [system/skills.dat:2408](file:///d:/SWRIPMUD/system/skills.dat#L2408), [system/skills.dat:2433](file:///d:/SWRIPMUD/system/skills.dat#L2433)
- **Symbols:** `do_sabotage`, `do_repair_module`
- **Observed Behavior:** Both do_sabotage (src/space2.c:1413-1543, mud.h:5428) and do_repair_module (src/space2.c:4179-4312, mud.h:5374) exist in tables.c and system/skills.dat (dispatched via interp.c:475 check_skill), not system/commands.dat. However, system/skills.dat:2408-2417 gates repair_module at Minlevel 110 (immortal-only, with missing teacher vnum 206) and system/skills.dat:2433-2442 gates sabotage at Minlevel 120 (above MAX_LEVEL 110), making both unreachable to players. Additionally, do_sabotage calls bug() on normal execution (src/space2.c:1539), and do_repair_module reduces obj->value[0] on a >=100 failure roll (src/space2.c:4243) without clarifying repair bounds.
- **Why Unfinished:** Skill table definitions were left at unreachable test/immortal minlevels and missing command/teacher wiring when space2.c was ported.
- **Fix Spec:** Confirm intended skill levels/classes with design, lower repair_module (skills.dat:2408) and sabotage (skills.dat:2433) from 110/120 to reachable mortal levels (and assign an active teacher mob for 206 or wire via commands.dat), remove normal-path bug() logging at src/space2.c:1539, and guard obj->value[0] modification at src/space2.c:4243.

### STUB-142: MOD_HULL bypasses module slot limits and MOD_FLAG mutates room VNUMs without verifying ship ownership
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S08-010` | **Prior Audit Ref:** None
- **Locations:** [src/space2.c:2435](file:///d:/SWRIPMUD/src/space2.c#L2435), [src/space2.c:2076](file:///d:/SWRIPMUD/src/space2.c#L2076), [src/space2.c:2660](file:///d:/SWRIPMUD/src/space2.c#L2660)
- **Symbols:** `module_type_install2`, `update_ship_modules`, `do_remove_module`, `is_external_mod`
- **Observed Behavior:** In src/space2.c, MOD_HULL is omitted from is_external_mod and skipped by slot-limit checks in module_type_install2 (2435-2436, 2475-2476), allowing unbounded hull module stacking. Meanwhile MOD_FLAG (2076-2082, 2263-2264, 2660-2666) stores a target room VNUM inside obj->value[0] / module->condition and toggles room flags directly in update_ship_modules and do_remove_module without verifying froom->ship == ship, allowing corrupted or crafted modules to alter arbitrary world rooms.
- **Why Unfinished:** Module slot classification and room-flag bounds validation were missed when newspace modules were added.
- **Fix Spec:** Include MOD_HULL in internal/external slot limit checks (or enforce a dedicated hull cap), and verify froom != NULL && froom->ship == ship before mutating room flags in MOD_FLAG install (src/space2.c:2263), boot update_ship_modules (2076), and do_remove_module (2660).

### STUB-143: build_template_ship initializes zero hull/energy/speed/cargo and do_transship mis-checks CAPITAL_SHIP
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S08-011` | **Prior Audit Ref:** None
- **Locations:** [src/space2.c:2984](file:///d:/SWRIPMUD/src/space2.c#L2984), [src/space.c:7413](file:///d:/SWRIPMUD/src/space.c#L7413), [src/space2.c:1202](file:///d:/SWRIPMUD/src/space2.c#L1202)
- **Symbols:** `build_template_ship`, `do_launch`, `do_transship`
- **Observed Behavior:** build_template_ship (src/space2.c:2984-3019) constructs a ship with hull = 1, maxhull = 0, maxenergy = 0, realspeed = 0, maxcargo = 0, and 0 turrets. If launched before installing modules, do_launch (src/space.c:7413) clamps hull = UMIN(hull, maxhull) -> 0, creating a zero-HP ship. In addition, do_transship (src/space2.c:1202-1206) warns 'Only nonmob midship/starfighters' without actually checking ship->shipclass != CAPITAL_SHIP (or rejecting mob ships cleanly).
- **Why Unfinished:** Template-built ships rely entirely on post-build module installation without safe baseline hull/energy defaults, and do_transship's class guard was only half-written.
- **Fix Spec:** Set safe baseline maxhull/hull/maxenergy/realspeed (or enforce pre-launch module readiness check and template base stats) in build_template_ship (src/space2.c:2984-3019), and enforce the exact class/mob predicate matching the error message in do_transship (src/space2.c:1202-1206).

### STUB-144: 10 of 11 active space/*.space files omit Gravity and none define SPACE_SUN, leaving interdiction/sun evasion dormant
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S08-014` | **Prior Audit Ref:** `AUD-307`
- **Locations:** [space/space.lst:1](file:///d:/SWRIPMUD/space/space.lst#L1), [src/space.c:3108](file:///d:/SWRIPMUD/src/space.c#L3108), [src/space.c:954](file:///d:/SWRIPMUD/src/space.c#L954)
- **Symbols:** `load_space`, `space_in_range_h`, `update_ships_realspace`
- **Observed Behavior:** 10 of the 11 active space/*.space files in space/space.lst omit the Gravity field (leaving gravity == 0); only honoghr.filename specifies Gravity 50 (with Trainer 1, Doca 1000). Because gravity is 0 everywhere else, natural planet gravity-well interdiction in space_in_range_h (src/space.c:3108-3116) never triggers and launch clearance in src/space.c:9819-9820 evaluates to 0.0. Furthermore, zero SPACE_SUN (type 0) spaceobjects exist in space/*.space, leaving stellar evasion/damage logic at src/space.c:954-975 dormant.
- **Why Unfinished:** AUD-307 flagged missing planetary gravity wells and stellar objects as deferred world-data work.
- **Fix Spec:** Define canonical Gravity values (and optionally SPACE_SUN entries per starsystem) across active space/*.space files after design balance confirmation, ensuring space_in_range_h interdiction and launch clearance behave consistently.

### STUB-145: All 8 planets/*.planet files omit BaseValue, Flags, and PopSupport, zeroing planetary taxes and NOCAPTURE
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S08-015` | **Prior Audit Ref:** `AUD-307`
- **Locations:** [planets/planet.lst:1](file:///d:/SWRIPMUD/planets/planet.lst#L1), [planets/coruscant.planet:1](file:///d:/SWRIPMUD/planets/coruscant.planet#L1)
- **Symbols:** `fread_planet`, `load_planets`
- **Observed Behavior:** All 8 active files listed in planets/planet.lst (coruscant, corellia, corulag, kuat, kashyyyk, ryloth, tatooine, honoghr) omit BaseValue, Flags, and PopSupport. Under src/clans.c:312-314 and 1897-1900, every planet loads with base_value = 0, pop_support = 0.0, and flags = 0 (leaving even Coruscant without PLANET_NOCAPTURE).
- **Why Unfinished:** AUD-307 noted missing planet economy/capture metadata as deferred world restoration.
- **Fix Spec:** With design sign-off on planet values and capture rules, populate BaseValue, PopSupport, and Flags (including PLANET_NOCAPTURE on core worlds such as coruscant.planet) across all 8 planets/*.planet files.

### STUB-146: 350 inactive ship files with broken VNUMs, 0-byte tz32462.ship, and malformed space/Wroona remain on disk
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S08-003` | **Prior Audit Ref:** `AUD-178`
- **Locations:** [space/ship.lst:1](file:///d:/SWRIPMUD/space/ship.lst#L1), [space/Wroona:1](file:///d:/SWRIPMUD/space/Wroona#L1)
- **Symbols:** `load_ships`, `load_space`
- **Observed Behavior:** Of 619 files in space/, only 11 .space files and 7 ships in space/ship.lst are loaded. Among the unreferenced files: space/tz32462.ship is 0 bytes; space/Wroona is an unreferenced #SPACE file with Doca 4300 (not in active areas) and malformed Type 1~ (trailing tilde); 350 unreferenced #SHIP files have missing/unloaded active-area VNUMs (Cockpit: 174, Entrance: 174, Firstroom: 173, Lastroom: 176, Shipyard: 121, Lastdoc: 248, Pilot/Co/Gun/Nav seats: 172, Engineroom: 51, Hanger: 44); and 247 unreferenced #SHIP files have valid active-area VNUMs (140 empty owner, 82 named/clan, 22 public, 2 Public, 1 PUblic, 7 Trainer) sitting outside space/ship.lst.
- **Why Unfinished:** AUD-178 cataloged legacy/inactive space/* files as deferred cleanup rather than triaging restore vs archive/removal.
- **Fix Spec:** Delete 0-byte space/tz32462.ship and prune or relocate the 350 broken-VNUM #SHIP files and broken space/Wroona out of space/ after design sign-off on archival policy; explicitly audit the 247 valid-VNUM inactive ships (especially Trainer/public/clan vessels) and either register approved vessels in space/ship.lst or remove them.

### STUB-147: do_fuel has its named-ship lookup commented out and can only refuel a single docked vessel
- **Class:** `EXPLICIT-STUB` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S08-009` | **Prior Audit Ref:** None
- **Locations:** [src/space2.c:1568](file:///d:/SWRIPMUD/src/space2.c#L1568), [src/space2.c:1584](file:///d:/SWRIPMUD/src/space2.c#L1584)
- **Symbols:** `do_fuel`
- **Observed Behavior:** do_fuel usage at src/space2.c:1568 advertises 'Fuel <amount> <ship>', but the ship-lookup logic for argument 2 at src/space2.c:1584-1595 is explicitly commented out. As a result, do_fuel ignores <ship> and unconditionally targets ship->docked or the first docked ship in the bay.
- **Why Unfinished:** The multi-docked target lookup was commented out during refactor and never replaced with dock-list resolution.
- **Fix Spec:** Uncomment/implement target lookup across ships docked with the player's ship (matching argument 2 by name against ship->docked and docked ships in bay/room, defaulting to ship->docked only when omitted) at src/space2.c:1584-1595.

### STUB-148: Historical do_fly/do_bomb removal leaves HEAVY_BOMB dead code while atmospheric flight lives in do_drive
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S08-005` | **Prior Audit Ref:** `AUD-306`
- **Locations:** [src/mud.h:1599](file:///d:/SWRIPMUD/src/mud.h#L1599), [src/space.c:6467](file:///d:/SWRIPMUD/src/space.c#L6467), [src/space.c:9240](file:///d:/SWRIPMUD/src/space.c#L9240), [area/help.are:4516](file:///d:/SWRIPMUD/area/help.are#L4516)
- **Symbols:** `HEAVY_BOMB`, `new_missile`, `fire_projectile_weapon`, `do_drive`, `drive_ship`
- **Observed Behavior:** do_fly and do_bomb stubs ('Not implemented yet!' in pre-cleanup cebe629) were deleted from src/space.c in 41caf0e, yet AUD-306 remains Deferred and half-wired remnants stay behind: HEAVY_BOMB is still defined (src/mud.h:1599), handled in new_missile (src/space.c:6467) and radar threat formatting (do_radar src/space.c:10373), and has zero firing path in fire_projectile_weapon (src/space.c:9240-9320). Meanwhile atmospheric CLOUD_CAR flight already works via do_drive/drive_ship (src/space.c:10506, 10785-10794, 10842-10843), while help FLY (area/help.are:4516) documents spell_fly only.
- **Why Unfinished:** Only the top-level command stubs were removed without deciding whether orbital bombing (HEAVY_BOMB) should be implemented via fire or purged along with dead missile branches.
- **Fix Spec:** With design confirmation: either remove HEAVY_BOMB from src/mud.h:1599, new_missile (src/space.c:6467), and do_radar (src/space.c:10373) (and remove any help/skill references if not desired), or implement bomb firing via fire_projectile_weapon/do_fire targeting landed/surface targets; keep atmospheric flight on do_drive.

### STUB-149: Retired do_upgradeship/do_degradeship leaves upgradeblock, alarm, and stale help entries stranded
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S08-006` | **Prior Audit Ref:** `AUD-306`
- **Locations:** [src/mud.h:1941](file:///d:/SWRIPMUD/src/mud.h#L1941), [src/space.c:3813](file:///d:/SWRIPMUD/src/space.c#L3813), [src/space.c:5548](file:///d:/SWRIPMUD/src/space.c#L5548), [area/help.are:2085](file:///d:/SWRIPMUD/area/help.are#L2085)
- **Symbols:** `ship_data`, `fread_ship_internal`, `do_setship`
- **Observed Behavior:** Empty no-op do_upgradeship and do_degradeship (pre-cleanup cebe629:src/space2.c:2732-2740) were superseded by the space2.c module system and removed, yet legacy fields remain live in ship_data: ship->upgradeblock (src/mud.h:1941) is saved/loaded/set in src/space.c:3814, 4211, 5548-5555, 5901-5904 with zero gameplay enforcement; ship->alarm (src/space.c:3813, 3959, 5750, 5899) has no player install path; and area/help.are:2085-2086 still advertises 'upgradeship' and 'upgradeship installalarm'.
- **Why Unfinished:** Legacy upgrade commands were deleted without cleaning up ship->upgradeblock, player alarm installation, or outdated help entries.
- **Fix Spec:** Remove dead ship->upgradeblock from ship_data/save_ship_file/fread_ship_internal/do_setship/do_showship (or enforce it in install_module if builders rely on locking ships), wire alarm installation into a module type or remove alarm if unused, and remove/rewrite stale upgradeship/installalarm entries at area/help.are:2085-2086.

### STUB-150: Non-landed ship flight vectors, hyperspace jumps, and runtime state are not persisted across reboot
- **Class:** `PERSIST-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S08-018` | **Prior Audit Ref:** None
- **Locations:** [src/space.c:3813](file:///d:/SWRIPMUD/src/space.c#L3813), [src/space.c:4138](file:///d:/SWRIPMUD/src/space.c#L4138), [src/space.c:4675](file:///d:/SWRIPMUD/src/space.c#L4675)
- **Symbols:** `save_ship_file`, `fread_ship_internal`, `resetship`
- **Observed Behavior:** save_ship_file (src/space.c:3813+) and fread_ship_internal (4138+) do not serialize transient space vectors (vx/vy/vz, hx/hy/hz, jx/jy/jz, cx/cy/cz, currspeed, realspace/hyperspace shipstate); resetship (4675+) resets ships back to home/lastdoc on boot, discarding in-flight positions and active hyperjumps across crashes or reboots.
- **Why Unfinished:** SWR ship persistence originally targeted docked/landed state only, resetting flying vessels to home docks on startup.
- **Fix Spec:** Determine with design whether non-mob player ships in realspace/hyperspace should persist coordinates, starsystem, and currspeed or intentionally dock-reset on reboot; if persisted, serialize realspace/location coordinates and starsystem in save_ship_file/fread_ship_internal and honor them in resetship.

### STUB-151: do_setship, do_setspaceobject, and do_copyship exhibit usage drift, missing saves, and unsafe copy skips
- **Class:** `PERSIST-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S08-019` | **Prior Audit Ref:** None
- **Locations:** [src/space.c:4902](file:///d:/SWRIPMUD/src/space.c#L4902), [src/space.c:5580](file:///d:/SWRIPMUD/src/space.c#L5580), [src/space.c:2611](file:///d:/SWRIPMUD/src/space.c#L2611), [src/space.c:5963](file:///d:/SWRIPMUD/src/space.c#L5963)
- **Symbols:** `do_setship`, `do_setspaceobject`, `do_copyship`
- **Observed Behavior:** Builder/admin commands in src/space.c have persistence and validation gaps: (1) do_setship omits 'Done.\n' on gravitypower/gravproj/maxintmodules/maxextmodules (5580-5594, 5758-5767) and omits save_ship on maxintmodules/maxextmodules; (2) do_setship usage text (4902-4918) lists retired cargohold/cargo# and omits class/type/upgradeblock/gravitypower/gravproj/maxintmodules/maxextmodules; (3) do_setspaceobject usage (2611-2616) omits hx/hy/hz/speed; (4) do_copyship (5963-6020) skips update_ship_modules, maxextmodules/maxintmodules/hull/energy copying, smash_tilde sanitization, and duplicate filename checks.
- **Why Unfinished:** Incremental additions to ship/spaceobject fields were not propagated to admin setters, usage strings, and copyship.
- **Fix Spec:** Call save_ship and print 'Done.\n' on all mutating branches in do_setship (src/space.c:5580-5767), sync usage strings in do_setship (4902-4918) and do_setspaceobject (2611-2616), and copy module limits/hull/energy, sanitize filenames, check duplicates, and call update_ship_modules in do_copyship (5963-6020).

### STUB-152: Newspace command argument handling, formatting, and trajectory vector checks have edge bugs
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S08-012` | **Prior Audit Ref:** None
- **Locations:** [src/space2.c:2203](file:///d:/SWRIPMUD/src/space2.c#L2203), [src/space2.c:2587](file:///d:/SWRIPMUD/src/space2.c#L2587), [src/space2.c:1064](file:///d:/SWRIPMUD/src/space2.c#L1064), [src/space.c:8016](file:///d:/SWRIPMUD/src/space.c#L8016)
- **Symbols:** `do_install_module`, `do_remove_module`, `do_show_modules`, `do_shiptrack`, `do_openbay`, `do_closebay`, `do_request`, `do_trajectory`
- **Observed Behavior:** Several newspace commands exhibit incomplete polish/error-handling: do_install_module (src/space2.c:2203) prints raw 'argument' instead of parsed item name in 'I see no $T here.'; do_remove_module (2587) passes consumed 'argstr' after one_argument; do_show_modules (2744) tests '!ship->modules' instead of matched filter count; do_shiptrack (1064-1165) silently returns nothing on empty/unknown subcommands; do_openbay/do_closebay/do_request (297, 319, 1018, 1045) omit trailing '\n'; and do_trajectory (src/space.c:8016) compares heading delta vx/vy against ship world position ctx.ship->vx/vy instead of checking zero-vector heading.
- **Why Unfinished:** Incomplete edge-case cleanup from incremental C-to-C++ command refactoring.
- **Fix Spec:** Fix message arguments in do_install_module/do_remove_module, track per-filter match count in do_show_modules, print usage in do_shiptrack on invalid/empty input, add trailing '\n' in do_openbay/do_closebay/do_request, and change src/space.c:8016 to check zero heading vector rather than vx == ctx.ship->vx || vy == ctx.ship->vy.

### STUB-153: templateparse.c omits DIR_SOMEWHERE, ignores ExtraDesc/Mudprogs, leaves cockpitroom commented, and misdocuments dirs
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S08-013` | **Prior Audit Ref:** None
- **Locations:** [src/templateparse.c:240](file:///d:/SWRIPMUD/src/templateparse.c#L240), [src/templateparse.c:102](file:///d:/SWRIPMUD/src/templateparse.c#L102), [src/templateparse.c:433](file:///d:/SWRIPMUD/src/templateparse.c#L433), [src/templateparse.c:576](file:///d:/SWRIPMUD/src/templateparse.c#L576)
- **Symbols:** `join_template_rooms`, `make_template_room`, `parse_ship_template`
- **Observed Behavior:** join_template_rooms (src/templateparse.c:240-263) omits DIR_SOMEWHERE (10), even though create_exit (168) allows dirs 0..10. make_template_room (102-159) does not copy first_extradesc or mudprogs (all 38 templates in area/templates.are currently have 0). parse_ship_template (433-443) leaves cockpitroom assignment commented out (442) and defaults engineroom to vnumArray[0] whenever a template lacks rtype 4. Additionally, the comment block at lines 576-578 reverses 15/16/17 relative to the switch cases (15=DIR_NORTHWEST, 16=DIR_SOUTHEAST, 17=DIR_SOUTHWEST).
- **Why Unfinished:** Template parser was stabilized for the 38 existing templates without finishing general room cloning, cockpitroom handling, or doc comments.
- **Fix Spec:** Add DIR_SOMEWHERE (10) handling in join_template_rooms (src/templateparse.c:240-263), fix the direction table comment at 576-578, clone extra_descr/mudprogs (or document limitation), and cleanly resolve cockpitroom/engineroom assignment in parse_ship_template (433-443).

### STUB-154: Unwired or write-only ship and spaceobject fields (trackers, destin, crash, caughtsmugcargo, autospeed, inorbitof)
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S08-016` | **Prior Audit Ref:** None
- **Locations:** [src/mud.h:1697](file:///d:/SWRIPMUD/src/mud.h#L1697), [src/space.c:995](file:///d:/SWRIPMUD/src/space.c#L995)
- **Symbols:** `space_data::crash`, `ship_data::caughtsmugcargo`, `ship_data::autospeed`, `ship_data::inorbitof`, `update_ships_realspace`, `landship`
- **Observed Behavior:** Four space struct fields in src/mud.h/src/space.c are unreferenced, write-only, or never set (trackers/destin deduplicated into S2-009): spaceobject->crash (mud.h:1697) is unused; ship->caughtsmugcargo (src/space.c:3832, 3963) is persisted/cleared without gameplay enforcement; ship->autospeed is cleared in space.c/space2.c and checked in comm.c:5724 but never set TRUE; and ship->inorbitof (src/space.c:995, 7878) is assigned on orbit entry/landing but never read or displayed.
- **Why Unfinished:** Legacy fields from incomplete/superseded space features were left in ship_data and space_data.
- **Fix Spec:** After confirming whether orbit/smuggling telemetry should surface in status/scan, remove dead fields (crash, caughtsmugcargo, autospeed) from mud.h and save/load routines, and either display ship->inorbitof in do_status/do_info or remove it (trackers/destin handled in S2-009).

### STUB-155: Dead space enums (SECT_SPACE, SHIP_REFUEL, SHIP_FLYING) and orphaned print_distance_ship malloc helper
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S08-017` | **Prior Audit Ref:** None
- **Locations:** [src/mud.h:3182](file:///d:/SWRIPMUD/src/mud.h#L3182), [src/mud.h:1592](file:///d:/SWRIPMUD/src/mud.h#L1592), [src/space.c:3118](file:///d:/SWRIPMUD/src/space.c#L3118)
- **Symbols:** `SECT_SPACE`, `SHIP_REFUEL`, `SHIP_FLYING`, `print_distance_ship`
- **Observed Behavior:** SECT_SPACE (src/mud.h:3182), SHIP_REFUEL (1592), and SHIP_FLYING (1593) have no live callers or state transitions. Additionally, print_distance_ship (src/space.c:3118-3133) allocates a 64-byte heap buffer on every call via malloc(64) and has zero callers across the codebase.
- **Why Unfinished:** Obsolete constants and formatting helper left over from older space.c revisions.
- **Fix Spec:** Remove unused print_distance_ship (src/space.c:3118-3133) and verify/remove unused enum constants SECT_SPACE, SHIP_REFUEL, and SHIP_FLYING from src/mud.h (keeping enum ordinals safe if serialized).

### STUB-156: Remove unused ship_data spaceobject/tracker fields and orphaned tracker_data struct
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S2-009` | **Prior Audit Ref:** None
- **Locations:** [src/mud.h:1889](file:///d:/SWRIPMUD/src/mud.h#L1889)
- **Symbols:** `ship_data::trackers`, `ship_data::next_in_spaceobject`, `ship_data::prev_in_spaceobject`, `ship_data::destin`, `tracker_data`
- **Observed Behavior:** ship_data declares TRACKER_DATA *trackers (line 1889), next_in_spaceobject/prev_in_spaceobject (lines 1894-1895), and SPACE_DATA *destin (line 1901), paired with struct tracker_data (lines 5179-5191), none of which have active gameplay wiring. (Deduplicated with S08-016: S2-009 owns trackers, destin, next_in_spaceobject, prev_in_spaceobject, and tracker_data.)
- **Why Unfinished:** Space tracking/linked-ship-per-body stubs were declared in mud.h during space2 work or older space prototypes without runtime implementation.
- **Fix Spec:** Remove struct tracker_data, TRACKER_DATA typedef, ship_data::trackers, next_in_spaceobject, prev_in_spaceobject, and destin from mud.h (unless Shard 08 restores homing tracker or orbital-list mechanics).

---

## 9. World Areas, Resets & World MUDProgs (31 Findings)

### STUB-157: Remove unreferenced colliding archive area/XFSCoolony.are (AUD-092)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S09-001` | **Prior Audit Ref:** `AUD-092`
- **Locations:** [area/XFSCoolony.are:24](file:///d:/SWRIPMUD/area/XFSCoolony.are#L24), [area/area.lst:40](file:///d:/SWRIPMUD/area/area.lst#L40), [area/xfscolony.are:1](file:///d:/SWRIPMUD/area/xfscolony.are#L1)
- **Symbols:** `#1800`, `xfscolony.are`
- **Observed Behavior:** area/XFSCoolony.are (824 lines, 71 rooms #1800-#1870 with 0 mobs, 0 objects, empty room descriptions, and #AREA '{PROTO} Darrik's area in progress~') sits unreferenced outside area/area.lst:40, colliding on all 71 room VNUMs with active area/xfscolony.are if loaded.
- **Why Unfinished:** Wave 4 excluded XFSCoolony.are from area/area.lst to avoid the boot exit(1) collision, leaving the unfinished duplicate archive on disk.
- **Fix Spec:** Delete area/XFSCoolony.are from the repository after confirming area/xfscolony.are contains the canonical XFS Space Colony rooms (#1800-#1900), mobiles, and objects.

### STUB-158: Wire 8 unreachable/disconnected active areas into world navigation graph
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S1` | **Effort:** `L` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-029` | **Prior Audit Ref:** None
- **Locations:** [area/monument.plaza:1087](file:///d:/SWRIPMUD/area/monument.plaza#L1087), [area/darkhand:738](file:///d:/SWRIPMUD/area/darkhand#L738), [area/hoth.are:412](file:///d:/SWRIPMUD/area/hoth.are#L412), [area/dagobah:571](file:///d:/SWRIPMUD/area/dagobah#L571), [area/mc90:619](file:///d:/SWRIPMUD/area/mc90#L619), [area/questmaze.are:1](file:///d:/SWRIPMUD/area/questmaze.are#L1), [area/xfscolony.are:376](file:///d:/SWRIPMUD/area/xfscolony.are#L376), [area/mall:1791](file:///d:/SWRIPMUD/area/mall#L1791)
- **Symbols:** `R#26020`, `R#600`, `R#11206`, `R#8200`, `R#6700`, `R#23500`, `R#1800`, `R#7399`
- **Observed Behavior:** BFS over all active exits, planets/planet.lst, space/space.lst, space/ship.lst, and MUDProg transfers shows 8 active areas have zero mortal entry paths: monument.plaza (100 rooms, 3 one-way exits OUT to coruscant_streets #336/#447/#448, 0 IN), darkhand (100 rooms, contains approved Captain Harlef #613 quest target), hoth.are (44 rooms), dagobah (91 rooms + jediroom.are 2 rooms), mc90 (100 rooms), questmaze.are (200 rooms), xfscolony.are (72 rooms), and hunters.guild (only reachable via builder room mall #7399).
- **Why Unfinished:** Area files were activated in area/area.lst without corresponding return exits in coruscant_streets, planet/spaceobject entries in planets/planet.lst & space/space.lst, or ship entries in space/ship.lst.
- **Fix Spec:** 1) Add bidirectional exits between coruscant_streets (#447/#448) and monument.plaza (#26020/#26051). 2) Register space/planets/ships for darkhand (#600, required for Harlef courier), xfscolony (#1800/#1900), dagobah (#8200), hoth (#11206), and mc90 (#6700), or wire shuttle/turbocar stops. 3) Wire questmaze.are (#23500) to a quest portal/NPC or remove from active rotation if event-only.

### STUB-159: Fix 100M credit drop exploit and unbalanced if/endif MUDProgs
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S09-032` | **Prior Audit Ref:** None
- **Locations:** [area/hunters.guild:232](file:///d:/SWRIPMUD/area/hunters.guild#L232), [area/corus.pt2:487](file:///d:/SWRIPMUD/area/corus.pt2#L487), [area/quarren.are:191](file:///d:/SWRIPMUD/area/quarren.are#L191)
- **Symbols:** `M#6602`, `M#10247`, `M#6807`
- **Observed Behavior:** Three active MUDProgs contain logic/syntax defects: (1) hunters.guild:232 M#6602 > act_prog gives~ executes 'drop 100000000 credits' unconditionally after every give trigger; (2) corus.pt2:487 M#10247 > give_prog reportinvestment~ opens 'if ovnuminv(23098) >= 1' without a closing 'endif'; (3) quarren.are:191-197 M#6807 > rand_prog 15~ has an extra closing 'endif' (depth -1).
- **Why Unfinished:** Builder/testing leftovers and unbalanced control flow were never cleaned before activation.
- **Fix Spec:** Delete 'drop 100000000 credits' at area/hunters.guild:232; insert 'endif' at area/corus.pt2:495 before '~'; remove the redundant 'endif' at area/quarren.are:197.

### STUB-160: Clean up 18 empty-body MUDProgs across hunters.guild, quarren.are, and Ryloth.are
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-031` | **Prior Audit Ref:** None
- **Locations:** [area/hunters.guild:173](file:///d:/SWRIPMUD/area/hunters.guild#L173), [area/quarren.are:439](file:///d:/SWRIPMUD/area/quarren.are#L439), [area/Ryloth.are:168](file:///d:/SWRIPMUD/area/Ryloth.are#L168)
- **Symbols:** `M#6602`, `M#6819`, `M#6820`, `M#890`
- **Observed Behavior:** 18 MUDProgs have empty bodies or empty trigger keywords: hunters.guild:173 ('> act_prog Hasti~' unfinished bounty branch for Hasti Troujow), quarren.are:439 ('> speech_prog ~') & :498 ('> act_prog ~'), Ryloth.are:168 ('> fight_prog 100~'), and 14 empty room progs in Ryloth.are (:471,:508,:576,:613,:632,:662,:722,:743,:772,:793,:841,:884,:934,:977).
- **Why Unfinished:** Unfinished builder triggers and empty rand_prog 100 hooks were saved into active area files.
- **Fix Spec:** Remove the 17 empty-body/empty-keyword triggers in quarren.are and Ryloth.are; for hunters.guild:173, implement Hasti Troujow bounty capture turn-in matching :175-'Willard' or remove the empty hook if Hasti is retired.

### STUB-161: Remove disabled debug speech_prog goober123goober in omni_complex R#122 (Batch B)
- **Class:** `EMPTY-NOOP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-011` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/omni_complex:515](file:///d:/SWRIPMUD/area/omni_complex#L515)
- **Symbols:** `R#122`
- **Observed Behavior:** area/omni_complex:515-517 defines '> speech_prog goober123goober ~' whose entire body is 'break', replacing the broken 'mpat gilito mpoload 22501' / 'drop glitterstim' script.
- **Why Unfinished:** The historical backdoor/debug trigger referenced unloaded mobile 'gilito' and missing object #22501, and was left as an inert 'break' stub.
- **Fix Spec:** Delete lines 515-517 ('> speech_prog goober123goober ~' through '~') from room #122 in area/omni_complex.

### STUB-162: Remove disabled speech_prog autopilot stub on limbo.are M#40 (Batch B)
- **Class:** `EMPTY-NOOP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-012` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/limbo.are:576](file:///d:/SWRIPMUD/area/limbo.are#L576)
- **Symbols:** `M#40`
- **Observed Behavior:** area/limbo.are:576-578 (M#40 'The ship upgrades technician') has '> speech_prog autopilot~' containing only 'break', replacing the broken 'mpat 5991 autopilot' command.
- **Why Unfinished:** Room #5991 belongs to an inactive ship file (space/spacegarage.ship:54) and ship autopilot/upgrades are unfinished in space2.c (AUD-306), leaving M#40 with a dead break-only trigger.
- **Fix Spec:** Delete '> speech_prog autopilot~' (area/limbo.are:576-578) from M#40 (or replace 'break' with an explanatory 'say' line if M#40 is wired into ship upgrade flows under AUD-306).

### STUB-163: Remove mispaired Corellian Diktat package trigger on Master Yoda M#50 (Batch B)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-013` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/limbo.are:595](file:///d:/SWRIPMUD/area/limbo.are#L595), [area/corus.pt2:648](file:///d:/SWRIPMUD/area/corus.pt2#L648), [area/corellia.are:105](file:///d:/SWRIPMUD/area/corellia.are#L105)
- **Symbols:** `M#50`, `O#10208`, `M#10504`
- **Observed Behavior:** area/limbo.are:595-607 (M#50 Master Yoda > act_prog package.~) checks 'if ovnuminv(10208) >= 1', but #10208 (corus.pt2:648) is 'package to diktat on corellia' and already has its canonical recipient on Corellian Diktat M#10504 (corellia.are:104-114). Yoda M#50 also has no #RESETS placement.
- **Why Unfinished:** Copy-pasted courier handler on Yoda #50 targets an item belonging to Corellian Diktat #10504.
- **Fix Spec:** Delete the mispaired '> act_prog package.~' block (limbo.are:595-607) from Master Yoda M#50, leaving #10208 delivery exclusively on Corellian Diktat M#10504.

### STUB-164: Remove broken test MUDProgs on limbo.are Room #10 (Batch B)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-014` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/limbo.are:1475](file:///d:/SWRIPMUD/area/limbo.are#L1475), [src/mud_prog.c:385](file:///d:/SWRIPMUD/src/mud_prog.c#L385)
- **Symbols:** `R#10`, `mprog_do_ifcheck`
- **Observed Behavior:** area/limbo.are:1475-1485 (R#10 Empty Apartment) has '> entry_prog 100~' executing invalid syntax 'if $n == isimm' (hits mud_prog.c:387 'Ifcheck syntax error' because no parentheses are present) and '> speech_prog 100~' spawning mob #329 (coruscant_streets) to drop ration #10313 whenever '100' is spoken.
- **Why Unfinished:** R#10 is a legacy builder test room whose unmigrated MUDProgs were flagged in Batch B.
- **Fix Spec:** Remove both test programs (limbo.are:1475-1486) from R#10 (alternative if keeping R#10 active: fix line 1476 to 'if isimmort($n)' and rename trigger at :1480 to 'speech_prog ration~').

### STUB-165: Remove commented duplicate wield reset in space.are:9773
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PARTIAL-FIX` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S09-024` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/space.are:9773](file:///d:/SWRIPMUD/area/space.are#L9773)
- **Symbols:** `M#32036`
- **Observed Behavior:** area/space.are:9773 retains '* Duplicate wield reset: E 1 53 1 16' immediately below the valid 'E 1 53 1 16' at line 9772.
- **Why Unfinished:** Wave 4 commented out the duplicate reset line rather than deleting it cleanly.
- **Fix Spec:** Delete the commented line '* Duplicate wield reset: E 1 53 1 16' at area/space.are:9773.

### STUB-166: Resolve historical exit removals & orphaned Akatamer prose (AUD-246)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-028` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/hunters.guild:595](file:///d:/SWRIPMUD/area/hunters.guild#L595), [area/quarren.are:4675](file:///d:/SWRIPMUD/area/quarren.are#L4675), [area/grand_towers:1205](file:///d:/SWRIPMUD/area/grand_towers#L1205), [area/mosespa.are:630](file:///d:/SWRIPMUD/area/mosespa.are#L630)
- **Symbols:** `R#6600`, `R#6908`, `R#5064`, `R#3301`
- **Observed Behavior:** Commit 41caf0e removed 7 broken exits pointing to unloaded VNUMs: grand_towers #5064 (D2->1250, D8->20800), hunters.guild #6600 (D2->5604), mosespa.are #3301 (D3->31570), quarren.are #6882 (D2->21055), #6905 (D3->21016), #6908 (D1->21081). Removing D2->5604 severed hunters.guild's public entrance, and quarren.are:4675 still reads 'To the east is the land and city of Akatamer'.
- **Why Unfinished:** Wave 4 pruned the broken exits to pass boot validation without re-attaching hunters.guild or updating quarren.are room descriptions.
- **Fix Spec:** Wire a bidirectional city exit into hunters.guild #6600 (proposed: link D2 south from #6600 to an active Coruscant/Kuat street room) and remove the orphaned 'To the east is the land and city of Akatamer' sentence at quarren.are:4675 (keep grand_towers #5064 and mosespa #3301 exits removed).

### STUB-167: Remove duplicate Hapes jewels if rand(0) branch on Koh'shak in Ryloth.are
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-002` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/Ryloth.are:116](file:///d:/SWRIPMUD/area/Ryloth.are#L116), [area/kuatcity.are:288](file:///d:/SWRIPMUD/area/kuatcity.are#L288)
- **Symbols:** `M#822`, `M#23094`
- **Observed Behavior:** area/Ryloth.are:116 (M#822 Koh'shak > act_prog gives~) gates its 250,000-credit Hapes jewels payout behind 'if rand(0)' (formerly 'if ovnuminv(24611) == 1'), duplicating the identical Queen Mother of Hapes speech/reward script on Kuat M#23094 (area/kuatcity.are:278-303) and lacking item #24611.
- **Why Unfinished:** Missing item prototype #24611 and duplicate copy-pasted reward logic (including double credit creation via 'give 250000 credits $n' + 'drop 250000 credits' at lines 122-123) were gated behind if rand(0).
- **Fix Spec:** Remove the dead if rand(0)..endif branch (Ryloth.are:116-124) and duplicate Hapes speech_prog (Ryloth.are:128-136) on Koh'shak M#822, consolidating the Queen Mother's jewels turn-in on Kuat M#23094 (S09-008). Alternative if Ryloth is kept instead of Kuat: author distinct item VNUM, consume via mpat 10299, and remove drop 250000 credits.

### STUB-168: Restore special Ryll Ale turn-in on Ryloth bartender M#899 (Batch A)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-003` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/Ryloth.are:419](file:///d:/SWRIPMUD/area/Ryloth.are#L419)
- **Symbols:** `M#899`
- **Observed Behavior:** area/Ryloth.are:419 (M#899 > act_prog gives~) gates the special Ryll Ale delivery ('Ah, my special Ry...um, Ale', mpwithdraw 5000, give 5000 credits $n, mpgain $n 5 100000) behind 'if rand(0)' (formerly 'if ovnuminv(2100) >= 1'). Line 427 also prints '&gThe Bitch forgot to pay you!' unconditionally.
- **Why Unfinished:** Object #2100 does not exist in any area file, so the turn-in was disabled with if rand(0) and retains conflicting payout/taunt commands.
- **Fix Spec:** Author object #2100 ('special ryll ale', ITEM_DRINK_CON, TAKE, weight 2, cost 100) in Ryloth.are (or an approved supplier area), restore 'if ovnuminv(2100) >= 1' at Ryloth.are:419, consume 1 ale via existing 'mpat 10299 drop all'/'mpat 10299 mppurge', pay 5,000 credits + 100,000 smuggling XP once per delivered bottle, and remove line 427.

### STUB-169: Restore Locke bounty turn-in on Coruscant M#10209 (Batch A)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-004` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/corus.pt2:343](file:///d:/SWRIPMUD/area/corus.pt2#L343)
- **Symbols:** `M#10209`
- **Observed Behavior:** area/corus.pt2:343 (M#10209 > act_prog Locke.~) checks 'if rand(0)' (formerly 'if ovnuminv(24611) >= 1'), otherwise saying 'That's not the corpse of Locke!' and purging any given item.
- **Why Unfinished:** The script reused missing VNUM 24611 (also used by Ryloth/Kuat jewels) for a Locke bounty corpse that has no prototype in area/*.are.
- **Fix Spec:** Author a dedicated corpse object #10219 ('the corpse of Locke', ITEM_TRASH, TAKE, weight 100, matching #10212-#10216 in corus.pt2) and a corresponding Locke target mobile/drop source, replace 'if rand(0)' at corus.pt2:343 with 'if ovnuminv(10219) >= 1', retain 5,000 credits + 5,000 bounty XP payout, and purge consumed corpse in #10299.

### STUB-170: Restore Riiice stolen disk courier quest on M#10248 (Batch A)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-005` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/corus.pt2:533](file:///d:/SWRIPMUD/area/corus.pt2#L533), [area/corellia.are:2251](file:///d:/SWRIPMUD/area/corellia.are#L2251)
- **Symbols:** `M#10248`
- **Observed Behavior:** area/corus.pt2:533 (M#10248 Riiice Representative > give_prog diskstolen~) uses 'if rand(0)' (formerly 'if ovnuminv(10598) >= 1') and always rejects the gift, even though object #10248 job list (corus.pt2:782) still advertises 'Obtain the stolen disk from the bandits on Corellia'.
- **Why Unfinished:** Object #10598 (the stolen disk in Corellia's 10500-series VNUM range) does not exist in area/corellia.are #OBJECTS, so the turn-in was disabled.
- **Fix Spec:** Author object #10598 ('diskstolen stolen disk', 'a stolen data disk', ITEM_TRASH, TAKE, weight 1) in area/corellia.are and reset it on a Corellia bandit NPC/container; restore 'if ovnuminv(10598) >= 1' at corus.pt2:533, consume disk via #10299, award 3,000 credits and proposed 50,000 leadership XP (vs unscaled 1,000,000 at :538).

### STUB-171: Restore or unify Commander Willard dead-bounty turn-in in hunters.guild (Batch A)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-006` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/hunters.guild:146](file:///d:/SWRIPMUD/area/hunters.guild#L146), [area/hunters.guild:175](file:///d:/SWRIPMUD/area/hunters.guild#L175)
- **Symbols:** `M#6602`
- **Observed Behavior:** area/hunters.guild:146 (M#6602 Receptionist > act_prog Willard~) checks 'if rand(0)' (formerly 'if ovnuminv(11113) >= 1') and falls through to 'That's not Commander Willard!'. A second '> act_prog Willard~' block at :175 handles live capture ('if name($n) == Willard'), matching bounty board #6617:549 ('Wanted: Dead or Alive').
- **Why Unfinished:** Object #11113 (Commander Willard's corpse) does not exist in any area file, leaving the dead-delivery branch disabled while live-delivery remains separate.
- **Fix Spec:** Author object #11113 ('the corpse of Commander Willard', ITEM_TRASH, TAKE, weight 100) and a Commander Willard mobile in hoth.are (or hunters.guild), merge :145 and :175 into a single '> act_prog Willard~' block handling both 'if name($n) == Willard' (15,000 cr / 15,000 XP) and 'if ovnuminv(11113) >= 1' (10,000 cr / 5,000 XP), and remove duplicate 'drop 10000 credits' at :152.

### STUB-172: Restore missing bounty turn-in branch for VNUM 3202 in hunters.guild (Batch A)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-007` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/hunters.guild:222](file:///d:/SWRIPMUD/area/hunters.guild#L222), [area/hunters.guild:545](file:///d:/SWRIPMUD/area/hunters.guild#L545)
- **Symbols:** `M#6602`, `O#6617`
- **Observed Behavior:** area/hunters.guild:222 (M#6602 Receptionist > act_prog gives~) gates a 15,000-credit / 16,000-XP bounty reward behind 'if rand(0)' (formerly 'if ovnuminv(3202) >= 1'), and also emits a mismatched 'drop 20000 credits' at line 228.
- **Why Unfinished:** Object #3202 is missing from all loaded areas, leaving an unfulfilled bounty slot (bounty list #6617:543-545 lists Ishi Tib, Kendalina, and Wulgren without active corpse turn-ins).
- **Fix Spec:** Author object #3202 (proposed: 'the corpse of Wulgren', ITEM_TRASH, TAKE, weight 100, matching #6617:545) with a corresponding mobile drop source, restore 'if ovnuminv(3202) >= 1' at hunters.guild:222, consume corpse via #10299, award 15,000 credits + 16,000 bounty XP, and delete 'drop 20000 credits' at :228.

### STUB-173: Restore Queen Mother of Hapes jewel turn-in in kuatcity.are (Batch A)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-008` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/kuatcity.are:288](file:///d:/SWRIPMUD/area/kuatcity.are#L288)
- **Symbols:** `M#23094`
- **Observed Behavior:** area/kuatcity.are:288 (M#23094 > act_prog royal~) uses 'if rand(0)' (formerly 'if ovnuminv(24611) == 1'), causing every 'give royal ...' attempt to fall through to the hostile 'Are you trying to cheat me... murder $n' branch.
- **Why Unfinished:** Object #24611 (the Queen Mother of Hapes's royal jewels) is missing from area/*, so the turn-in was disabled.
- **Fix Spec:** Author object #24611 ('royal jewels queen hapes', 'the Queen Mother's royal jewels', ITEM_TREASURE, TAKE, weight 1) and place it on a high-level royal/vault reset; restore 'if ovnuminv(24611) == 1' at kuatcity.are:288, consume item via #10299, and confirm single payout (proposed 25,000 credits vs original 250,000).

### STUB-174: Restore MC90 Captain package delivery quest on M#6703 (Batch A)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-009` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/mc90:89](file:///d:/SWRIPMUD/area/mc90#L89)
- **Symbols:** `M#6703`
- **Observed Behavior:** area/mc90:89 (M#6703 Rebel Alliance Captain > act_prog package~) checks 'if rand(0)' (formerly 'if ovnuminv(21209) >= 1'), rejecting any package given and running 'drop all'.
- **Why Unfinished:** Object #21209 is absent from all area files, and area/mc90 itself is currently unreachable because no MC90 ship is active in space/ship.lst.
- **Fix Spec:** Author object #21209 ('package mc90 captain', 'a package addressed to the MC90 Captain', ITEM_TRASH, TAKE, weight 2) issued by a Rebel/Riiice quest giver, restore 'if ovnuminv(21209) >= 1' at mc90:89, remove duplicate 'drop 2500 credits' at :93, keep 2,500 credits + 100,000 leadership XP once per consumed package, and pair with active MC90 ship wiring.

### STUB-175: Restore Masoc missing package #22502 delivery in coruscant_streets (Batch B)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-015` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/coruscant_streets:1097](file:///d:/SWRIPMUD/area/coruscant_streets#L1097)
- **Symbols:** `M#425`
- **Observed Behavior:** area/coruscant_streets:1096-1110 (M#425 Masoc > act_prog gives~) checks 'if ovnumcarry(22502)', which always evaluates false because object #22502 does not exist in any area file, causing Masoc to say 'This isn't for me' and 'drop all'.
- **Why Unfinished:** The courier item #22502 was never defined or authored in active areas.
- **Fix Spec:** Author object #22502 ('package masoc sealed', 'a sealed package for Masoc', ITEM_TRASH, TAKE, weight 2) with an issuing NPC or courier reset, add 'mpat 10299 mppurge' cleanup (fixing partial 'purge package' at :1104), and confirm the 10,000-credit / 40,000-XP payout.

### STUB-176: Restore 2 unavailable prototype resets in corulag.are (Batch C)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-016` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/corulag.are:4279](file:///d:/SWRIPMUD/area/corulag.are#L4279), [area/corulag.are:4285](file:///d:/SWRIPMUD/area/corulag.are#L4285)
- **Symbols:** `R#21849`, `M#21808`
- **Observed Behavior:** area/corulag.are comments out 2 resets as '* Unavailable prototype:': M 1 10104 4 21849 (Diplomat Instruction room, alongside M#21809) at line 4279 and G 1 28207 1 (shop inventory on Madame Sharkar M#21808 in Sharkar's Fashions #21942) at line 4285.
- **Why Unfinished:** Wave 4 commented out broken prototype VNUMs #10104 (mob) and #28207 (object) instead of authoring or substituting them.
- **Fix Spec:** Author mob #10104 ('corulag diplomat guard', lvl 25) or replace line 4279 with existing Corulag mob #21809; author object #28207 ('formal dress cloak', ITEM_ARMOR, TAKE|WEAR_ABOUT) in corulag.are or replace line 4285 with existing Sharkar apparel and uncomment both resets.

### STUB-177: Restore 12 unavailable resets in hunters.guild (Batch C)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-019` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/hunters.guild:1338](file:///d:/SWRIPMUD/area/hunters.guild#L1338), [area/hunters.guild:1355](file:///d:/SWRIPMUD/area/hunters.guild#L1355), [area/hunters.guild:1367](file:///d:/SWRIPMUD/area/hunters.guild#L1367), [area/hunters.guild:1370](file:///d:/SWRIPMUD/area/hunters.guild#L1370)
- **Symbols:** `R#6635`, `M#6603`, `R#6631`, `M#6605`, `R#6628`
- **Observed Behavior:** area/hunters.guild comments out 12 '* Unavailable prototype:' resets (per 10b-verify-world-e2e.md): 4x M 204 in Guild Private Landing Pad #6635 (:1338-1341), G 5652 on Salesman M#6603 (:1355), O 2205 in Head Nurse's Office #6631 (:1367), 5x G 2222/9551/2218/2214/2220 drinks on Barkeep M#6605 (:1370-1374), and O 2213 in Ghesinn's Bar #6628 (:1375).
- **Why Unfinished:** Nine referenced prototypes (#204, #5652, #2205, #2213, #2214, #2218, #2220, #2222, #9551) belong to unloaded areas and were commented out, leaving Armist's bar (#6605) with zero stock.
- **Fix Spec:** Wire shared guard #204 (S09-018) at :1338-1341; author local hunters.guild objects (#6620-#6627 or original IDs) for Salesman item (#5652), medical cabinet/chair (#2205), bar counter (#2213), and 5 bar drinks (#2214,#2218,#2220,#2222,#9551), and uncomment all 12 resets.

### STUB-178: Fix 5 remaining active-area MUDProgs disabled with 0% probability and invalid commands (Ryloth.are:632 deduped to S09-031)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PARTIAL-FIX` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-030` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/corellia.are:1785](file:///d:/SWRIPMUD/area/corellia.are#L1785), [area/mall:425](file:///d:/SWRIPMUD/area/mall#L425), [area/quarren.are:218](file:///d:/SWRIPMUD/area/quarren.are#L218)
- **Symbols:** `R#10570`, `M#7314`, `M#6808`, `O#6820`
- **Observed Behavior:** Wave 4 normalized malformed empty-arg MUDProg headers to '0~' (0% trigger chance): corellia.are:1785,1788 (R#10570 rand_prog 0 / greet_prog 0 with non-command prose), mall:425 (M#7314 all_greet_prog 0 with test lines), quarren.are:218 (M#6808 Ketson all_greet_prog 0), and quarren.are:1061 (O#6820 greet_prog 0 with invalid '&B ^B Say'). (Ryloth.are:632 is also an empty-body prog and is removed once under S09-031.)
- **Why Unfinished:** Setting trigger percentage to 0 satisfied parser checks while silently disabling valid scripts (Ketson, Faro) and leaving garbage/test triggers in place.
- **Fix Spec:** Restore quarren.are:218 to '> all_greet_prog 100~' and corellia.are:1785,1788 to '> rand_prog 20~' / '> greet_prog 100~' using valid 'mpecho'/'say' commands; remove dead test/broken triggers at mall:425-430 and quarren.are:1061-1063 (Ryloth.are:632 removed under S09-031).

### STUB-179: Repair 77 EX_LOCKED doors with key -1 across 15 active areas
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PARTIAL-FIX` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-033` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/kuatcity.are:2412](file:///d:/SWRIPMUD/area/kuatcity.are#L2412), [area/grand_towers_suites:162](file:///d:/SWRIPMUD/area/grand_towers_suites#L162), [area/hunter.ships:1246](file:///d:/SWRIPMUD/area/hunter.ships#L1246), [area/xfscolony.are:1092](file:///d:/SWRIPMUD/area/xfscolony.are#L1092)
- **Symbols:** `R#23065`, `R#5108`, `R#6480`, `R#1837`
- **Observed Behavior:** 77 EX_LOCKED (BV02 = mask 4) exits across 15 active areas (coruscant_streets, darkhand, xfscolony.are, grand_towers_suites, mc90, quarren.are, corus.jail, corellia.are, executor.are, avenger.are, ImpYApart.are, VictorySDs.are, kuatcity.are, plus 3 exits in monument.plaza and 1 in questmaze.are) have EX_LOCKED set with key = -1, including exits where Wave 4 stripped missing key VNUMs to -1.
- **Why Unfinished:** Setting key VNUMs to -1 avoided boot-time key errors while leaving doors locked with no matching key object.
- **Fix Spec:** Clear EX_LOCKED (bit 4, e.g. 7 -> 3 or 1) on non-jail/non-apartment doors where no key is intended (kuatcity #23055-#23112, grand_towers_suites #5108-#5109, hunter.ships #6480-#6482, xfscolony #1837), or author matching keycard items for restricted security doors (jail cells, ship bridges).

### STUB-180: Resolve turkey vs packaged ration #10313 substitution in omni_complex R#101 (Batch B)
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `PARTIAL-FIX` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-010` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/omni_complex:145](file:///d:/SWRIPMUD/area/omni_complex#L145), [area/newacad.are:592](file:///d:/SWRIPMUD/area/newacad.are#L592)
- **Symbols:** `R#101`, `O#10313`
- **Observed Behavior:** area/omni_complex:145-148 ('> speech_prog turkey~') spawns #10313 ('ration standard packaged' from area/newacad.are:592) instead of missing prototype #21016 ('A turkey steps in, and is suddenly vaporized into a delicious meal.').
- **Why Unfinished:** Wave 4 substituted #10313 to prevent a missing-VNUM error without confirming whether a dedicated roast turkey prototype #21016 should be authored or the trigger renamed.
- **Fix Spec:** Author object #21016 ('turkey roast meal', 'a delicious roast turkey', ITEM_FOOD, TAKE, value0=50, weight=5) in area/omni_complex and restore 'mpoload 21016'/'drop turkey' at :146-147 (alternative: rename trigger at :145 to 'speech_prog ration~' if keeping #10313).

### STUB-181: Restore unavailable weapon reset #28100 in honoghr (Batch C)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-017` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/honoghr:1620](file:///d:/SWRIPMUD/area/honoghr#L1620)
- **Symbols:** `M#1010`
- **Observed Behavior:** area/honoghr:1620 comments out '* Unavailable prototype: E 1 28100 1 16' (wield slot 16) on mob #1010 in Hut #1020.
- **Why Unfinished:** Object #28100 is absent from all loaded areas, leaving mob #1010 without a wielded weapon.
- **Fix Spec:** Replace #28100 at honoghr:1620 with existing Noghri weapon #1001 or #53 (vibroblade) used on adjacent resets (:1613, :1625), or author #28100, and uncomment the E reset.

### STUB-182: Restore or retire 3 generic crew resets #204 in hunter.ships (Batch C)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-018` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/hunter.ships:1809](file:///d:/SWRIPMUD/area/hunter.ships#L1809), [area/hunter.ships:1811](file:///d:/SWRIPMUD/area/hunter.ships#L1811)
- **Symbols:** `R#6407`
- **Observed Behavior:** area/hunter.ships:1809-1811 comments out 3 copies of '* Unavailable prototype: M 1 204 92 6407' in CR90 Boarding Bay #6407.
- **Why Unfinished:** Mob prototype #204 (also referenced in hunters.guild and mall) is missing from area/*.
- **Fix Spec:** Author shared generic security/crew mob #204 ('shipboard security trooper', lvl 15, sentinel) in coruscant_streets (or limbo.are) and uncomment lines 1809-1811; alternative if Boarding Bay #6407 should stay unguarded, remove lines 1809-1811.

### STUB-183: Restore unavailable food/drink shop reset #31522 in kashyyyk (Batch C)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-020` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/kashyyyk:1746](file:///d:/SWRIPMUD/area/kashyyyk#L1746)
- **Symbols:** `M#28608`, `R#28615`
- **Observed Behavior:** area/kashyyyk:1746 comments out '* Unavailable prototype: G 1 31522 1' on female Wookiee shop owner M#28608 in Delicious Foods and Drinks #28615.
- **Why Unfinished:** Object #31522 (also referenced in quarren.are:5494) does not exist in any loaded area.
- **Fix Spec:** Author #31522 ('travel ration stew', ITEM_FOOD, TAKE, value0=24, cost=15) or substitute #10313 (packaged ration) at kashyyyk:1746 and uncomment the G reset.

### STUB-184: Restore 4 unavailable resets in area/mall (Batch C)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-021` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/mall:1764](file:///d:/SWRIPMUD/area/mall#L1764), [area/mall:1767](file:///d:/SWRIPMUD/area/mall#L1767), [area/mall:1771](file:///d:/SWRIPMUD/area/mall#L1771)
- **Symbols:** `R#7300`, `R#7311`, `R#7388`
- **Observed Behavior:** area/mall comments out 4 resets: 2x M 204 in Mall Parking lot #7300 (:1764-1765), O 21203 in #7311 (:1767), and O 1454 in Complaint Office #7388 (:1771).
- **Why Unfinished:** Missing mob #204 and missing furniture/fixture objects #21203 and #1454 were commented out without replacement.
- **Fix Spec:** Wire shared guard #204 (S09-018) at :1764-1765; author mall fixture objects (#7312 desk/terminal for #7311 and #7313 complaint box/chair for #7388, or original #21203/#1454) and uncomment the resets.

### STUB-185: Restore 3 unavailable shop/guard resets in mosespa.are (Batch C)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-022` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/mosespa.are:1733](file:///d:/SWRIPMUD/area/mosespa.are#L1733), [area/mosespa.are:1741](file:///d:/SWRIPMUD/area/mosespa.are#L1741), [area/mosespa.are:1759](file:///d:/SWRIPMUD/area/mosespa.are#L1759)
- **Symbols:** `M#3305`, `M#3307`, `M#3301`
- **Observed Behavior:** area/mosespa.are comments out 3 G resets: G 28207 on Jawa shopkeeper M#3305 (:1733), G 31506 on shopkeeper M#3307 (:1741), and G 24600 on Customs Guard M#3301 (:1759).
- **Why Unfinished:** Objects #28207, #31506 (canteen, previously substituted with #10314 in grand_towers_suites:41), and #24600 do not exist in active areas.
- **Fix Spec:** Substitute #10314 (water canteen) for #31506 at :1741, wire #28207 (S09-016) at :1733, and author #24600 (customs pass/badge or blaster gear) at :1759, then uncomment all 3 G resets.

### STUB-186: Restore 7 unavailable cook/cell resets in quarren.are (Batch C)
- **Class:** `WORLD-DATA-STUB` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-023` | **Prior Audit Ref:** `AUD-246`
- **Locations:** [area/quarren.are:5494](file:///d:/SWRIPMUD/area/quarren.are#L5494), [area/quarren.are:5585](file:///d:/SWRIPMUD/area/quarren.are#L5585), [area/quarren.are:5590](file:///d:/SWRIPMUD/area/quarren.are#L5590), [area/quarren.are:5596](file:///d:/SWRIPMUD/area/quarren.are#L5596)
- **Symbols:** `M#6804`, `R#6931`, `R#6932`, `R#6930`
- **Observed Behavior:** area/quarren.are comments out 7 resets: G 31522 on Shela kitchen cook M#6804 (:5494) and paired O 21115 + O 21116 fixtures in Security Cells #6931 (:5585-5586), #6932 (:5590-5591), and #6930 (:5596-5597).
- **Why Unfinished:** Objects #31522, #21115, and #21116 do not exist in active areas.
- **Fix Spec:** Wire #31522 (S09-020) at :5494 and author #21115 (cell bench/cot, ITEM_FURNITURE) + #21116 (cell basin/bucket, ITEM_FOUNTAIN or ITEM_TRASH) in quarren.are, then uncomment all 7 resets.

### STUB-187: Resolve void/placeholder rooms, byss.jail stub area, and active BV30 prototype flags
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S3` | **Effort:** `L` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-034` | **Prior Audit Ref:** None
- **Locations:** [area/byss.jail:1](file:///d:/SWRIPMUD/area/byss.jail#L1), [area/xfscolony.are:287](file:///d:/SWRIPMUD/area/xfscolony.are#L287), [area/space.are:1](file:///d:/SWRIPMUD/area/space.are#L1), [area/kashyyyk:1](file:///d:/SWRIPMUD/area/kashyyyk#L1)
- **Symbols:** `R#9050`, `O#1811`
- **Observed Behavior:** Active area files contain unfinished builder remnants: area/byss.jail consists solely of 2 'Floating in a void' rooms (#9050,#9099), 2 'dude' mobs, and 3 'dud' objects (#9050,#9051,#9099); clean .are section parsing confirms 723 non-void empty-description rooms, 234 void/dud rooms (xfscolony.are:287-334 also defines 6 'placeholder' state-token objects #1811-#1816 used by #1808-#1810), and 651 BV30 PROTOTYPE flags (95 mobs, 102 objects, 454 rooms) across 28 active areas.
- **Why Unfinished:** Areas were activated in area.lst without running installarea or pruning unfinished void/dud stubs.
- **Fix Spec:** Remove stub-only area/byss.jail from area/area.lst (and delete unused dud/void rooms #1850-#1870 etc. after verifying no ship/reset refs); rename xfscolony.are #1811-#1816 from 'placeholder' to descriptive simulator tokens; author descriptions for active non-void rooms or mark as ship/template interiors; clear BV30 PROTOTYPE flags on finalized areas.

---

## 10. Help, System Config & Documentation (12 Findings)

### STUB-188: Author missing area/help.are topics for all 7 live Trivia commands
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Scanner`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S07-018` | **Prior Audit Ref:** None
- **Locations:** [src/trivia.c:92](file:///d:/SWRIPMUD/src/trivia.c#L92)
- **Symbols:** `do_trivia`, `do_trivia_join`, `do_trivia_answer`, `do_trivia_chat`, `do_trivia_score`, `do_trivia_question`, `do_trivia_winner`
- **Observed Behavior:** All 7 registered trivia commands (trivia, tjoin, tanswer, tchat, tscore, tquestion, twinner) in src/trivia.c and system/commands.dat:4330-4384 have zero help entries in area/help.are.
- **Why Unfinished:** Trivia module was wired into commands.dat without corresponding help documentation.
- **Fix Spec:** Add level-0 help topic (TJOIN TANSWER TCHAT TSCORE) and level-101 staff help topic (TRIVIA TQUESTION TWINNER) to area/help.are documenting arguments and prize mechanics.

### STUB-189: Add help.are topics for 142 live commands missing documentation
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Scanner`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `L` | **Design Confirm:** No
- **Source Provenance:** `S09-035 (merged: S08-020 (partial), S06-018 (improve_module help note))` | **Prior Audit Ref:** None
- **Locations:** [area/help.are:1](file:///d:/SWRIPMUD/area/help.are#L1), [system/commands.dat:1909](file:///d:/SWRIPMUD/system/commands.dat#L1909)
- **Symbols:** `do_land`, `do_launch`, `do_olcset`, `do_cfedit`, `do_trivia`
- **Observed Behavior:** command_skill_help_matrix.json (141) plus live probe of "'" (runtime_stub_probe_results.json) confirms 142 of 534 registered commands in system/commands.dat lack matching keywords in area/help.are, including player space/cargo/transit commands (land, launch, lightspeed, leaveship, openhatch, closehatch, radar, recharge, shields, drive, loadcargo, unloadcargo, checkcargo, transfercargo, findserin, capture, chaff, fire, improve_module), player utilities, and staff/OLC commands.
- **Why Unfinished:** Commands added in SWRIP and recent refactors (OLC, craft, MCCP, trivia, ship management) were never documented in area/help.are.
- **Fix Spec:** Add concise Syntax/Description/See-Also help entries in area/help.are for all 142 undocumented commands (excluding any retired commands removed by code cleanup, and grouping aliases like "'" under SAY).

### STUB-190: Add help.are topics for 57 live skills, spells, and tongues missing documentation
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Scanner`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S09-036` | **Prior Audit Ref:** None
- **Locations:** [area/help.are:1](file:///d:/SWRIPMUD/area/help.are#L1), [system/skills.dat:69](file:///d:/SWRIPMUD/system/skills.dat#L69)
- **Symbols:** `aqua breath`, `force blast wrath`, `lightsaber crafting`
- **Observed Behavior:** command_skill_help_matrix.json reports 57 entries in system/skills.dat lack help topics in area/help.are: 2 spells (aqua breath, force blast wrath), 28 skills (cutdoor, fourth attack, gemcutting, lightsaber crafting, 12 make* entries, repair_module, scribe, slicing, study, stun, bite, claw, sting, tail, brew), 3 weapon types (bludgeons, flexible arms, talonous arms), and 24 tongues/languages.
- **Why Unfinished:** Skill/tongue additions in skills.dat were not paired with matching help.are entries.
- **Fix Spec:** Author help entries in area/help.are for active spells/skills/weapons/tongues (and remove or cross-reference retired legacy make* skills under CRAFT).

### STUB-191: Fix 44 stale help topics and outdated OLC/CRAFT/BUILD references in area/help.are
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Scanner`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S09-037 (merged: S08-020 (partial))` | **Prior Audit Ref:** None
- **Locations:** [area/help.are:1650](file:///d:/SWRIPMUD/area/help.are#L1650), [area/help.are:1694](file:///d:/SWRIPMUD/area/help.are#L1694), [area/help.are:3093](file:///d:/SWRIPMUD/area/help.are#L3093), [area/help.are:9659](file:///d:/SWRIPMUD/area/help.are#L9659)
- **Symbols:** `BUILD`, `BUILD2`, `CRAFT`, `ROOMFLAGS`, `DEITIES`
- **Observed Behavior:** 44 help.are topics reference retired/nonexistent commands or skills (DEITIES, CMENU/MMENU/OMENU/RMENU, MAKELIGHTSABER, MAKECONTAINER, MAKECOUNCIL, MAKEREPAIR/REPAIRSET/REPAIRSHOPS/REPAIRSTAT, PARDON, QPSET, VOTING, WAR, MUSE, THINK, COINDUCT/COOUTCAST, SETCOUNCIL, SHOW_MODULE vs live show_modules, ADJUSTTRACTOR vs live adjusttractorbeam, USEPROG). Additionally, BUILD (:1650-1653) lists empty BUILD7/8/9 placeholders, BUILD2 (:1694) cites 'rwalk', CRAFT (:3093) references missing 'CRAFT OLC', ROOMFLAGS (:9659) prints legacy bitvectors instead of BitSet flag names, and GMCP/MCCP/MSSP have zero help entries. (Subsumes S08-020 SHOW_MODULE -> show_modules help drift.)
- **Why Unfinished:** help.are retains legacy SMAUG/SWReality topics and partial OLC/Craft help edits.
- **Fix Spec:** Remove topics for permanently retired commands (DEITIES, *MENU, REPAIR*, PARDON, QPSET, VOTING, WAR, MUSE, THINK, MAKECOUNCIL, COINDUCT/COOUTCAST, SETCOUNCIL), update BUILD/OLC/CRAFT/ROOMFLAGS/ADJUSTTRACTOR/SHOW_MODULE to match live syntax, and add GMCP/MCCP/MSSP/CFEDIT help topics.

### STUB-192: area/help.are OLC syntax drift (olc <mob> vs olc m, typo) and missing help topics for cfedit, cfcreate, olcset, olcshow
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Scanner`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S4-026` | **Prior Audit Ref:** None
- **Locations:** [area/help.are:1755](file:///d:/SWRIPMUD/area/help.are#L1755), [src/olc.c:1703](file:///d:/SWRIPMUD/src/olc.c#L1703), [src/olc2.c:9001](file:///d:/SWRIPMUD/src/olc2.c#L9001)
- **Symbols:** `do_cfedit`, `do_cfcreate`, `do_olcset`, `do_olcshow`, `do_olc`
- **Observed Behavior:** command_skill_help_matrix.json shows cfedit, cfcreate, olcset, and olcshow have no help.are entries. HELP BUILD2/BUILD4 (area/help.are:1729, 1755) prints 'OLC roomPuts you...' typo and instructs 'olc <mob>' (which olc.c:1714 rejects without 'm'/'mobile'), while HELP OLC (8218) implies broader entity coverage than the 5 implemented OLC2 modes.
- **Why Unfinished:** OLC2 commands added later (cfedit, cfcreate, olcset, olcshow) were never given help entries and older BUILD help pages predate the olc subcommand prefix.
- **Fix Spec:** Add help entries in area/help.are for CFEDIT, CFCREATE, OLCSET, and OLCSHOW; fix BUILD3/BUILD4 ('olc r(oom) Puts you...', 'olc m(obile) <mob>'); update HELP BUILD2/OLC to accurately list the 5 OLC2 modes vs legacy area/reset/prog commands.

### STUB-193: Author missing area/help.are entries for 27 live Shard 07 commands
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Scanner`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S07-019` | **Prior Audit Ref:** None
- **Locations:** [src/clans.c:2497](file:///d:/SWRIPMUD/src/clans.c#L2497), [src/krearena.c:298](file:///d:/SWRIPMUD/src/krearena.c#L298), [src/bounty.c:531](file:///d:/SWRIPMUD/src/bounty.c#L531), [src/act_obj.c:2609](file:///d:/SWRIPMUD/src/act_obj.c#L2609), [src/misc.c:540](file:///d:/SWRIPMUD/src/misc.c#L540), [src/act_info.c:1490](file:///d:/SWRIPMUD/src/act_info.c#L1490)
- **Symbols:** `do_enlist`, `do_resign`, `do_empower`, `do_addsalary`, `do_demote`, `do_clan_donate`, `do_clanfunds`, `do_capture`, `do_planets`, `do_members`, `do_makeplanet`, `do_setplanet`, `do_showplanet`, `do_chaos`, `do_marena`, `do_mchallenge`, `do_rembounty`, `do_brandish`, `do_zap`, `do_mpcourier`, `do_setblaster`, `do_light`, `do_tamp`, `do_smoke`, `do_recite`, `do_lookmap`, `do_nohelps`
- **Observed Behavior:** command_skill_help_matrix.json identifies 27 additional live commands defined in Shard 07 files and registered in system/commands.dat that return "No help found" in area/help.are (enlist, resign, empower, addsalary, demote, donate, clanfunds, capture, planets, members, makeplanet, setplanet, showplanet, chaos, marena, mchallenge, rembounty, brandish, zap, mpcourier, setblaster, light, tamp, smoke, recite, lookmap, nohelps).
- **Why Unfinished:** Commands were added or restored in code and commands.dat without adding help topics to area/help.are.
- **Fix Spec:** Add concise area/help.are entries matching each command's system/commands.dat trust level for all 27 commands and verify via "nohelps commands".

### STUB-194: Align AQUEST/QUEST and shop/repair help references with live code
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Scanner`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S07-020` | **Prior Audit Ref:** `AUD-305`
- **Locations:** [src/misc.c:4283](file:///d:/SWRIPMUD/src/misc.c#L4283), [src/shops.c:1328](file:///d:/SWRIPMUD/src/shops.c#L1328)
- **Symbols:** `do_aquest`, `do_makeshop`
- **Observed Behavior:** do_aquest directs users to "HELP QUEST" (src/misc.c:4283) where questmaster help is buried under the QUEST channel entry and AQUEST only redirects there; area/help.are still contains depreciated REPAIRSET/REPAIRSHOPS entries and medieval SMAUG item lists in SHOPVALUES after shops/repairs were unified in src/shops.c.
- **Why Unfinished:** Help text was not updated alongside AUD-305 shop unification and aquest changes.
- **Fix Spec:** Document aquest subcommands directly under AQUEST in area/help.are (and update src/misc.c:4283 to say HELP AQUEST); remove depreciated REPAIRSET/REPAIRSHOPS entries and update SHOPVALUES in area/help.are to match shop_types (buy/fix/recharge) and active Star Wars item types.

### STUB-195: Clean up 41 empty-body and 4 explicit unfinished help topics in area/help.are
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Scanner`
- **Action:** `Remove` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-038` | **Prior Audit Ref:** None
- **Locations:** [area/help.are:279](file:///d:/SWRIPMUD/area/help.are#L279), [area/help.are:492](file:///d:/SWRIPMUD/area/help.are#L492), [area/help.are:1163](file:///d:/SWRIPMUD/area/help.are#L1163), [area/help.are:3405](file:///d:/SWRIPMUD/area/help.are#L3405)
- **Symbols:** `ACTFLAGS`, `ATTACKS`, `DEFENSES`, `ASTAT`
- **Observed Behavior:** command_skill_help_matrix.json flags 45 placeholder topics in area/help.are: 41 have completely empty bodies (e.g. 'JEDI MASTER':279, '104.REMOVE':418, AMOT:936, 'APPOINT PROMOTE':988, COMBAT_CLASS:2608, CORPSES:2945, 'HSET HEDIT':5492, NEW_BUILDING_RULES:7850, OFFICER:8125, REDIT_FLAGS:9244, 'SAVE *':10023-10035, TRACTORBEAM:11265), while ACTFLAGS:499-504, ATTACKS:1171, DEFENSES:3411, and ASTAT:1118 contain '(not implemented)' or 'under construction' notes.
- **Why Unfinished:** Draft immortal help placeholders and unpopulated topic headers were saved into area/help.are.
- **Fix Spec:** Delete accidental draft/personal headers (SAVE *, IMMD1, ROBERT LEVEL 1, KEYWORD DELETE, MASTRO, '104.REMOVE', 'HELP PILOT'), populate active topic bodies (CORPSES, TRACTORBEAM, OFFICER, HSET/HEDIT, REDIT_FLAGS, COMBAT_CLASS), and reconcile '(not implemented)' notes in ACTFLAGS/ATTACKS/DEFENSES against live code.

### STUB-196: do_nohelps fixed-width columns concatenate long command, skill, and area names
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Runtime`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `V2-004` | **Prior Audit Ref:** None
- **Locations:** [src/act_info.c:4804](file:///d:/SWRIPMUD/src/act_info.c#L4804)
- **Symbols:** `do_nohelps`
- **Observed Behavior:** Live `nohelps` output (src/act_info.c:4804, 4825, 4845) formats with `%-15s`, `%-20s`, and `%-35s` without a trailing separator space, merging adjacent entries (`adjusttractorbeamallclantalk`, `maketemplateshipmurde`, `lightsaber crafting makearmor`, `Coruscant - More of Government CityCoruscant - The City Streets`) and including `sn = 0` (`reserved`), causing `runtime_stub_probe.py` to report 137 commands vs 142 actually emitted.
- **Why Unfinished:** Column format widths in do_nohelps are narrower than or equal to real command/skill/area names.
- **Fix Spec:** Widen or space-separate the columns in do_nohelps (src/act_info.c:4804, 4825, 4845; e.g. `%-18s `, `%-22s `, `%-38s `) and skip `reserved` at sn == 0; also update `runtime_stub_probe.py` DEFAULT_PROMPT_RE handling to strip `Force:0/0  Align:0`.

### STUB-197: Update or archive stale Merc 2.1 / SMAUG 1.0 docs across doc/*
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S09-041` | **Prior Audit Ref:** None
- **Locations:** [doc/class.txt:80](file:///d:/SWRIPMUD/doc/class.txt#L80), [doc/olc.txt:10](file:///d:/SWRIPMUD/doc/olc.txt#L10), [doc/command.txt:47](file:///d:/SWRIPMUD/doc/command.txt#L47), [doc/area.txt:160](file:///d:/SWRIPMUD/doc/area.txt#L160), [doc/act.txt:13](file:///d:/SWRIPMUD/doc/act.txt#L13), [doc/player.txt:8](file:///d:/SWRIPMUD/doc/player.txt#L8)
- **Symbols:** `class_table`, `build.c`, `commands.dat`, `send_to_char`
- **Observed Behavior:** While doc/swripwin.txt and doc/mudprogs/{INSTALL,DOC,TRIGGER.txt} were updated for SWRIPMUD, the remaining doc/*.txt files describe stock Merc 2.1 / SMAUG 1.0 (1993-1997): doc/class.txt lists 4 Merc classes and immortal levels 51-60; doc/olc.txt describes level 53/54 build.c and omits olc2.c/cfedit; doc/command.txt omits CommandGroupEx and olc; doc/area.txt omits 'Z' mobs, BitSet SaveflagsEx/AffectEx, Star Wars ITEM_* types, and #REPAIRS retirement; doc/act.txt cites old C char* signatures; doc/player.txt claims player/a..z directories exist on disk; doc/hacker.txt/security.txt/skill.txt/smaug.txt/smaugspells.txt/vnum.txt/readme.txt/contrib.txt/drool.txt and historical doc/mudprogs/* are unadapted upstream docs.
- **Why Unfinished:** Wave 4 updated only swripwin.txt and the top sections of doc/mudprogs/{INSTALL,DOC,TRIGGER.txt}, leaving the rest of doc/* drifted from SWRIPMUD.
- **Fix Spec:** Update core developer/builder manuals (area.txt, olc.txt, command.txt, skill.txt, class.txt, act.txt, player.txt, vnum.txt, security.txt) to match SWRIPMUD C++/BitSet/OLC2/craft reality, and move or banner-tag pure upstream historical docs (drool.txt, contrib.txt, hacker.txt, readme.txt, smaug.txt, mudprogs/{CHANGES,Example.are,FOO,Beggar.prg}) as historical archive.

### STUB-198: Clean stale 2000-2001 runtime files in system/* and legacy Darrik pfile fields
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S09-039` | **Prior Audit Ref:** None
- **Locations:** [system/sysdata.dat:25](file:///d:/SWRIPMUD/system/sysdata.dat#L25), [system/log.txt:1](file:///d:/SWRIPMUD/system/log.txt#L1), [system/mudtitle.ans:1](file:///d:/SWRIPMUD/system/mudtitle.ans#L1), [player/d/Darrik:24](file:///d:/SWRIPMUD/player/d/Darrik#L24)
- **Symbols:** `sysdata`, `Darrik`
- **Observed Behavior:** system/sysdata.dat:25 sets Guildadvisor to 'Laagos~' (no player/god exists), :10-11 retains retired Muse/Think levels, and :3 retains year-2000 Highplayertime; system/log.txt (40 lines), system/usage.txt (2 lines), and system/halloffame.lst (1 line) hold stale 2001 logs; system/mudtitle.{ans,asc,rip} are identical 28-byte plain text lines; player/d/Darrik has duplicate 'Clones 0' (:24,:27) and legacy DES crypt(3) password (:41).
- **Why Unfinished:** Legacy 2000-2001 production snapshot files were checked into git without sanitization or refresh.
- **Fix Spec:** Reset system/log.txt, system/usage.txt, and system/halloffame.lst to empty/header-only baselines; clear/update sysdata.dat Guildadvisor and retired Muse/Think fields; populate mudtitle.{ans,asc,rip} or unify greeting; dedupe Clones in player/d/Darrik and rotate legacy DES password on next save.

### STUB-199: Update README.md for retired wilderness, OLC cfedit, and WSL build/test workflow
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S09-040` | **Prior Audit Ref:** None
- **Locations:** [README.md:9](file:///d:/SWRIPMUD/README.md#L9), [README.md:24](file:///d:/SWRIPMUD/README.md#L24)
- **Symbols:** `OLC`, `wilderness`, `newspace`
- **Observed Behavior:** README.md:24 claims 'Working on reimplementing newspace and creating wilderness' although wilderness pointers were removed post-Wave 4 (AUD-102); line 9 omits cfedit/cfcreate from OLC status; README.md also omits the WSL build command ('make -C src') and tests/e2e/ test harness.
- **Why Unfinished:** README.md has not been updated since before Waves 0-4 and post-Wave 4 remediation.
- **Fix Spec:** Update README.md to document current OLC coverage (rooms, mobs, objs, shops, craft recipes), retired wilderness status, WSL build steps (referencing doc/swripwin.txt), and E2E/static test execution.

---

## 11. Build, Runtime Probe, Scanners & E2E Tests (53 Findings)

### STUB-200: `tests/persistence/*` recovery suite (bounty fault, home, clan roster, clone save) is unwired from E2E gate and leaks staged `/var/tmp` dirs
- **Class:** `UNWIRED-ORPHAN` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S01-012` | **Prior Audit Ref:** None
- **Locations:** [tests/persistence/home_bounty_support.py:72](file:///d:/SWRIPMUD/tests/persistence/home_bounty_support.py#L72), [tests/persistence/bounty_fault.c:11](file:///d:/SWRIPMUD/tests/persistence/bounty_fault.c#L11), [tests/e2e/run_e2e.py:305](file:///d:/SWRIPMUD/tests/e2e/run_e2e.py#L305)
- **Symbols:** `server`, `stage`, `read_control`, `bounty_recovery_test`, `home_recovery_test`, `clan_roster_test`, `clone_save_test`
- **Observed Behavior:** Four strong persistence recovery scripts exist in `tests/persistence/` (`bounty_recovery_test.py`, `clan_roster_test.py`, `clone_save_test.py`, `home_recovery_test.py`) but are absent from `tests/e2e/run_e2e.py`, `manifest.py`, and `unittest` discovery. `home_bounty_support.py:72` hardcodes `keep_workspaces=True` leaving `/var/tmp` dirs behind, and `bounty_fault.c:11,28,44` hardcodes relative `../system/` & `../player/` paths.
- **Why Unfinished:** Added as manual ad-hoc verification scripts during Wave 4 persistence hardening and never integrated into automated E2E execution.
- **Fix Spec:** Add a `--include-persistence` (or default gate tier/command) entrypoint in `tests/e2e/run_e2e.py` wrapping `clan_roster_test.py`, `clone_save_test.py`, `home_recovery_test.py`, and `bounty_recovery_test.py`, default `keep_workspaces=False` on success in `home_bounty_support.py`, and parameterize `bounty_fault.c` paths cleanly.

### STUB-201: Excluded E2E case T2-F01-02 (F01) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-024` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F01-02`
- **Locations:** [tests/e2e/manifest.py:210](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L210), [tests/e2e/tiers/tier2_f01_09.py:289](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f01_09.py#L289)
- **Symbols:** `EXCLUDED_CASES`, `T2-F01-02`
- **Observed Behavior:** Excluded security-sensitive F01 allocator/cleanup disconnect stress case; leaves post-Wave-4 LSan/ASan descriptor/string teardown regressions untested.
- **Why Unfinished:** Deferred during baseline audit while ASan/LSan descriptor leaks were still open.
- **Fix Spec:** Restore T2-F01-02 in tier2_f01_09.py with fresh_server=True: open concurrent half-authenticated descriptors with partial nanny/pager buffers, abruptly RST sockets mid-output, and assert 0 ASan/LSan errors and clean shutdown.

### STUB-202: Excluded E2E case T2-F01-04 (F01) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-025` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F01-04`
- **Locations:** [tests/e2e/manifest.py:211](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L211), [tests/e2e/tiers/tier2_f01_09.py:324](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f01_09.py#L324)
- **Symbols:** `EXCLUDED_CASES`, `T2-F01-04`
- **Observed Behavior:** Excluded security-sensitive F01 runtime allocator boundary case (only static allocator check remains).
- **Why Unfinished:** Deferred prior to allocator hardening; never re-adopted after REMEDIATION_LEDGER Wave 4 completion.
- **Fix Spec:** Restore T2-F01-04 in tier2_f01_09.py with fresh_server=True exercising oversized MAX_STRING_LENGTH / string-hash / MUDProg-copy allocations and verifying clean bounds rejection without heap-buffer-overflow.

### STUB-203: Excluded E2E case T2-F04-03 (F04) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-026` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F04-03`
- **Locations:** [tests/e2e/manifest.py:212](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L212), [tests/e2e/tiers/tier2_f01_09.py:1049](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f01_09.py#L1049)
- **Symbols:** `EXCLUDED_CASES`, `T2-F04-03`
- **Observed Behavior:** Excluded security-sensitive F04 socket/nanny boundary test (0 boundary coverage beyond ordinary disconnect).
- **Why Unfinished:** Deferred before nanny/socket input sanitization fixes; omitted after Wave 4 closure.
- **Fix Spec:** Restore T2-F04-03 in tier2_f01_09.py with fresh_server=True sending oversized/non-ASCII login names, NUL bytes, and malformed character-creation inputs through nanny() and asserting safe rejection and clean ASan/UBSan exit.

### STUB-204: Excluded E2E case T2-F04-04 (F04) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-027` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F04-04`
- **Locations:** [tests/e2e/manifest.py:213](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L213), [tests/e2e/tiers/tier2_f01_09.py:1049](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f01_09.py#L1049)
- **Symbols:** `EXCLUDED_CASES`, `T2-F04-04`
- **Observed Behavior:** Excluded security-sensitive F04 authentication/throttle/descriptor boundary case.
- **Why Unfinished:** Deferred during Wave 1/4 auth remediation and never moved back to EXPECTED_CASES.
- **Fix Spec:** Restore T2-F04-04 in tier2_f01_09.py with fresh_server=True testing rapid repeated wrong-password attempts, duplicate simultaneous logins on the same account, and descriptor cleanup under ASan.

### STUB-205: Excluded E2E case T2-F04-05 (F04) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-028` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F04-05`
- **Locations:** [tests/e2e/manifest.py:214](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L214), [tests/e2e/tiers/tier2_f01_09.py:1049](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f01_09.py#L1049)
- **Symbols:** `EXCLUDED_CASES`, `T2-F04-05`
- **Observed Behavior:** Excluded security-sensitive F04 raw input / connection-drop / ident boundary case.
- **Why Unfinished:** Deferred pending socket read_from_descriptor hardening; remains unverified at runtime.
- **Fix Spec:** Restore T2-F04-05 in tier2_f01_09.py with fresh_server=True flooding oversized single-line bursts (>MAX_INPUT_LENGTH) and mid-frame EOF disconnects during MOTD/nanny, verifying safe truncation and zero ASan/UBSan faults.

### STUB-206: Excluded E2E case T2-F05-01 (F05) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-029` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F05-01`
- **Locations:** [tests/e2e/manifest.py:215](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L215), [tests/e2e/tiers/tier2_f01_09.py:1088](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f01_09.py#L1088)
- **Symbols:** `EXCLUDED_CASES`, `T2-F05-01`
- **Observed Behavior:** Excluded security-sensitive F05 Telnet FSM fuzz/boundary case; ordinary negotiation tests do not probe malformed IAC/SB states.
- **Why Unfinished:** Deferred due to unfixed Telnet subnegotiation FSM bugs now marked fixed in REMEDIATION_LEDGER.
- **Fix Spec:** Restore T2-F05-01 in tier2_f01_09.py with fresh_server=True sending truncated IAC sequences, unterminated SB payloads, oversized NAWS/TTYPE suboptions, and doubled IAC 0xFF escapes, verifying clean state recovery.

### STUB-207: Excluded E2E case T2-F06-03 (F06) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-030` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F06-03`
- **Locations:** [tests/e2e/manifest.py:216](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L216), [tests/e2e/tiers/tier2_f01_09.py:1313](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f01_09.py#L1313)
- **Symbols:** `EXCLUDED_CASES`, `T2-F06-03`
- **Observed Behavior:** tier2_f01_09.py:1313 notes T2-F06-03 triggered ASan SEGV / TelnetState UBSan hang on the unfixed binary and remains excluded despite Wave 4 fix.
- **Why Unfinished:** Commented out at baseline because shared_server crashed before F06 TelnetState fixes landed.
- **Fix Spec:** Restore T2-F06-03 in tier2_f01_09.py with fresh_server=True (matching line 1314 note) exercising malformed/oversized GMCP IAC SB GMCP frames and Core.Supports edge payloads under ASan/UBSan.

### STUB-208: Excluded E2E case T2-F06-04 (F06) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-031` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F06-04`
- **Locations:** [tests/e2e/manifest.py:217](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L217), [tests/e2e/tiers/tier2_f01_09.py:1313](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f01_09.py#L1313)
- **Symbols:** `EXCLUDED_CASES`, `T2-F06-04`
- **Observed Behavior:** tier2_f01_09.py:1313 notes T2-F06-04 also crashed/hung the unfixed binary on GMCP Telnet/JSON boundary inputs.
- **Why Unfinished:** Left excluded after F06 GMCP fixes were verified; ordinary GMCP negotiation remains without adversarial regression gate.
- **Fix Spec:** Restore T2-F06-04 in tier2_f01_09.py with fresh_server=True sending non-UTF8, control-byte, and special-character GMCP payloads (bamfin/title/JSON escaping edge cases) and asserting valid RFC-8259 JSON emission.

### STUB-209: Excluded E2E case T2-F12-01 (F12) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-034` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F12-01`
- **Locations:** [tests/e2e/manifest.py:220](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L220), [tests/e2e/tiers/tier2_f10_18.py:526](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L526)
- **Symbols:** `EXCLUDED_CASES`, `T2-F12-01`
- **Observed Behavior:** Excluded security-sensitive F12 crafting input/ingredient validation boundary test.
- **Why Unfinished:** Deferred prior to Wave 2/4 crafting UAF and index fixes.
- **Fix Spec:** Restore T2-F12-01 in tier2_f10_18.py with fresh_server=True probing stacked container/consumed ingredient UAF, negative counts, and mid-craft ingredient drop/extraction exploit attempts.

### STUB-210: Excluded E2E case T2-F14-01 (F14) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-036` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F14-01`
- **Locations:** [tests/e2e/manifest.py:222](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L222), [tests/e2e/tiers/tier2_f10_18.py:804](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L804)
- **Symbols:** `EXCLUDED_CASES`, `T2-F14-01`
- **Observed Behavior:** Excluded security-sensitive F14 MUDProg depth/recursion/script boundary test.
- **Why Unfinished:** Deferred before mud_prog.c recursion-depth and if-stack fixes.
- **Fix Spec:** Restore T2-F14-01 in tier2_f10_18.py with fresh_server=True testing deeply nested MUDProg calls (mpforce/mptransfer self-trigger loops) and verifying bounded recursion without stack overflow.

### STUB-211: Excluded E2E case T2-F14-03 (F14) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-037` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F14-03`
- **Locations:** [tests/e2e/manifest.py:223](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L223), [tests/e2e/tiers/tier2_f10_18.py:804](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L804)
- **Symbols:** `EXCLUDED_CASES`, `T2-F14-03`
- **Observed Behavior:** Excluded security-sensitive F14 admin privilege / force boundary test.
- **Why Unfinished:** Deferred before trust/force validation hardening.
- **Fix Spec:** Restore T2-F14-03 in tier2_f10_18.py verifying lower-trust immortals cannot force higher-trust admins, execute restricted wizcmds via alias/MUDProg, or bypass CommandGroupEx.

### STUB-212: Excluded E2E case T2-F14-04 (F14) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-038` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F14-04`
- **Locations:** [tests/e2e/manifest.py:224](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L224), [tests/e2e/tiers/tier2_f10_18.py:804](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L804)
- **Symbols:** `EXCLUDED_CASES`, `T2-F14-04`
- **Observed Behavior:** Excluded security-sensitive F14 file/path traversal / log injection test (savearea/load/notes/grub).
- **Why Unfinished:** Deferred prior to path-traversal sanitization in OLC/admin commands.
- **Fix Spec:** Restore T2-F14-04 in tier2_f10_18.py attempting `../` path traversal across area/board/clan/ship filename arguments and asserting immediate rejection with 0 out-of-tree writes.

### STUB-213: Excluded E2E case T2-F15-06 (F15) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-041` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F15-06`
- **Locations:** [tests/e2e/manifest.py:227](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L227), [tests/e2e/tiers/tier2_f10_18.py:961](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L961)
- **Symbols:** `EXCLUDED_CASES`, `T2-F15-06`
- **Observed Behavior:** Excluded security-sensitive F15 economy/clan/vendor negative-bounds or privilege exploit case.
- **Why Unfinished:** Deferred during Wave 2/4 economy/clan remediation and omitted from EXPECTED_CASES.
- **Fix Spec:** Restore T2-F15-06 in tier2_f10_18.py testing vendor negative quantity/price exploits, clan fund underflow, and non-leader clan management rejections.

### STUB-214: Excluded E2E case T2-F16-02 (F16) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-043` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F16-02`
- **Locations:** [tests/e2e/manifest.py:229](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L229), [tests/e2e/tiers/tier2_f10_18.py:1006](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L1006)
- **Symbols:** `EXCLUDED_CASES`, `T2-F16-02`
- **Observed Behavior:** Excluded security-sensitive F16 alias recursion/expansion/overflow boundary case.
- **Why Unfinished:** Deferred before alias.c recursion and MAX_INPUT_LENGTH fixes; ordinary alias test does not cover recursive loops.
- **Fix Spec:** Restore T2-F16-02 in tier2_f10_18.py with fresh_server=True defining mutually recursive aliases (`a -> b`, `b -> a`), oversized `$*` parameter expansion, and verifying bounded termination without crash.

### STUB-215: Excluded E2E case T2-F17-02 (F17) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-046` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F17-02`
- **Locations:** [tests/e2e/manifest.py:232](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L232), [tests/e2e/tiers/tier2_f10_18.py:1095](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L1095)
- **Symbols:** `EXCLUDED_CASES`, `T2-F17-02`
- **Observed Behavior:** Excluded security-sensitive F17 cargo negative quantity / price underflow / capacity boundary case.
- **Why Unfinished:** Deferred before space cargo/credit overflow fixes.
- **Fix Spec:** Restore T2-F17-02 in tier2_f10_18.py testing negative/zero cargo loads, exceeding ship cargo hold capacity, and non-docked/non-pilot cargo manipulation.

### STUB-216: Excluded E2E case T3-13 (F13,F14) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S01-049` | **Prior Audit Ref:** `EXCLUDED_CASES:T3-13`
- **Locations:** [tests/e2e/manifest.py:235](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L235), [tests/e2e/tiers/tier3_pairwise.py:1270](file:///d:/SWRIPMUD/tests/e2e/tiers/tier3_pairwise.py#L1270)
- **Symbols:** `EXCLUDED_CASES`, `T3-13`
- **Observed Behavior:** Excluded security-sensitive T3 cross-feature MUDProg + room/world reset/tick interaction case.
- **Why Unfinished:** Deferred pending F13/F14 reset + MUDProg entity-extraction safety fixes.
- **Fix Spec:** Restore T3-13 in tier3_pairwise.py with fresh_server=True triggering `mp_chaos` / room resets / combat death while MUDProgs execute on mobs/objects extracted mid-tick, asserting 0 ASan UAF.

### STUB-217: Excluded E2E case T4-09 (F01..F17) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S01-050` | **Prior Audit Ref:** `EXCLUDED_CASES:T4-09`
- **Locations:** [tests/e2e/manifest.py:236](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L236), [tests/e2e/tiers/tier4_workloads.py:1319](file:///d:/SWRIPMUD/tests/e2e/tiers/tier4_workloads.py#L1319)
- **Symbols:** `EXCLUDED_CASES`, `T4-09`
- **Observed Behavior:** Excluded security-sensitive full multi-subsystem adversarial workload (F01,F03,F04,F05,F06,F14).
- **Why Unfinished:** Deferred during baseline security remediation; full combined adversarial stress scenario remains un-restored.
- **Fix Spec:** Restore T4-09 in tier4_workloads.py with fresh_server=True running concurrent Telnet/GMCP/MCCP fuzz clients alongside MUDProg/combat/shutdown cycles under ASan/UBSan/LSan and asserting zero errors or leaks.

### STUB-218: E2E world and courier tests bypass 8 disconnected active areas via immortal transfer/goto
- **Class:** `TEST-GAP` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `V2-003` | **Prior Audit Ref:** None
- **Locations:** [tests/e2e/harlef_courier.py:76](file:///d:/SWRIPMUD/tests/e2e/harlef_courier.py#L76), [tests/e2e/tiers/tier1_f10_18.py:2066](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f10_18.py#L2066), [area/darkhand:738](file:///d:/SWRIPMUD/area/darkhand#L738)
- **Symbols:** `verify_delivery`, `HARLEF_ROOM`, `test_t1_f17_06`
- **Observed Behavior:** Shard 09 (S09-029) established via BFS that 8 active areas (monument.plaza, darkhand, hoth.are, dagobah+jediroom.are, mc90, questmaze.are, xfscolony.are, and hunters.guild) have zero mortal entry paths from the active planet/space/street graph. Yet tests/e2e/harlef_courier.py:20,76 passes the Wave-4-approved Harlef courier quest by calling `transfer(guide, player, PLAYER, 699)` directly into darkhand, masking complete mortal unreachability.
- **Why Unfinished:** E2E tests rely on staff `goto`/`transfer` instead of validating mortal world-graph connectivity across active areas.
- **Fix Spec:** Add a world-graph reachability gate (either in static_scanners.py or an E2E navigation test) asserting every active non-builder area (starting with darkhand #613/#699 and xfscolony #1800/#1900) is reachable from Academy/Coruscant start rooms via exits, shuttles, or spacecraft without `goto`/`transfer` once S09-029 and S08-001/S08-002 wire the routes.

### STUB-219: `src/Makefile` tolerates 222 compiler warnings (incl. `act_move.c` misleading-indentation) and lacks a `test` target
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Runtime`
- **Action:** `Wire` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-009` | **Prior Audit Ref:** None
- **Locations:** [src/Makefile:5](file:///d:/SWRIPMUD/src/Makefile#L5), [src/act_move.c:1184](file:///d:/SWRIPMUD/src/act_move.c#L1184)
- **Symbols:** `C_FLAGS`, `all`
- **Observed Behavior:** Out-of-tree GCC 15.2 ASan/UBSan build succeeded cleanly (0 errors, 45 C files), emitting 222 warnings (221 `-Wunused-parameter` + 1 `-Wmisleading-indentation` in `act_move.c:1184:5`), and `src/Makefile` has no `test` target.
- **Why Unfinished:** `C_FLAGS` omits `-Werror` and `-Wno-unused-parameter`, allowing real bugs like misleading-indentation to compile silently; E2E/persistence runners are disconnected from `make`.
- **Fix Spec:** Fix `act_move.c:1184` indentation, add `-Werror -Wno-unused-parameter` to `C_FLAGS` at `src/Makefile:5`, and add a `.PHONY: test` target running `python3 -B ../tests/e2e/run_e2e.py --mode gate` (or unit gate).

### STUB-220: Excluded E2E case T1-F04-03 (F04) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-021` | **Prior Audit Ref:** `EXCLUDED_CASES:T1-F04-03`
- **Locations:** [tests/e2e/manifest.py:207](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L207), [tests/e2e/tiers/tier1_f01_09.py:954](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f01_09.py#L954)
- **Symbols:** `EXCLUDED_CASES`, `T1-F04-03`
- **Observed Behavior:** manifest.py excludes T1-F04-03 because synthetic legacy DES coverage was moved to T1-F04-02, yet 230-case docs still count it.
- **Why Unfinished:** Originally tied to a retired checked-in player account removed before open-source release.
- **Fix Spec:** Remove T1-F04-03 from manifest.py EXCLUDED_CASES, update TEST_READY.md F04 totals, and ensure T1-F04-02 tests multiple DES crypt(3) salts alongside SHA-256 upgrade.

### STUB-221: Excluded E2E case T1-F08-02 (F08) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-022` | **Prior Audit Ref:** `EXCLUDED_CASES:T1-F08-02`
- **Locations:** [tests/e2e/manifest.py:208](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L208), [tests/e2e/tiers/tier1_f01_09.py:1612](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f01_09.py#L1612)
- **Symbols:** `EXCLUDED_CASES`, `T1-F08-02`
- **Observed Behavior:** Excluded because original fixture relied on a checked-in legacy player pfile; Version-1 legacy object persistence lacks dedicated E2E coverage.
- **Why Unfinished:** Synthetic Version-1 #OBJECT pfile generator was never added to tier1_f01_09.py.
- **Fix Spec:** Restore T1-F08-02 in tests/e2e/tiers/tier1_f01_09.py using a synthetic Version-1 pfile fixture (Nest 1 container, legacy Flags/WearFlags lines, Version 1) written via wsl_env before login, assert clean load/save round-trip and move from EXCLUDED_CASES to EXPECTED_CASES.

### STUB-222: Excluded E2E case T2-F11-02 (F11) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-032` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F11-02`
- **Locations:** [tests/e2e/manifest.py:218](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L218), [tests/e2e/tiers/tier2_f10_18.py:421](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L421)
- **Symbols:** `EXCLUDED_CASES`, `T2-F11-02`
- **Observed Behavior:** Excluded security-sensitive F11 OLC bounds/permission boundary test.
- **Why Unfinished:** Deferred before OLC2 pointer/bounds fixes; missing regression guard.
- **Fix Spec:** Restore T2-F11-02 in tier2_f10_18.py testing OLC cross-area/trust-level restrictions, stale target deletion while editing (oedit/medit/redit2), and out-of-range numeric field rejection.

### STUB-223: Excluded E2E case T2-F11-03 (F11) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-033` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F11-03`
- **Locations:** [tests/e2e/manifest.py:219](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L219), [tests/e2e/tiers/tier2_f10_18.py:421](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L421)
- **Symbols:** `EXCLUDED_CASES`, `T2-F11-03`
- **Observed Behavior:** Excluded security-sensitive F11 OLC concurrency / write-buffer boundary test.
- **Why Unfinished:** Deferred alongside OLC remediation; concurrent editor locking and buffer limits lack negative testing.
- **Fix Spec:** Restore T2-F11-03 in tier2_f10_18.py testing two immortals attempting concurrent edits on the same entity/craft recipe plus oversized write-buffer abort cleanup.

### STUB-224: Excluded E2E case T2-F12-04 (F12) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-035` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F12-04`
- **Locations:** [tests/e2e/manifest.py:221](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L221), [tests/e2e/tiers/tier2_f10_18.py:555](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L555)
- **Symbols:** `EXCLUDED_CASES`, `T2-F12-04`
- **Observed Behavior:** Excluded security-sensitive F12 crafting expression/buffer overflow boundary test.
- **Why Unfinished:** Deferred before craft.c template/formula bounds hardening.
- **Fix Spec:** Restore T2-F12-04 in tier2_f10_18.py testing malicious/oversized customname templates, formula division/overflow boundaries, and blocked wearflags in cfedit/craft.

### STUB-225: Excluded E2E case T2-F14-05 (F14) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-039` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F14-05`
- **Locations:** [tests/e2e/manifest.py:225](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L225), [tests/e2e/tiers/tier2_f10_18.py:804](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L804)
- **Symbols:** `EXCLUDED_CASES`, `T2-F14-05`
- **Observed Behavior:** Excluded security-sensitive F14 supermob / mp* command misuse test.
- **Why Unfinished:** Deferred prior to supermob/MUDProg input validation fixes.
- **Fix Spec:** Restore T2-F14-05 in tier2_f10_18.py verifying malformed mp* arguments, missing targets, and player invocation restrictions on MUDProg-only handlers.

### STUB-226: Excluded E2E case T2-F16-01 (F16) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-042` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F16-01`
- **Locations:** [tests/e2e/manifest.py:228](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L228), [tests/e2e/tiers/tier2_f10_18.py:1006](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L1006)
- **Symbols:** `EXCLUDED_CASES`, `T2-F16-01`
- **Observed Behavior:** Excluded security-sensitive F16 communication/board/note boundary exploit case.
- **Why Unfinished:** Deferred prior to Wave 4 comm/board sanitization fixes.
- **Fix Spec:** Restore T2-F16-01 in tier2_f10_18.py testing oversized/garbled comms, board cross-room post authorization, and note header format-specifier injection (`%s`/`%n`).

### STUB-227: Excluded E2E case T2-F16-04 (F16) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-044` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F16-04`
- **Locations:** [tests/e2e/manifest.py:230](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L230), [tests/e2e/tiers/tier2_f10_18.py:1006](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L1006)
- **Symbols:** `EXCLUDED_CASES`, `T2-F16-04`
- **Observed Behavior:** Excluded security-sensitive F16 arena betting overflow/negative/refund boundary case.
- **Why Unfinished:** Deferred prior to krearena.c / bet parsing bounds hardening.
- **Fix Spec:** Restore T2-F16-04 in tier2_f10_18.py testing negative/zero/int-overflow bets, betting on self/non-combatants, and disconnect/draw pot refund integrity.

### STUB-228: Excluded E2E case T2-F16-05 (F16) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-045` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F16-05`
- **Locations:** [tests/e2e/manifest.py:231](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L231), [tests/e2e/tiers/tier2_f10_18.py:1006](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L1006)
- **Symbols:** `EXCLUDED_CASES`, `T2-F16-05`
- **Observed Behavior:** Excluded security-sensitive F16 trivia answer/reward/permission boundary case.
- **Why Unfinished:** Deferred prior to trivia.c bounds and authorization hardening.
- **Fix Spec:** Restore T2-F16-05 in tier2_f10_18.py testing non-immortal `trivia start/end`, negative/excessive trivia rewards, duplicate `tjoin`, and malformed `tanswer` inputs.

### STUB-229: Excluded E2E case T2-F17-06 (F17) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-047` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F17-06`
- **Locations:** [tests/e2e/manifest.py:233](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L233), [tests/e2e/tiers/tier2_f10_18.py:1249](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L1249)
- **Symbols:** `EXCLUDED_CASES`, `T2-F17-06`
- **Observed Behavior:** Excluded security-sensitive F17 ship-restore / repair / clan-ship ownership boundary case.
- **Why Unfinished:** Deferred before space2.c ship restore & hull ownership hardening.
- **Fix Spec:** Restore T2-F17-06 in tier2_f10_18.py testing non-owner/wrong-clan `restoreship`/`buyship`/`sellship` attempts and invalid hull/shield state boundaries.

### STUB-230: Excluded E2E case T2-F18-03 (F18) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-048` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F18-03`
- **Locations:** [tests/e2e/manifest.py:234](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L234), [tests/e2e/tiers/tier2_f10_18.py:1324](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L1324)
- **Symbols:** `EXCLUDED_CASES`, `T2-F18-03`
- **Observed Behavior:** bin/startup detached supervisor daemon lifecycle (flock rejection, startup.pid, log rotation, shutdown.txt cleanup) has no live E2E test; T2-F18-04/05 only check invalid CLI args before fork.
- **Why Unfinished:** Excluded because SwripProcess tracks foreground children rather than detached background supervisor PIDs.
- **Fix Spec:** Restore T2-F18-03 in tier2_f10_18.py staging an isolated temp dir, running `bin/startup <port> <dir>`, polling `log/startup.pid` and `log/current.log` readiness, verifying duplicate `bin/startup` fails via `flock`, and shutting down cleanly via Telnet `shutdown mud now` with ASan/LSan clean.

### STUB-231: `bin/startup` executes ASan/UBSan-instrumented `swrip` without configuring `ASAN_OPTIONS`/`LSAN_OPTIONS`
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-011` | **Prior Audit Ref:** None
- **Locations:** [bin/startup:160](file:///d:/SWRIPMUD/bin/startup#L160)
- **Symbols:** `startup`
- **Observed Behavior:** `src/Makefile:5-6` compiles `-fsanitize=address,undefined` by default, while `bin/startup:160` launches `nohup "$swrdir/bin/swrip" "$port"` with no sanitizer log/abort options.
- **Why Unfinished:** Wave 4 hardened `flock`, PID checks, and backoff in `bin/startup`, without adding sanitizer-aware env defaults for daemonized runs.
- **Fix Spec:** In `bin/startup` before launching `swrip`, export default `ASAN_OPTIONS`/`UBSAN_OPTIONS` (only if unset, e.g. `abort_on_error=0:log_path=$swrdir/log/asan`) when `swrip` is linked against `libasan`.

### STUB-232: `TEST_READY.md` drifts from `manifest.py` (claims 230 active cases vs 200 and mislabels `T1-F15-02`/`T2-F15-04` as Shop Daytime Tests)
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-019` | **Prior Audit Ref:** None
- **Locations:** [TEST_READY.md:24](file:///d:/SWRIPMUD/TEST_READY.md#L24), [TEST_READY.md:61](file:///d:/SWRIPMUD/TEST_READY.md#L61)
- **Symbols:** `Coverage Summary`, `Shop Daytime Tests`
- **Observed Behavior:** `TEST_READY.md:24-30` tables 230 cases (`100+99+22+9`) while `manifest.py` adopts 200 (`97+74+21+8`) and excludes 30 (`EXCLUDED_CASES`). `TEST_READY.md:61` labels `T1-F15-02`/`T2-F15-04` as 'Shop Daytime Tests (`retired for the evening`)', whereas `manifest.py:209,226` describes them as 'Auction outcomes require a deterministic daytime clock fixture'.
- **Why Unfinished:** Documentation was written prior to splitting `EXCLUDED_CASES` out of `EXPECTED_CASES` and conflated auction daytime clock gating with shops.
- **Fix Spec:** Update `TEST_READY.md:24-30,61` to show active vs excluded counts dynamically matching `manifest.py` (and remove stale Shop label on `T1-F15-02`/`T2-F15-04`) as excluded tests are restored in Wave 5.

### STUB-233: All 6 `tests/e2e/tiers/tier*.py` module docstrings state stale pre-exclusion test counts (`230` total) and `tier3_pairwise.py:1` has UTF-8 mojibake
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-020` | **Prior Audit Ref:** None
- **Locations:** [tests/e2e/tiers/tier1_f01_09.py:1](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f01_09.py#L1), [tests/e2e/tiers/tier1_f10_18.py:1](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f10_18.py#L1), [tests/e2e/tiers/tier2_f01_09.py:1](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f01_09.py#L1), [tests/e2e/tiers/tier2_f10_18.py:1](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L1), [tests/e2e/tiers/tier3_pairwise.py:1](file:///d:/SWRIPMUD/tests/e2e/tiers/tier3_pairwise.py#L1), [tests/e2e/tiers/tier4_workloads.py:1](file:///d:/SWRIPMUD/tests/e2e/tiers/tier4_workloads.py#L1)
- **Symbols:** `tier1_f01_09`, `tier1_f10_18`, `tier2_f01_09`, `tier2_f10_18`, `tier3_pairwise`, `tier4_workloads`
- **Observed Behavior:** Module headers claim 45, 55, 45, 54, 22, 9 tests (230 total) vs actual registered counts 43, 54, 37, 37, 21, 8 (200 total), and `tier3_pairwise.py:1` prints `F01Ã¢â‚¬â€œF18`.
- **Why Unfinished:** Docstrings were not updated when 30 cases were moved to `manifest.EXCLUDED_CASES`, and `tier3_pairwise.py` line 1 was double-encoded.
- **Fix Spec:** Sync module docstrings with registered active/restored counts in `manifest.py` and fix UTF-8 encoding (`F01-F18` or clean em-dash) in `tests/e2e/tiers/tier3_pairwise.py:1`.

### STUB-234: `T1-F15-03` masks disabled `aquest request` (`AUD-220`) by manually setting 500 questpoints
- **Class:** `FEATURE-GATE` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Runtime`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S01-005` | **Prior Audit Ref:** `AUD-220`
- **Locations:** [tests/e2e/tiers/tier1_f10_18.py:1365](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f10_18.py#L1365), [src/misc.c:4188](file:///d:/SWRIPMUD/src/misc.c#L4188)
- **Symbols:** `test_t1_f15_03`, `do_aquest`
- **Observed Behavior:** Live probe `aquest request` on `spec_questmaster` returned `"Black cat says in Shyriiwook, 'Quest requests are currently disabled.'\r\n\r\nForce:0/0  Align:0"`. `T1-F15-03` (`tier1_f10_18.py:1364-1380`) calls `mset Immtest questpoints 500`, `aquest list`, and `aquest buy 7`, skipping `aquest request`/`aquest complete`.
- **Why Unfinished:** `AUD-220` automated quest generation (`generate_quest`) was gated off by design; E2E accepted list/buy testing only.
- **Fix Spec:** In coordination with Shard 07 enabling `generate_quest()` / `aquest request`, extend `test_t1_f15_03` (`tier1_f10_18.py:1364-1380`) to assert `aquest request` assigns a valid target mob/room, kill/retrieve completes `aquest complete` and awards questpoints, and `aquest buy` spends them.

### STUB-235: `T1-F17-06` passes trivially on 'Huh?' for `fly`/`bomb`/`upgradeship`/`degradeship` and `T2-F17-01` skips Rebel yard #1900 & transit #226
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `High` | **Verification:** `Confirmed-Runtime`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S01-007` | **Prior Audit Ref:** `AUD-306`
- **Locations:** [tests/e2e/tiers/tier1_f10_18.py:2067](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f10_18.py#L2067), [tests/e2e/tiers/tier2_f10_18.py:1095](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L1095)
- **Symbols:** `test_t1_f17_06`, `test_t2_f17_01`
- **Observed Behavior:** Live probe confirmed `fly`/`bomb`/`upgradeship`/`degradeship` all return `'Huh?'`, `cargo search` returns syntax without executing, `goto 1900; ordership 17 ProbeRebel` returns `'This shipyard cannot deliver a ship while its launch path is unavailable.\r\n\r\nForce:0/0  Align:0'`, and `goto 226` returns `'No such location.'`. `T1-F17-06` (`tier1_f10_18.py:2081`) only asserts `'not implemented yet' not in out.lower()`, so `'Huh?'` passes!
- **Why Unfinished:** `AUD-306`/`AUD-307`/`AUD-178`/`AUD-217` left commands unregistered and Rebel launch path / transit room `#226` / Serin buses absent while negative substring test masks absence.
- **Fix Spec:** Update `test_t1_f17_06` (`tier1_f10_18.py:2066`) to reject `'Huh?'` on active space commands and exercise `cargo search overprice`/`underprice` end-to-end; add Rebel shipyard `#1900` launch-path, `#226` transit, and `buyship`/`sellship`/`clanbuyship`/`clansellship` assertions in `tier1_f10_18.py`/`tier2_f10_18.py` once Shard 08/09 resolve space defects.

### STUB-236: `static_scanners.py` `live_not_implemented_stubs` misses disabled/unavailable/trivial-return and `#if 0` stubs
- **Class:** `TEST-GAP` | **Origin:** `NEW` | **Impact:** `High` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S01-013` | **Prior Audit Ref:** None
- **Locations:** [tests/e2e/static_scanners.py:1995](file:///d:/SWRIPMUD/tests/e2e/static_scanners.py#L1995)
- **Symbols:** `command_skill_wiring_audit`, `live_not_implemented_stubs`
- **Observed Behavior:** `static_scanners.py:1995-2006` only flags functions whose body is empty `{}` or matches literal `"Not implemented yet!"`.
- **Why Unfinished:** Written specifically for `AUD-306` phrasing; misses `'currently disabled'`, `'currently unavailable'`, `'We didn't create that yet...'`, single-return no-ops (`return;`/`return FALSE;`), `#if 0` blocks, and unhandled switch enums.
- **Fix Spec:** Expand `live_not_implemented_stubs` in `tests/e2e/static_scanners.py:1995` to flag `'currently disabled'`, `'currently unavailable'`, `'under construction'`, `'didn't create that yet'`, trivial single-statement stubs in registered `do_*`/`spell_*` targets, and integrate Phase 0 `stub_audit_scanner.py` checks.

### STUB-237: Silent-noop registered commands detected at runtime and ignored by static scanners
- **Class:** `EMPTY-NOOP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Runtime`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-001` | **Prior Audit Ref:** None
- **Locations:** [tests/e2e/static_scanners.py:1995](file:///d:/SWRIPMUD/tests/e2e/static_scanners.py#L1995), [tests/e2e/telnet_client.py:46](file:///d:/SWRIPMUD/tests/e2e/telnet_client.py#L46), [src/act_comm.c:1037](file:///d:/SWRIPMUD/src/act_comm.c#L1037), [src/mud_comm.c:1124](file:///d:/SWRIPMUD/src/mud_comm.c#L1124)
- **Symbols:** `_probe_commands_sweep`, `live_not_implemented_stubs`, `do_music`, `do_quest`, `do_newbieasst`, `do_mp_slay`
- **Observed Behavior:** Live probe observed mortal silent_noops=['mpslay', 'music', 'newbieasst', 'quest'] and Immtest hit the same 4 silent C++ paths (immortal silent_noops=[] was masked by 'Force:0/0  Align:0' prompt residue in telnet_client.py:46-49). static_scanners.py:1995-2006 only flags empty braces {} or 'Not implemented yet!'.
- **Why Unfinished:** Handlers return early or skip empty `channel_table[]`/player guards silently without emitting user feedback, and static/E2E suites lack a silent-noop assertion.
- **Fix Spec:** Extend `tests/e2e/static_scanners.py` `live_not_implemented_stubs` and add an E2E command-sweep test verifying registered non-MUDProg commands do not return silent empty responses (aligning handler removal/implementation with Shards 03/05).

### STUB-238: Add context-aware clan/command probe coverage and fix prompt masking on silent fallthroughs
- **Class:** `TEST-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Runtime`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S01-002` | **Prior Audit Ref:** None
- **Locations:** [docs/audit/stubs-e2e/scanners/runtime_stub_probe.py:533](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/scanners/runtime_stub_probe.py#L533), [tests/e2e/static_scanners.py:2014](file:///d:/SWRIPMUD/tests/e2e/static_scanners.py#L2014)
- **Symbols:** `_probe_commands_sweep`, `commands_broken`, `do_members`
- **Observed Behavior:** 10b-verify-world-e2e confirmed the 38 'Huh?' replies in runtime_stub_probe_results.json are intentional guards (28 NPC-only mp* commands, 9 clan-membership-gated commands, and 1 pre-auth 'name' command — NOT unwired orphans), while 'members The Empire' returned silent empty output due to do_members fallthrough (tracked in V2-001).
- **Why Unfinished:** Probe and static_scanners.py:2014 lacked clan-enrolled actor context and silent-fallthrough assertions, conflating intentional access guards with real silent-noop defects like do_members.
- **Fix Spec:** Update runtime_stub_probe.py:_probe_commands_sweep() and E2E F15/F16 checks to test clan commands with a clan-enrolled character, exclude intentional NPC-only mp* and pre-auth 'name' guards from orphan alerts, and assert non-empty domain/usage output for 'members <clan>' once V2-001 lands.

### STUB-239: OLC entity coverage incomplete (`olc area/clan/ship/planet/skill/board` unsupported; `hedit` bare opens raw write buffer)
- **Class:** `PARTIAL-MIGRATION` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Runtime`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S01-004` | **Prior Audit Ref:** None
- **Locations:** [tests/e2e/tiers/tier1_f10_18.py:461](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f10_18.py#L461), [src/olc.c:1671](file:///d:/SWRIPMUD/src/olc.c#L1671)
- **Symbols:** `_probe_olc_editors`, `do_olc`, `do_hedit`
- **Observed Behavior:** Live OLC probe confirmed redit2/oedit/medit/cfedit/shopset/sedit/cedit/mpedit/opedit/rpedit/rreset/reset work, while aedit ('Huh?') and olc area/clan/ship/planet/skill/board ('Unknown OLC command') are unsupported (5/14 OLC2 domains, S4-001), and bare hedit allocates an empty-keyword HELP_DATA entry (V2-002). T1-F11 tests never probe missing OLC targets or bare hedit.
- **Why Unfinished:** OLC2 covers rooms/mobs/objects/shops/crafts but leaves areas, clans, planets, ships, skills, and boards on legacy file editing or `set*` commands, and `T1-F11-*` never probes missing OLC targets or bare `hedit`.
- **Fix Spec:** Add T1-F11 negative and completeness assertions in tests/e2e/tiers/tier1_f10_18.py verifying bare hedit syntax rejection (V2-002) and asserting explicit OLC2 support status across all builder domains as S4-001 lands.

### STUB-240: `T1-F16-03` masks empty shipped `boards/boards.txt` by dynamically calling `makeboard e2ebrd.brd`
- **Class:** `WORLD-DATA-STUB` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Runtime`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-006` | **Prior Audit Ref:** `AUD-029`
- **Locations:** [tests/e2e/tiers/tier1_f10_18.py:1592](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f10_18.py#L1592), [tests/e2e/static_scanners.py:3663](file:///d:/SWRIPMUD/tests/e2e/static_scanners.py#L3663)
- **Symbols:** `test_t1_f16_03`, `required_catalogs`
- **Observed Behavior:** Live `boards` returned `'There are no boards.\r\n\r\nForce:0/0  Align:0'`, `note list` returned `'There is no bulletin board here to look at.\r\n\r\nForce:0/0  Align:0'`, and `mail list` returned `'There is no mail facility here.'`. `T1-F16-03` (`tier1_f10_18.py:1599`) creates `e2ebrd.brd` via `makeboard`, and `static_scanners.py:3663-3670` excludes `boards/boards.txt` from `required_catalogs`.
- **Why Unfinished:** Post-remediation checks accepted empty `$` `boards/boards.txt` because `required_catalogs` skipped it and E2E created an artificial board.
- **Fix Spec:** Include `boards/boards.txt` in `required_catalogs` at `static_scanners.py:3663` (blocking empty catalogs once Shard 03/09 restore world boards) and assert pre-existing default boards in `test_t1_f16_03` before creating test boards.

### STUB-241: `static_scanners.py` excludes orphaned `do_*`/`spell_*` counts (3/7/51) from `post-remediation` `violation_count`
- **Class:** `TEST-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-014` | **Prior Audit Ref:** None
- **Locations:** [tests/e2e/static_scanners.py:2197](file:///d:/SWRIPMUD/tests/e2e/static_scanners.py#L2197)
- **Symbols:** `cpp_do_missing_from_dat`, `cpp_spell_missing_from_tables`, `cpp_spell_missing_from_dat`
- **Observed Behavior:** `static_scanners.py:2058-2062` computes `cpp_do_missing_from_dat` (3), `cpp_spell_missing_from_tables` (7), `cpp_spell_missing_from_rev` (7), and `cpp_spell_missing_from_dat` (51), yet `post-remediation` `violation_count` at lines `2197-2208` omits all of them so `static_scanners.py --check all` returns `[PASS]`.
- **Why Unfinished:** Line 2064 assumed unused C++ handlers are harmless 'available-but-unused' entries, hiding orphaned/partially-removed spells and commands (`do_make`, `do_newzones`, `do_vnums`).
- **Fix Spec:** Include `cpp_do_missing_from_dat`, `cpp_spell_missing_from_tables`, `cpp_spell_missing_from_rev`, and `cpp_spell_missing_from_dat` in `post-remediation` `blocking_count` at `static_scanners.py:2197` (maintaining only a zero-empty or explicitly audited internal allowlist) once Shards 04-06 resolve dead handlers.

### STUB-242: `static_scanners.py` ignores unreferenced broken area/ship VNUMs (`XFSCoolony.are`, 350 ship VNUMs, `tz32462.ship`) in `post-remediation` gate
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-018` | **Prior Audit Ref:** `AUD-092`
- **Locations:** [tests/e2e/static_scanners.py:3901](file:///d:/SWRIPMUD/tests/e2e/static_scanners.py#L3901)
- **Symbols:** `persistence_and_vnum_audit`, `unreferenced_area_files`, `unref_ship_broken`, `zero_byte_files`
- **Observed Behavior:** `baseline_static_scanners.json` reports `area_unreferenced_files=1` (`XFSCoolony.are`), `area_all_vnum_collisions_count=71`, `space_unreferenced_ship_broken_vnums_count=350`, `space_zero_byte_files_count=1` (`space/tz32462.ship`), and `effectively_empty_list_files_count=1` (`boards/boards.txt`), all omitted from `violation_count` at `static_scanners.py:3901-3924`.
- **Why Unfinished:** Wave 4 `post-remediation` mode exempted unreferenced files and empty `boards.txt` so the gate would pass prior to `AUD-092`/`space/*` triage.
- **Fix Spec:** Include `unreferenced_area_files`, `all_collisions`, `unref_broken`, `unref_ship_broken`, `zero_byte_files`, and `boards/boards.txt` emptiness in `post-remediation` `blocking_count` at `static_scanners.py:3901` after Shards 08/09 repair or archive stale assets.

### STUB-243: Excluded E2E case T1-F15-02 (F15) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S01-023` | **Prior Audit Ref:** `EXCLUDED_CASES:T1-F15-02`
- **Locations:** [tests/e2e/manifest.py:209](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L209), [tests/e2e/tiers/tier1_f10_18.py:1339](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f10_18.py#L1339)
- **Symbols:** `EXCLUDED_CASES`, `T1-F15-02`
- **Observed Behavior:** Auction command (do_auction) has zero happy-path E2E coverage because src/act_obj.c requires 9 <= time_info.hour <= 18.
- **Why Unfinished:** Harness lacks a deterministic in-game clock override or LD_PRELOAD time() hook for fresh_server tests.
- **Fix Spec:** Add a deterministic clock fixture (admin settime test command or LD_PRELOAD time hook staged only in fresh_server tests) and restore T1-F15-02 in tier1_f10_18.py verifying auction item broadcast, bid escalation, and credit/item transfer.

### STUB-244: Excluded E2E case T2-F15-04 (F15) missing from active regression suite
- **Class:** `TEST-GAP` | **Origin:** `PREVIOUSLY-DEFERRED` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Restore` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S01-040` | **Prior Audit Ref:** `EXCLUDED_CASES:T2-F15-04`
- **Locations:** [tests/e2e/manifest.py:226](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L226), [tests/e2e/tiers/tier2_f10_18.py:918](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L918)
- **Symbols:** `EXCLUDED_CASES`, `T2-F15-04`
- **Observed Behavior:** Negative/boundary auction cases (nighttime rejection, self-bid, negative bid, insufficient credits) have zero E2E coverage.
- **Why Unfinished:** Same daytime clock dependency as T1-F15-02 (plus TEST_READY.md:61 mislabels both as Shop Daytime Tests).
- **Fix Spec:** Using the deterministic clock fixture from T1-F15-02, restore T2-F15-04 in tier2_f10_18.py asserting nighttime auction rejection (<9 or >18), negative/zero bids, self-bidding, and insufficient credit rejection.

### STUB-245: Newspace module install/remove, cargo economy, transit loops, and template parsing lack automated tests
- **Class:** `TEST-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S08-021` | **Prior Audit Ref:** None
- **Locations:** [src/space2.c:2176](file:///d:/SWRIPMUD/src/space2.c#L2176), [src/space.c:410](file:///d:/SWRIPMUD/src/space.c#L410), [src/templateparse.c:433](file:///d:/SWRIPMUD/src/templateparse.c#L433)
- **Symbols:** `do_install_module`, `do_remove_module`, `do_cargo`, `update_traffic`, `parse_ship_template`
- **Observed Behavior:** Key space subsystems modified or half-migrated across space.c, space2.c, and templateparse.c lack unit/E2E tests covering module slot/hull cap enforcement, MOD_FLAG room ownership guards, do_fuel docked resolution, do_cargo market bounds, update_traffic/Serin multi-stop loops, landship security checks, and templateparse.c room/exit generation.
- **Why Unfinished:** Existing test coverage focused on Wave 1-4 stabilization fixes rather than newspace modules, cargo, transit, and template parsing.
- **Fix Spec:** Add automated C++/integration test cases covering module install/remove caps and MOD_FLAG checks, do_fuel target resolution, do_cargo capacity/market guards, landship security flags, update_traffic/Serin stop safety, and parse_ship_template room/exit cloning.

### STUB-246: Server `nohelps` reports large missing help gap and `help` fuzzy fallback masks missing topics
- **Class:** `DOC-BUILD-DRIFT` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Runtime`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S01-003` | **Prior Audit Ref:** None
- **Locations:** [tests/e2e/static_scanners.py:2210](file:///d:/SWRIPMUD/tests/e2e/static_scanners.py#L2210), [src/act_info.c:4768](file:///d:/SWRIPMUD/src/act_info.c#L4768), [area/help.are:1](file:///d:/SWRIPMUD/area/help.are#L1)
- **Symbols:** `_probe_help_coverage`, `do_nohelps`, `do_help`
- **Observed Behavior:** Live `help <cmd/skill>` confirmed 142/534 commands (141 + "'") and 57/229 skills missing help; nohelps reported 142 commands (parsed as 137 due to column overflow, see V2-004), 57 skills (including slot 0 'reserved'), and 35 real areas (36 included 'Force:0/0'/'Align:0' prompt tokens), logging '[*****] LAG: Immtest: nohelps' (~1.88s).
- **Why Unfinished:** `help.are` is missing entries for >100 commands, ~54 skills/languages, and >30 areas, while `tests/e2e` has no `help`/`nohelps` coverage gate.
- **Fix Spec:** Add an E2E `help` / `nohelps` audit check gated on non-retired registered commands/skills once Shard 09 populates missing `area/help.are` topics.

### STUB-247: `static_scanners.py` silently skips `disabled` recipes in `system/craft_recipes.dat`
- **Class:** `FEATURE-GATE` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-015` | **Prior Audit Ref:** None
- **Locations:** [tests/e2e/static_scanners.py:2126](file:///d:/SWRIPMUD/tests/e2e/static_scanners.py#L2126)
- **Symbols:** `command_skill_wiring_audit`
- **Observed Behavior:** `static_scanners.py:2125-2127` skips `if cr.get("disabled"): continue` when validating `craft_recipes.dat` GSNs and result VNUMs.
- **Why Unfinished:** Disabled recipes could quietly rot or linger as dead content without surfacing in scanner outputs.
- **Fix Spec:** Validate `gsn` and `result_vnum` on `disabled` recipes too, surface `disabled_craft_recipes_count` in summary, and count unexpected disabled recipes in `blocking_count`.

### STUB-248: `static_scanners.py` `save_senate`/`load_senate` stub check only inspects empty braces
- **Class:** `TEST-GAP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Implement` | **Target Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-017` | **Prior Audit Ref:** None
- **Locations:** [tests/e2e/static_scanners.py:3464](file:///d:/SWRIPMUD/tests/e2e/static_scanners.py#L3464)
- **Symbols:** `persistence_and_vnum_audit`, `save_senate`, `load_senate`
- **Observed Behavior:** `static_scanners.py:3461-3467` checks `not ss_c.strip().strip(';')` for `save_senate`/`load_senate`, missing trivial `return;` or log-only stub bodies.
- **Why Unfinished:** Heuristic only matches 0-statement empty braces and ignores comment-only or immediate-return stubs.
- **Fix Spec:** Strip C/C++ comments and check for absence of file I/O (`fopen`/`fprintf`) in `save_senate`/`load_senate` (or remove dead functions in Shard 07).

### STUB-249: Missing automated test coverage for OLC2/foldarea silent data-loss seams, direction bypass, and craft safety guards
- **Class:** `TEST-GAP` | **Origin:** `NEW` | **Impact:** `Medium` | **Verification:** `Confirmed-Scanner`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `M` | **Design Confirm:** No
- **Source Provenance:** `S4-027` | **Prior Audit Ref:** None
- **Locations:** [tests/e2e/tiers/tier2_f10_18.py:417](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L417), [tests/e2e/manifest.py:221](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L221)
- **Symbols:** `T2-F12-04`, `do_foldarea`, `do_medit`, `do_shopset`, `do_cfedit`, `craft_cmd_name`
- **Observed Behavior:** Existing F11/F12 E2E suites verify basic OLC entry/quit and blaster craft roundtrip, while T2-F12-04 remains excluded in manifest.py:221. Zero automated tests check: 1) perm_frc, sav1..5/RIS 'Z'-flag fold, obj level, or area production/depletion/supply across foldarea + reboot; 2) single-letter direction commands (n/s/e/d) inside medit/shopset/cfedit; 3) OLC2 concurrent session locking; 4) tilde injection in craft name/set; 5) shop repair splitrepair/repairtypes display & persistence; 6) do_rset sector bounds rejection.
- **Why Unfinished:** Test suite covered initial smoke paths before systematic diff against fold_area_file and schema edge cases.
- **Fix Spec:** Add F11/F12 regression test cases covering foldarea roundtrips (perm_frc, sav+RIS-only complexmob, production/depletion/supply, splitrepair), direction movement inside medit/shopset/cfedit, concurrent editor rejection, do_rset bounds error, craft tilde smashing, and adopt T2-F12-04 safely under security/crafting fixtures.

### STUB-250: Runtime GMCP probe observes `Core/Char/Room` only; `Comm/Ship/Group/IRE.Misc` unemitted & `feel` unknown falls back to 'We didn't create that yet...'
- **Class:** `EXPLICIT-STUB` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Runtime`
- **Action:** `Implement` | **Target Wave:** `Wave S3` | **Effort:** `M` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S01-008` | **Prior Audit Ref:** None
- **Locations:** [tests/e2e/tiers/tier1_f01_09.py:1265](file:///d:/SWRIPMUD/tests/e2e/tiers/tier1_f01_09.py#L1265), [src/gmcp.c:111](file:///d:/SWRIPMUD/src/gmcp.c#L111), [src/magic.c:1255](file:///d:/SWRIPMUD/src/magic.c#L1255)
- **Symbols:** `_probe_telnet_and_gmcp`, `_probe_subsystems`, `gmcp`
- **Observed Behavior:** Telnet/MCCP2/NAWS/TTYPE/MSSP negotiated cleanly with 0 GMCP JSON errors across 7 events (['Char.Stats', 'Char.Status', 'Char.Vitals', 'Core.Ping', 'Room.Info']), while subscribed prefixes ['Comm', 'Ship', 'Group', 'IRE.Misc'] emitted 0 packets (coordinating with S03-006); `feel 'nonexistent'` returned "We didn't create that yet..." (src/magic.c:1255).
- **Why Unfinished:** `gmcp.c` only emits core/char/room modules and T1/T2 GMCP tests only verify basic `Char`/`Room` events, leaving `Comm`/`Ship`/`Group` unverified (see Shard 03).
- **Fix Spec:** Extend F06 E2E tests in `tests/e2e/tiers/tier1_f01_09.py` to trigger `say`/`tell` (`Comm.Channel`), group formation (`Group.*`), and ship telemetry (`Ship.*`), asserting emitted GMCP packages or tightening `Core.Supports` supported module list.

### STUB-251: `src/Makefile-win` remains a retired 6-line abort/passthrough shim referenced by stale docs
- **Class:** `FEATURE-GATE` | **Origin:** `PARTIAL-FIX` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Remove` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** **Yes** *(see Design Confirmations table)*
- **Source Provenance:** `S01-010` | **Prior Audit Ref:** `AUD-235`
- **Locations:** [src/Makefile-win:1](file:///d:/SWRIPMUD/src/Makefile-win#L1)
- **Symbols:** `Makefile-win`
- **Observed Behavior:** `src/Makefile-win:2-4` raises `$(error Native Windows builds have been retired. Run make -C src inside WSL)` on `Windows_NT` and includes `Makefile` otherwise.
- **Why Unfinished:** `AUD-235` kept a compatibility shim while `doc/swripwin.txt` still cites `Makefile-win`.
- **Fix Spec:** Remove `src/Makefile-win` (or replace with explicit WSL `wsl make -C src` delegation) and update `doc/swripwin.txt` and `static_scanners.py` references to point exclusively to `src/Makefile` in WSL.

### STUB-252: `static_scanners.py` tolerates 204 `nonmutating_do_const_call_sites` in `const_and_format_audit`
- **Class:** `TEST-GAP` | **Origin:** `NEW` | **Impact:** `Low` | **Verification:** `Confirmed-Static`
- **Action:** `Wire` | **Target Wave:** `Wave S3` | **Effort:** `S` | **Design Confirm:** No
- **Source Provenance:** `S01-016` | **Prior Audit Ref:** None
- **Locations:** [tests/e2e/static_scanners.py:2726](file:///d:/SWRIPMUD/tests/e2e/static_scanners.py#L2726)
- **Symbols:** `const_and_format_audit`, `nonmutating_do_const_call_sites_count`
- **Observed Behavior:** `static_scanners.py:2709` records 204 `nonmutating_do_const_call_sites`, but `violation_count` at lines `2726-2732` ignores them.
- **Why Unfinished:** Wave 4 `const`-correctness cleanup stopped at mutating `do_*` sites (`const_cast`/direct writes) and never completed the non-mutating call sites.
- **Fix Spec:** Gate `nonmutating_do_const_call_sites_count` (or add a strict `--strict-const` / Wave 5 threshold) after cleaning up remaining `const char *` conversions in `src/*.c`.
