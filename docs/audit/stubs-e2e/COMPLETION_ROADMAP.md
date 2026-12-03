# SWRIPMUD Completion Roadmap & Parallel Remediation Swarm Plan

**Final Status:** **252 / 252 CLOSED** (`0` open, `0` deferred) — executed on branch `remediation/master-252` across Waves `M1.1`–`M8` and certified across all 6 closing gates (`47/47` `.c` clean ASan/UBSan build with `0` warnings, `abi_enum_diff` `0` failures, `static_scanners` `5/5` `0` violations, `229/229` E2E PASS + `4/4` persistence PASS with `0` leaked bytes, and `runtime_stub_probe` `40/40` areas + `14/14` OLC2 editors PASS).

Dependency-ordered execution plan for all **252** verified findings (`STUB-001`..`STUB-252`) with **strictly disjoint primary file-ownership shards** (`files[0]`) per wave and **zero deferrals**.

```mermaid
flowchart LR
    W1["Wave S1 (M1-M3)\nCrash/Bounds Guards, Persistence,\nDead Code Removal & E2E Infra"] --> W2["Wave S2 (M2-M6)\nDesign-Confirmed Features,\nBatches A-D, Help & Feature E2E Gates"]
    W2 --> W3["Wave S3 (M7.1/M8)\nGameContext/BitSet Refactors,\nResource/Item Pruning & Area/Doc Polish"]
    W3 --> W4["Wave S4 (M7.2)\nRemaining 9 OLC2 Entity Editors"]
```

---

## 1. Executed Wave Closure History (`remediation/master-252` — `252 / 252` Closed)

| Execution Wave | Commit SHA | Findings Closed | Scope Summary & Certification |
|---|---|---:|---|
| **Wave M1.1** | `f76184b` | **22** | Remove 22 dead code blocks, `#if 0`, orphan helpers, and 90s SMAUG relics |
| **Wave M1.2** | `6046e05` | **13** | Purge 43 dormant spells, 6 inert skills, reagents, and dead mob flags |
| **Wave M1.3** | `9344c32` | **13** | Purge herbs, hunger/thirst, 18 fantasy `ITEM_*`, `EX_RES1..4`, and stale docs |
| **Wave M2** | `271c753` | **31** | Sync 23-sector terrain, DB/save seams, `boards.txt`/GMCP/MSSP, and staff tools |
| **Wave M3** | `5970b55` | **30** | Complete Force, combat, quests (`AUD-220`), economy, and clans remediation |
| **Wave M4** | `f0f1fa4` | **25** | Complete OLC2 persistence/guards, `craft.c` safety/UX, and `RESCLASS` cleanup |
| **Wave M5** | `782e3a2` | **20** | Complete Space, Newspace, shipyards (`#1900`), transit (`#226`/Serin), and planets |
| **Wave M6** | `f51387b` | **42** | Complete world areas (8 disconnected zones, Batches A–C, `EX_LOCKED`), `help.are`, and `README.md` |
| **Wave M7.1** | `6e8a399` | **2** | Complete `GameContext` encapsulation (`STUB-016`) and `FLAG_SET` migration (`STUB-017`) |
| **Wave M7.2** | `4892322` | **1** | Complete remaining 9 schema-driven OLC2 entity editors (`STUB-053`, `14/14` total) |
| **Wave M8** | *(closing commit)* | **53** | Complete toolchain (`0` warnings, `bin/startup`), hardened scanners, `229/229` E2E + `4/4` persistence, and close `252/252` ledger (`STUB-200..252`) |
| **Total** | — | **252** | **`252 / 252` CLOSED (`0` open, `0` deferred)** |

## 1A. Original Planning Matrix (`Waves S1–S4`)

| Wave | Findings | Parallel Shards | Focus & Exit Gate |
|---|---:|---:|---|
| **Wave S1** | **106** | **5** | Immediate safety/bounds guards, OLC2/DB/pfile persistence seams, dead `#if 0`/empty no-ops, core space/world fixes, and security/persistence E2E restoration |
| **Wave S2** | **110** | **5** | Design-confirmed gameplay & space completions (`aquest`, `cargo`, `skills.dat`), Batches A–D world restoration, `help.are` parity, and feature E2E/scanner gates |
| **Wave S3** | **35** | **5** | Large architectural migrations (`GameContext`, `FLAG_SET`), resource/unused `ITEM_*` pruning, `grub`/`ATCK_*`/`DFND_*` overhauls, `byss.jail`/BV30 cleanup, and `doc/*` refresh |
| **Wave S4** | **1** | **1** | Schema-driven OLC2 editors for remaining 9 entity domains (areas, resets, mudprogs, clans, planets, ships, skills, commands, help) |

---

## 2.1 Wave S1 (106 Findings)

### S1-A: Core DB, Save, Terrain & Gameplay C++ (19 Findings, 4 Design-Confirm)
- **Exclusive Primary Files (10 files):** `src/act_info.c`, `src/act_move.c`, `src/act_obj.c`, `src/bounty.c`, `src/clans.c`, `src/krearena.c`, `src/misc.c`, `src/mud.h`, `src/player.c`, `src/shops.c`
- **Secondary / Cross-Shard Coordinated Files (8 files):** `src/build.c`, `src/db.c`, `src/olc2.c`, `src/save.c`, `src/skills.c`, `src/space.c`, `src/swskills.c`, `src/update.c`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-001` | `Implement` | `Critical` | `S` | No | Synchronize 23-value sector_types enum with 14-entry movement_loss, sect_names, and sect_types tables |
| `STUB-002` | `Implement` | `High` | `M` | No | Persist mob_index_data::perm_frc and obj_index_data::level across db.c boot and make_mobile/make_object |
| `STUB-003` | `Implement` | `Medium` | `S` | No | Persist pc_data::whoCloak, obj_data::blaster_setting, and PC height/weight in save.c |
| `STUB-040` | `Implement` | `Medium` | `S` | No | Bare hedit allocates an empty-keyword HELP_DATA entry before opening the editor |
| `STUB-114` | `Implement` | `High` | `S` | Yes | Replace hardcoded Lck: ?? and Frc: ?? stubs in do_score and do_oldscore |
| `STUB-115` | `Implement` | `High` | `M` | No | Cross-shard sector_types (SECT_MAX=23) desync across act_move.c sent_total/room_sents/boats, update.c, skills.c, swskills.c, act_obj.c, and space.c |
| `STUB-116` | `Implement` | `Medium` | `S` | No | Handle ITEM_BLOOD in do_drink and fix ITEM_DROID_CORPSE duplicate in do_fill |
| `STUB-117` | `Wire` | `Medium` | `S` | No | Wire missing outcast entry into do_empower bestowments table |
| `STUB-118` | `Implement` | `Medium` | `S` | No | Fix do_members delete disk desync, update_member dead branch, and do_showplanet omissions |
| `STUB-119` | `Implement` | `Medium` | `S` | Yes | Fix do_rembounty silent no-op, remove unused first_bounty globals, and review hunter clan check |
| `STUB-120` | `Implement` | `Medium` | `S` | Yes | Fix do_score/do_level FORCE_ABILITY > 1 gate, parity gaps vs do_oldscore, and duplicated language loop |
| `STUB-121` | `Implement` | `Medium` | `S` | No | do_members silently falls through with zero output on unknown subcommands |
| `STUB-122` | `Remove` | `Low` | `S` | No | Remove dead do_make stub in clans.c, mud.h, and tables.c |
| `STUB-123` | `Implement` | `Low` | `S` | No | Tighten wear_obj ITEM_LIGHT wear_flags check and ITEM_HOLD consumable skip list |
| `STUB-124` | `Remove` | `Low` | `S` | Yes | Remove dead brief variable and stale exit-trap comment in move_char |
| `STUB-125` | `Implement` | `Low` | `S` | No | Persist vendor Description in fwrite_vendor and display repair fields in do_shops |
| `STUB-126` | `Implement` | `Low` | `S` | No | Fix do_accept stale challenge return, show_jack_pot zero-padding, and dead if(1==1) |
| `STUB-127` | `Implement` | `Low` | `S` | No | Display PLR_NICE in do_config and clean up do_channels retired/all/newbieasst handling |
| `STUB-128` | `Remove` | `Low` | `S` | No | Remove leftover do_score("test") debug branch and TODO preset-prompt comment in player.c |

### S1-B: OLC2, Build & Craft Guards (4 Findings, 0 Design-Confirm)
- **Exclusive Primary Files (3 files):** `src/build.c`, `src/craft.c`, `src/olc2.c`
- **Secondary / Cross-Shard Coordinated Files (3 files):** `src/db.c`, `src/interp.c`, `src/mud.h`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-037` | `Wire` | `High` | `S` | No | fold_area_file omits saving_* and resistant/immune/susceptible from complexmob ('Z') serialization check |
| `STUB-038` | `Implement` | `High` | `S` | No | do_rset sector assigns strtoi(arg3) without 0..SECT_MAX-1 validation, risking OOB movement_loss[] read |
| `STUB-039` | `Wire` | `Medium` | `S` | No | medit, shopset, and cfedit run at OlcInterpretStage::EARLY without skipping direction aliases (n/s/e/d hijack movement) |
| `STUB-054` | `Implement` | `High` | `S` | No | craft_cmd_name and craft_cmd_set omit smash_tilde, allowing tilde injection into pfiles and object fields |

### S1-C: Tick, Combat, Skills, Comms & Boards (29 Findings, 7 Design-Confirm)
- **Exclusive Primary Files (14 files):** `boards/boards.txt`, `src/act_comm.c`, `src/act_wiz.c`, `src/comm.c`, `src/fight.c`, `src/grub.c`, `src/handler.c`, `src/magic.c`, `src/mapper.c`, `src/mud_prog.c`, `src/skills.c`, `src/special.c`, `src/update.c`, `system/skills.dat`
- **Secondary / Cross-Shard Coordinated Files (3 files):** `area/space.are`, `src/boards.c`, `src/mud.h`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-020` | `Restore` | `High` | `S` | Yes | Populate empty boards/boards.txt manifest for 38 placed world board/mail terminals |
| `STUB-021` | `Wire` | `High` | `S` | Yes | Wire CHANNEL_MUSIC and CHANNEL_QUEST into channel_table[] |
| `STUB-022` | `Implement` | `High` | `S` | No | Unpopulated DESCRIPTOR_DATA::hostip passed unchecked to %s in act_wiz.c:do_users |
| `STUB-065` | `Implement` | `High` | `S` | No | Fix hardcoded spell SN 52 mismatch in mapper.c:do_draw that breaks world scanner #32232 |
| `STUB-066` | `Remove` | `Low` | `S` | No | Remove #if 0 legacy do_owhere implementation in act_wiz.c |
| `STUB-067` | `Remove` | `Low` | `S` | No | Remove #if 0 legacy reboot_check and disabled tick comments in update.c |
| `STUB-068` | `Remove` | `Low` | `S` | No | Remove dead #ifdef UNDEFD mob_act loop in aggr_update |
| `STUB-069` | `Remove` | `Low` | `S` | No | Remove dead #ifdef and commented-out MUDProg blocks in mud_prog.c |
| `STUB-070` | `Remove` | `Low` | `S` | No | Remove empty name_stamp_stats no-op function and call site |
| `STUB-071` | `Remove` | `Low` | `S` | No | Remove obsolete affect_bit_name_obs stub returning empty string |
| `STUB-072` | `Remove` | `Low` | `S` | No | Remove unfinished debug subcommand xxxobxxx and hidden snoop mm from do_diagnose |
| `STUB-080` | `Implement` | `High` | `S` | Yes | Implement check_illegal_psteal protection in do_steal |
| `STUB-081` | `Remove` | `Medium` | `M` | Yes | Remove 28 dormant legacy fantasy spell_* functions from magic.c, tables.c, and mud.h |
| `STUB-082` | `Implement` | `Medium` | `S` | No | Add missing ch->in_room guard and fix container value[2] write in spec_customs_alcohol |
| `STUB-083` | `Remove` | `Low` | `S` | No | Make spell_cause_critical static and remove its unused tables.c/mud.h registration |
| `STUB-084` | `Remove` | `Low` | `S` | No | Remove dead commented-out say_spell no-op and call site |
| `STUB-085` | `Remove` | `Low` | `S` | No | Remove unimplemented personal_lookup stub returning -1 |
| `STUB-086` | `Implement` | `Low` | `S` | No | Return rSPELL_FAILED in spell_create_mob when skill->value is 0 |
| `STUB-087` | `Implement` | `Low` | `S` | No | Fix identical SF_PKSENSITIVE branches in spell_blindness and spell_sleep |
| `STUB-088` | `Remove` | `Low` | `S` | No | Remove dead 'adept' no-op branch and syntax token from do_sset |
| `STUB-089` | `Remove` | `Low` | `S` | Yes | Remove empty learn_from_failure no-op and its 35+ dead call sites |
| `STUB-090` | `Implement` | `Low` | `S` | No | Restore ROOM_NO_RECALL check in do_recall for non-immortals |
| `STUB-091` | `Remove` | `Low` | `S` | Yes | Remove empty death_cry stub and its mud_prog.c call site |
| `STUB-092` | `Implement` | `Low` | `S` | No | Add WEAPON_VIBRO_AXE battery charge check in one_hit |
| `STUB-093` | `Remove` | `Low` | `S` | No | Remove unreachable !victim descriptor close, empty !npcvict branch, and commented legacy block in raw_kill |
| `STUB-094` | `Remove` | `Low` | `S` | No | Remove commented-out dead spec_random_pop stub in special.c |
| `STUB-095` | `Remove` | `Low` | `S` | Yes | Remove 6 inert legacy skill rows (gemcutting, bite, claw, sting, tail, brew) from skills.dat |
| `STUB-096` | `Wire` | `Low` | `S` | No | Fix 5 Tongue entries in skills.dat having Code spell_smaug instead of spell_null |
| `STUB-097` | `Wire` | `Low` | `S` | No | Wire Code do_cutdoor in system/skills.dat (study tracked in S06-015) |

### S1-D: Space Fixes, Planets & Active World Areas (21 Findings, 14 Design-Confirm)
- **Exclusive Primary Files (12 files):** `area/XFSCoolony.are`, `area/hunters.guild`, `area/limbo.are`, `area/monument.plaza`, `area/omni_complex`, `area/space.are`, `planets/planet.lst`, `space/ship.lst`, `space/space.lst`, `src/space.c`, `src/space2.c`, `tests/e2e/harlef_courier.py`
- **Secondary / Cross-Shard Coordinated Files (22 files):** `area/Ryloth.are`, `area/area.lst`, `area/corellia.are`, `area/corus.pt2`, `area/dagobah`, `area/darkhand`, `area/help.are`, `area/hoth.are`, `area/mall`, `area/mc90`, `area/quarren.are`, `area/questmaze.are`, `area/xfscolony.are`, `planets/coruscant.planet`, `space/Wroona`, `space/serin6.ship`, `space/turbocar.menar1.coruscant`, `src/mud_prog.c`, `src/space2.h`, `system/commands.dat`, `system/skills.dat`, `tests/e2e/tiers/tier1_f10_18.py`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-137` | `Wire` | `High` | `S` | Yes | Rebel shipyard #1900 and three non-core shipyards fail ordering due to missing space/*.space dock records |
| `STUB-138` | `Restore` | `High` | `M` | Yes | Coruscant turbocar #226 and 5 Serin public shuttle routes are inactive or missing world rooms |
| `STUB-139` | `Implement` | `High` | `M` | Yes | Cargo search is mortal-blocked, spaceobjects have zero Cargo data, and ship->maxcargo is ignored |
| `STUB-140` | `Implement` | `High` | `S` | No | launchship lacks planetary system fallback on null fromLocation and do_land/landship ignore docking security flags |
| `STUB-141` | `Wire` | `High` | `S` | Yes | do_sabotage and do_repair_module are missing from commands.dat, immortal-gated in skills.dat, and have bug()/penalties |
| `STUB-142` | `Implement` | `High` | `S` | No | MOD_HULL bypasses module slot limits and MOD_FLAG mutates room VNUMs without verifying ship ownership |
| `STUB-143` | `Implement` | `High` | `S` | Yes | build_template_ship initializes zero hull/energy/speed/cargo and do_transship mis-checks CAPITAL_SHIP |
| `STUB-144` | `Restore` | `High` | `M` | Yes | 10 of 11 active space/*.space files omit Gravity and none define SPACE_SUN, leaving interdiction/sun evasion dormant |
| `STUB-145` | `Restore` | `High` | `S` | Yes | All 8 planets/*.planet files omit BaseValue, Flags, and PopSupport, zeroing planetary taxes and NOCAPTURE |
| `STUB-146` | `Remove` | `Medium` | `M` | Yes | 350 inactive ship files with broken VNUMs, 0-byte tz32462.ship, and malformed space/Wroona remain on disk |
| `STUB-147` | `Implement` | `Medium` | `S` | No | do_fuel has its named-ship lookup commented out and can only refuel a single docked vessel |
| `STUB-157` | `Remove` | `High` | `S` | No | Remove unreferenced colliding archive area/XFSCoolony.are (AUD-092) |
| `STUB-158` | `Wire` | `High` | `L` | Yes | Wire 8 unreachable/disconnected active areas into world navigation graph |
| `STUB-159` | `Implement` | `High` | `S` | No | Fix 100M credit drop exploit and unbalanced if/endif MUDProgs |
| `STUB-160` | `Remove` | `Medium` | `S` | Yes | Clean up 18 empty-body MUDProgs across hunters.guild, quarren.are, and Ryloth.are |
| `STUB-161` | `Remove` | `Low` | `S` | Yes | Remove disabled debug speech_prog goober123goober in omni_complex R#122 (Batch B) |
| `STUB-162` | `Remove` | `Low` | `S` | Yes | Remove disabled speech_prog autopilot stub on limbo.are M#40 (Batch B) |
| `STUB-163` | `Remove` | `Low` | `S` | Yes | Remove mispaired Corellian Diktat package trigger on Master Yoda M#50 (Batch B) |
| `STUB-164` | `Remove` | `Low` | `S` | Yes | Remove broken test MUDProgs on limbo.are Room #10 (Batch B) |
| `STUB-165` | `Remove` | `Low` | `S` | No | Remove commented duplicate wield reset in space.are:9773 |
| `STUB-218` | `Implement` | `High` | `M` | No | E2E world and courier tests bypass 8 disconnected active areas via immortal transfer/goto |

### S1-E: Build & Security/Persistence E2E Suite (33 Findings, 0 Design-Confirm)
- **Exclusive Primary Files (6 files):** `TEST_READY.md`, `bin/startup`, `src/Makefile`, `tests/e2e/manifest.py`, `tests/e2e/tiers/tier1_f01_09.py`, `tests/persistence/home_bounty_support.py`
- **Secondary / Cross-Shard Coordinated Files (8 files):** `src/act_move.c`, `tests/e2e/run_e2e.py`, `tests/e2e/tiers/tier1_f10_18.py`, `tests/e2e/tiers/tier2_f01_09.py`, `tests/e2e/tiers/tier2_f10_18.py`, `tests/e2e/tiers/tier3_pairwise.py`, `tests/e2e/tiers/tier4_workloads.py`, `tests/persistence/bounty_fault.c`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-200` | `Wire` | `High` | `M` | No | `tests/persistence/*` recovery suite (bounty fault, home, clan roster, clone save) is unwired from E2E gate and leaks staged `/var/tmp` dirs |
| `STUB-201` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F01-02 (F01) missing from active regression suite |
| `STUB-202` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F01-04 (F01) missing from active regression suite |
| `STUB-203` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F04-03 (F04) missing from active regression suite |
| `STUB-204` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F04-04 (F04) missing from active regression suite |
| `STUB-205` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F04-05 (F04) missing from active regression suite |
| `STUB-206` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F05-01 (F05) missing from active regression suite |
| `STUB-207` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F06-03 (F06) missing from active regression suite |
| `STUB-208` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F06-04 (F06) missing from active regression suite |
| `STUB-209` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F12-01 (F12) missing from active regression suite |
| `STUB-210` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F14-01 (F14) missing from active regression suite |
| `STUB-211` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F14-03 (F14) missing from active regression suite |
| `STUB-212` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F14-04 (F14) missing from active regression suite |
| `STUB-213` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F15-06 (F15) missing from active regression suite |
| `STUB-214` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F16-02 (F16) missing from active regression suite |
| `STUB-215` | `Restore` | `High` | `S` | No | Excluded E2E case T2-F17-02 (F17) missing from active regression suite |
| `STUB-216` | `Restore` | `High` | `M` | No | Excluded E2E case T3-13 (F13,F14) missing from active regression suite |
| `STUB-217` | `Restore` | `High` | `M` | No | Excluded E2E case T4-09 (F01..F17) missing from active regression suite |
| `STUB-219` | `Wire` | `Medium` | `S` | No | `src/Makefile` tolerates 222 compiler warnings (incl. `act_move.c` misleading-indentation) and lacks a `test` target |
| `STUB-220` | `Remove` | `Medium` | `S` | No | Excluded E2E case T1-F04-03 (F04) missing from active regression suite |
| `STUB-221` | `Restore` | `Medium` | `S` | No | Excluded E2E case T1-F08-02 (F08) missing from active regression suite |
| `STUB-222` | `Restore` | `Medium` | `S` | No | Excluded E2E case T2-F11-02 (F11) missing from active regression suite |
| `STUB-223` | `Restore` | `Medium` | `S` | No | Excluded E2E case T2-F11-03 (F11) missing from active regression suite |
| `STUB-224` | `Restore` | `Medium` | `S` | No | Excluded E2E case T2-F12-04 (F12) missing from active regression suite |
| `STUB-225` | `Restore` | `Medium` | `S` | No | Excluded E2E case T2-F14-05 (F14) missing from active regression suite |
| `STUB-226` | `Restore` | `Medium` | `S` | No | Excluded E2E case T2-F16-01 (F16) missing from active regression suite |
| `STUB-227` | `Restore` | `Medium` | `S` | No | Excluded E2E case T2-F16-04 (F16) missing from active regression suite |
| `STUB-228` | `Restore` | `Medium` | `S` | No | Excluded E2E case T2-F16-05 (F16) missing from active regression suite |
| `STUB-229` | `Restore` | `Medium` | `S` | No | Excluded E2E case T2-F17-06 (F17) missing from active regression suite |
| `STUB-230` | `Restore` | `Medium` | `S` | No | Excluded E2E case T2-F18-03 (F18) missing from active regression suite |
| `STUB-231` | `Wire` | `Low` | `S` | No | `bin/startup` executes ASan/UBSan-instrumented `swrip` without configuring `ASAN_OPTIONS`/`LSAN_OPTIONS` |
| `STUB-232` | `Wire` | `Low` | `S` | No | `TEST_READY.md` drifts from `manifest.py` (claims 230 active cases vs 200 and mislabels `T1-F15-02`/`T2-F15-04` as Shop Daytime Tests) |
| `STUB-233` | `Implement` | `Low` | `S` | No | All 6 `tests/e2e/tiers/tier*.py` module docstrings state stale pre-exclusion test counts (`230` total) and `tier3_pairwise.py:1` has UTF-8 mojibake |

## 2.2 Wave S2 (110 Findings)

### S2-A: Core Tables, Gameplay, Skills.dat & Space Completion (34 Findings, 23 Design-Confirm)
- **Exclusive Primary Files (14 files):** `src/act_obj.c`, `src/const.c`, `src/db.c`, `src/fight.c`, `src/magic.c`, `src/misc.c`, `src/mud.h`, `src/save.c`, `src/skills.c`, `src/space.c`, `src/swskills.c`, `src/tables.c`, `src/templateparse.c`, `system/skills.dat`
- **Secondary / Cross-Shard Coordinated Files (4 files):** `area/help.are`, `src/build.c`, `src/shops.c`, `system/commands.dat`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-004` | `Remove` | `High` | `M` | Yes | Complete retirement of half-removed AUD-102 wilderness flags and map stubs |
| `STUB-005` | `Remove` | `Medium` | `S` | Yes | Retire commented-out load_production/load_depletion/load_supply stubs and dead area cargo arrays |
| `STUB-006` | `Remove` | `Medium` | `S` | Yes | Clean up no-op set_alarm(), empty call_to_stop(), and raw stderr DEBUG prints in save.c |
| `STUB-007` | `Implement` | `Medium` | `S` | No | Remove SKILL_MAX sentinel from skill_tname[] and make tables.c .dat writes atomic |
| `STUB-008` | `Remove` | `Medium` | `S` | Yes | Remove or calibrate unfinished lck_app[26] and all-zero frc_app[26] attribute tables |
| `STUB-009` | `Remove` | `Medium` | `S` | Yes | Clean up npc_race -NPC placeholders and 31 dummy r60..r90 slots in const.c |
| `STUB-010` | `Remove` | `Low` | `S` | No | Remove dead entity struct fields (special_skills, openedtourney, mobthac0, rent) |
| `STUB-011` | `Remove` | `Low` | `S` | No | Remove stale/undefined mud.h prototypes, duplicate declarations, #if 0, and phantom file headers |
| `STUB-012` | `Remove` | `Low` | `S` | No | Remove db.c dead no-ops: tail_chain(), fake 'Initializing request pipe' log, and duplicate RANGES branch |
| `STUB-013` | `Wire` | `Low` | `S` | Yes | Wire or prune implemented builder commands do_vnums and do_newzones missing from system/commands.dat |
| `STUB-014` | `Remove` | `Low` | `S` | No | Remove dead orphan write_char_mobile/read_char_mobile (and leaked fread_mobile result) in save.c |
| `STUB-015` | `Remove` | `Low` | `S` | No | Remove commented attack_table[13], dead SKILL/SLOT/LI macros, and duplicate 'stab' in const.c |
| `STUB-098` | `Wire` | `Medium` | `M` | Yes | Wire 15 dormant Force-compatible spell_* powers into system/skills.dat |
| `STUB-099` | `Implement` | `Medium` | `S` | Yes | Implement PC target affect stripping in spell_dispel_magic |
| `STUB-100` | `Wire` | `Medium` | `S` | Yes | Fix ITEM_BOOK check and mortal gating on do_study |
| `STUB-101` | `Implement` | `Medium` | `S` | Yes | Fix do_bind silent return and unreachable NPC handling in aff_paralysis |
| `STUB-102` | `Implement` | `Medium` | `M` | Yes | Unify or separate do_disguise/cloak and integrate ITEM_DISGUISE crafting |
| `STUB-103` | `Implement` | `Medium` | `S` | Yes | Add AFF_ICESHIELD retaliation and remove duplicate check in one_hit |
| `STUB-104` | `Wire` | `Medium` | `S` | Yes | Fix swapped punch/stun wiring between skills.dat and commands.dat |
| `STUB-105` | `Wire` | `Medium` | `S` | Yes | Unlock 5 mortal-gated live skills/spells in system/skills.dat |
| `STUB-106` | `Implement` | `Low` | `S` | Yes | Handle remaining SA_* action arms in spell_obj_inv |
| `STUB-107` | `Wire` | `Low` | `S` | Yes | Wire or clean up remaining Force skill help gaps and check_skill/study alignment |
| `STUB-129` | `Implement` | `High` | `M` | Yes | Re-enable and complete do_aquest request and generate_quest loop |
| `STUB-130` | `Implement` | `Medium` | `S` | Yes | Expand do_auction item_type allowlist and type-specific item inspection |
| `STUB-131` | `Remove` | `Low` | `S` | Yes | Reconcile commented-out COND_FULL/COND_THIRST gates in do_eat and do_drink |
| `STUB-132` | `Implement` | `Low` | `S` | No | Replace do_fill ITEM_MONEY stub and fix silent ITEM_PIPE drop in actiondesc |
| `STUB-148` | `Remove` | `Medium` | `S` | Yes | Historical do_fly/do_bomb removal leaves HEAVY_BOMB dead code while atmospheric flight lives in do_drive |
| `STUB-149` | `Remove` | `Medium` | `S` | Yes | Retired do_upgradeship/do_degradeship leaves upgradeblock, alarm, and stale help entries stranded |
| `STUB-150` | `Implement` | `Medium` | `M` | Yes | Non-landed ship flight vectors, hyperspace jumps, and runtime state are not persisted across reboot |
| `STUB-151` | `Implement` | `Medium` | `S` | No | do_setship, do_setspaceobject, and do_copyship exhibit usage drift, missing saves, and unsafe copy skips |
| `STUB-153` | `Implement` | `Low` | `S` | No | templateparse.c omits DIR_SOMEWHERE, ignores ExtraDesc/Mudprogs, leaves cockpitroom commented, and misdocuments dirs |
| `STUB-154` | `Remove` | `Low` | `S` | Yes | Unwired or write-only ship and spaceobject fields (trackers, destin, crash, caughtsmugcargo, autospeed, inorbitof) |
| `STUB-155` | `Remove` | `Low` | `S` | No | Dead space enums (SECT_SPACE, SHIP_REFUEL, SHIP_FLYING) and orphaned print_distance_ship malloc helper |
| `STUB-194` | `Implement` | `Low` | `S` | No | Align AQUEST/QUEST and shop/repair help references with live code |

### S2-B: Net/GMCP, OLC2 Parity & Tick/MUDProg Completion (26 Findings, 11 Design-Confirm)
- **Exclusive Primary Files (14 files):** `src/act_comm.c`, `src/boards.c`, `src/build.c`, `src/comm.c`, `src/gmcp.c`, `src/handler.c`, `src/interp.c`, `src/mud_comm.c`, `src/mud_prog.c`, `src/olc.c`, `src/olc.h`, `src/olc2.c`, `src/reset.c`, `src/update.c`
- **Secondary / Cross-Shard Coordinated Files (5 files):** `area/help.are`, `src/craft.c`, `src/db.c`, `src/misc.c`, `src/mud.h`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-023` | `Implement` | `Medium` | `S` | No | Implement numeric start offset for mail list and fix mail vote/trust guards in do_note |
| `STUB-024` | `Implement` | `Medium` | `L` | Yes | Expand gmcp.c packages beyond initial Core/4-package subset and drop dead comments |
| `STUB-025` | `Wire` | `Medium` | `M` | Yes | Fix TELOPT_MSSP registration, remove dead TS_DO ECHO/NAWS arms, and wire TTYPE capability flags |
| `STUB-026` | `Implement` | `Medium` | `S` | Yes | Replace hourly player_count and placeholder MSSP metadata in send_mssp() |
| `STUB-027` | `Wire` | `Medium` | `S` | No | Fix OLC/craft/alias hook ordering, raw argument in SUB_CRAFT_MENU, and dead code in interp.c |
| `STUB-028` | `Remove` | `Low` | `S` | No | Remove retired pray, council, guild, and order entries from channel_names[] |
| `STUB-029` | `Implement` | `Low` | `S` | No | Display extra_removers in do_bstat |
| `STUB-030` | `Remove` | `Low` | `S` | Yes | Remove dead fork/execl hooks to missing bin/scripts/whocount.pl and daily.sh in cron() |
| `STUB-031` | `Remove` | `Low` | `S` | No | Remove bypassed CON_GET_MSP prompt and 9 unused CON_* connection states |
| `STUB-041` | `Implement` | `Medium` | `M` | Yes | medit exposes non-prototype CHAR_DATA fields (force/max_mana, move/max_move, carry_weight) with no MOB_INDEX_DATA persistence |
| `STUB-042` | `Implement` | `Medium` | `S` | No | oedit schema omits layers (and rent), while legacy do_oset omits value4/value5 and shortcut spicing gaps |
| `STUB-043` | `Implement` | `Medium` | `S` | No | 5 item types (ITEM_RESOURCE..ITEM_SALVAGE) missing from g_olc_item_value_info table |
| `STUB-044` | `Implement` | `Medium` | `S` | Yes | room_olc_save and prototype object_olc_save do nothing (commented-out fold_area) while olc_stop claims 'Changes saved.' |
| `STUB-045` | `Implement` | `Medium` | `S` | No | Missing concurrent editor lock on redit2/oedit/medit/shopset, plus strtoi vnum-0 fallback and dead arg2 locals in do_shopset |
| `STUB-046` | `Implement` | `Medium` | `S` | No | olc room drops arguments, bitset_apply_from_string ignores bad flags if mixed with valid ones, craft_flag_vector_from_string rejects +/- |
| `STUB-047` | `Implement` | `Medium` | `S` | No | Shifted/wrong builder help and error diagnostics in build.c (redit sector table off by 2, exflags no_mob, mset bounds/typo, oset rmaffect silent) |
| `STUB-048` | `Implement` | `Medium` | `S` | No | Support 'B' bitvector resets in reset.c:place_reset |
| `STUB-049` | `Implement` | `Low` | `S` | No | get_room_schema() and do_redit omit room_index_data::home_generation despite #ROOMS 'G' persistence |
| `STUB-050` | `Remove` | `Low` | `S` | No | Dead unreachable help code in olc_room_edit_help and zero-statement no-op object_olc_after_revert / duplicate revert message |
| `STUB-051` | `Implement` | `Low` | `S` | No | CRAFT_INLINE lacks olc_show_craft() (commented out in olc.h) and olc_show_shop() omits 4 repair fields and closes bracket wrongly |
| `STUB-059` | `Implement` | `Low` | `S` | No | cfedit craft_slot_summary and craft_dump_recipe hide slot item_vnum, disabled, and blocked_wear_flags; add slot skips vnum validation |
| `STUB-073` | `Implement` | `High` | `M` | Yes | Implement missing COMMANDO_ABILITY formula in update.c:max_level or retire ability 8 |
| `STUB-074` | `Remove` | `Medium` | `S` | Yes | Complete removal of half-disabled COND_FULL/COND_THIRST branches in gain_condition |
| `STUB-075` | `Remove` | `Medium` | `S` | Yes | Remove dead norecall($n) FALSE stub from mprog_do_ifcheck and help.are |
| `STUB-076` | `Implement` | `Medium` | `S` | Yes | Implement or remove RANDIW_PROG and SPEECHIW_PROG trigger flags |
| `STUB-077` | `Remove` | `Low` | `S` | Yes | Retire inert APPLY_PALM affect slot from builder tables or handle legacy loads cleanly |

### S2-C: World Restoration (Batches A–D, EX_LOCKED, MUDProgs) (25 Findings, 25 Design-Confirm)
- **Exclusive Primary Files (18 files):** `area/Ryloth.are`, `area/corellia.are`, `area/corulag.are`, `area/corus.pt2`, `area/coruscant_streets`, `area/honoghr`, `area/hunter.ships`, `area/hunters.guild`, `area/kashyyyk`, `area/kuatcity.are`, `area/limbo.are`, `area/mall`, `area/mc90`, `area/mosespa.are`, `area/newacad.are`, `area/omni_complex`, `area/quarren.are`, `system/craft_recipes.dat`
- **Secondary / Cross-Shard Coordinated Files (4 files):** `area/grand_towers`, `area/grand_towers_suites`, `area/xfscolony.are`, `src/mud.h`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-055` | `Implement` | `Medium` | `M` | Yes | Author missing help.are topics for 9/18 craft recipes and align Batch D prototypes (#61, #10432, #10433) |
| `STUB-056` | `Wire` | `Low` | `S` | Yes | Ratify shared furniture prototype #61 in limbo.are (Batch D) |
| `STUB-057` | `Implement` | `Low` | `S` | Yes | Populate base weapon stats on prototype forcepike #10432 (Batch D) |
| `STUB-058` | `Wire` | `Low` | `S` | Yes | Confirm ITEM_DISGUISE prototype #10433 stats and wear flags (Batch D) |
| `STUB-166` | `Restore` | `High` | `M` | Yes | Resolve historical exit removals & orphaned Akatamer prose (AUD-246) |
| `STUB-167` | `Remove` | `Medium` | `S` | Yes | Remove duplicate Hapes jewels if rand(0) branch on Koh'shak in Ryloth.are |
| `STUB-168` | `Restore` | `Medium` | `M` | Yes | Restore special Ryll Ale turn-in on Ryloth bartender M#899 (Batch A) |
| `STUB-169` | `Restore` | `Medium` | `M` | Yes | Restore Locke bounty turn-in on Coruscant M#10209 (Batch A) |
| `STUB-170` | `Restore` | `Medium` | `M` | Yes | Restore Riiice stolen disk courier quest on M#10248 (Batch A) |
| `STUB-171` | `Restore` | `Medium` | `M` | Yes | Restore or unify Commander Willard dead-bounty turn-in in hunters.guild (Batch A) |
| `STUB-172` | `Restore` | `Medium` | `M` | Yes | Restore missing bounty turn-in branch for VNUM 3202 in hunters.guild (Batch A) |
| `STUB-173` | `Restore` | `Medium` | `M` | Yes | Restore Queen Mother of Hapes jewel turn-in in kuatcity.are (Batch A) |
| `STUB-174` | `Restore` | `Medium` | `M` | Yes | Restore MC90 Captain package delivery quest on M#6703 (Batch A) |
| `STUB-175` | `Restore` | `Medium` | `M` | Yes | Restore Masoc missing package #22502 delivery in coruscant_streets (Batch B) |
| `STUB-176` | `Restore` | `Medium` | `S` | Yes | Restore 2 unavailable prototype resets in corulag.are (Batch C) |
| `STUB-177` | `Restore` | `Medium` | `M` | Yes | Restore 12 unavailable resets in hunters.guild (Batch C) |
| `STUB-178` | `Restore` | `Medium` | `S` | Yes | Fix 5 remaining active-area MUDProgs disabled with 0% probability and invalid commands (Ryloth.are:632 deduped to S09-031) |
| `STUB-179` | `Restore` | `Medium` | `M` | Yes | Repair 77 EX_LOCKED doors with key -1 across 15 active areas |
| `STUB-180` | `Restore` | `Low` | `S` | Yes | Resolve turkey vs packaged ration #10313 substitution in omni_complex R#101 (Batch B) |
| `STUB-181` | `Restore` | `Low` | `S` | Yes | Restore unavailable weapon reset #28100 in honoghr (Batch C) |
| `STUB-182` | `Restore` | `Low` | `S` | Yes | Restore or retire 3 generic crew resets #204 in hunter.ships (Batch C) |
| `STUB-183` | `Restore` | `Low` | `S` | Yes | Restore unavailable food/drink shop reset #31522 in kashyyyk (Batch C) |
| `STUB-184` | `Restore` | `Low` | `S` | Yes | Restore 4 unavailable resets in area/mall (Batch C) |
| `STUB-185` | `Restore` | `Low` | `S` | Yes | Restore 3 unavailable shop/guard resets in mosespa.are (Batch C) |
| `STUB-186` | `Restore` | `Low` | `S` | Yes | Restore 7 unavailable cook/cell resets in quarren.are (Batch C) |

### S2-D: Help Parity & Documentation Sync (9 Findings, 2 Design-Confirm)
- **Exclusive Primary Files (4 files):** `area/help.are`, `src/act_info.c`, `src/clans.c`, `src/trivia.c`
- **Secondary / Cross-Shard Coordinated Files (8 files):** `src/act_obj.c`, `src/bounty.c`, `src/krearena.c`, `src/misc.c`, `src/olc.c`, `src/olc2.c`, `system/commands.dat`, `system/skills.dat`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-133` | `Implement` | `Low` | `S` | Yes | Fix do_who empty name fallback and remove dead RIS block in do_showstatistic_web |
| `STUB-188` | `Implement` | `Medium` | `S` | No | Author missing area/help.are topics for all 7 live Trivia commands |
| `STUB-189` | `Implement` | `Medium` | `L` | No | Add help.are topics for 142 live commands missing documentation |
| `STUB-190` | `Implement` | `Medium` | `M` | No | Add help.are topics for 57 live skills, spells, and tongues missing documentation |
| `STUB-191` | `Remove` | `Medium` | `M` | No | Fix 44 stale help topics and outdated OLC/CRAFT/BUILD references in area/help.are |
| `STUB-192` | `Implement` | `Medium` | `S` | No | area/help.are OLC syntax drift (olc <mob> vs olc m, typo) and missing help topics for cfedit, cfcreate, olcset, olcshow |
| `STUB-193` | `Implement` | `Low` | `M` | No | Author missing area/help.are entries for 27 live Shard 07 commands |
| `STUB-195` | `Remove` | `Low` | `M` | Yes | Clean up 41 empty-body and 4 explicit unfinished help topics in area/help.are |
| `STUB-196` | `Implement` | `Low` | `S` | No | do_nohelps fixed-width columns concatenate long command, skill, and area names |

### S2-E: Scanners, Probe & Feature E2E Gates (16 Findings, 2 Design-Confirm)
- **Exclusive Primary Files (5 files):** `docs/audit/stubs-e2e/scanners/runtime_stub_probe.py`, `src/space2.c`, `tests/e2e/manifest.py`, `tests/e2e/static_scanners.py`, `tests/e2e/tiers/tier1_f10_18.py`
- **Secondary / Cross-Shard Coordinated Files (10 files):** `area/help.are`, `src/act_comm.c`, `src/act_info.c`, `src/misc.c`, `src/mud_comm.c`, `src/olc.c`, `src/space.c`, `src/templateparse.c`, `tests/e2e/telnet_client.py`, `tests/e2e/tiers/tier2_f10_18.py`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-152` | `Implement` | `Low` | `S` | No | Newspace command argument handling, formatting, and trajectory vector checks have edge bugs |
| `STUB-234` | `Implement` | `High` | `M` | No | `T1-F15-03` masks disabled `aquest request` (`AUD-220`) by manually setting 500 questpoints |
| `STUB-235` | `Wire` | `High` | `M` | Yes | `T1-F17-06` passes trivially on 'Huh?' for `fly`/`bomb`/`upgradeship`/`degradeship` and `T2-F17-01` skips Rebel yard #1900 & transit #226 |
| `STUB-236` | `Implement` | `High` | `M` | No | `static_scanners.py` `live_not_implemented_stubs` misses disabled/unavailable/trivial-return and `#if 0` stubs |
| `STUB-237` | `Wire` | `Medium` | `S` | No | Silent-noop registered commands detected at runtime and ignored by static scanners |
| `STUB-238` | `Implement` | `Medium` | `M` | No | Add context-aware clan/command probe coverage and fix prompt masking on silent fallthroughs |
| `STUB-239` | `Implement` | `Medium` | `M` | Yes | OLC entity coverage incomplete (`olc area/clan/ship/planet/skill/board` unsupported; `hedit` bare opens raw write buffer) |
| `STUB-240` | `Wire` | `Medium` | `S` | No | `T1-F16-03` masks empty shipped `boards/boards.txt` by dynamically calling `makeboard e2ebrd.brd` |
| `STUB-241` | `Wire` | `Medium` | `S` | No | `static_scanners.py` excludes orphaned `do_*`/`spell_*` counts (3/7/51) from `post-remediation` `violation_count` |
| `STUB-242` | `Wire` | `Medium` | `S` | No | `static_scanners.py` ignores unreferenced broken area/ship VNUMs (`XFSCoolony.are`, 350 ship VNUMs, `tz32462.ship`) in `post-remediation` gate |
| `STUB-243` | `Restore` | `Medium` | `M` | No | Excluded E2E case T1-F15-02 (F15) missing from active regression suite |
| `STUB-244` | `Restore` | `Medium` | `M` | No | Excluded E2E case T2-F15-04 (F15) missing from active regression suite |
| `STUB-245` | `Implement` | `Medium` | `M` | No | Newspace module install/remove, cargo economy, transit loops, and template parsing lack automated tests |
| `STUB-246` | `Implement` | `Low` | `M` | No | Server `nohelps` reports large missing help gap and `help` fuzzy fallback masks missing topics |
| `STUB-247` | `Implement` | `Low` | `S` | No | `static_scanners.py` silently skips `disabled` recipes in `system/craft_recipes.dat` |
| `STUB-248` | `Implement` | `Low` | `S` | No | `static_scanners.py` `save_senate`/`load_senate` stub check only inspects empty braces |

## 2.3 Wave S3 (35 Findings)

### S3-A: GameContext, BitSet, Resource Pruning & Comms Cleanup (16 Findings, 9 Design-Confirm)
- **Exclusive Primary Files (8 files):** `src/act_comm.c`, `src/comm.c`, `src/comments.c`, `src/const.c`, `src/craft.c`, `src/craft.h`, `src/id.c`, `src/mud.h`
- **Secondary / Cross-Shard Coordinated Files (8 files):** `src/build.c`, `src/db.c`, `src/hashstr.c`, `src/interp.c`, `src/olc2.c`, `src/save.c`, `src/tables.c`, `system/craft_recipes.dat`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-016` | `Implement` | `High` | `L` | No | Finish AUD-303 GameContext encapsulation of global world, persistence, table, and string-hash state |
| `STUB-017` | `Implement` | `Medium` | `L` | No | Complete remaining integer-bitmask to FLAG_SET BitSet migrations documented in mud.h |
| `STUB-018` | `Implement` | `Medium` | `S` | Yes | Reconcile race_table language mismatches (Dug/Gran/Selonian/LANG_DROID) and Firrerreo mana comment drift |
| `STUB-019` | `Remove` | `Low` | `S` | Yes | Clean up unused EX_SWIM and EX_RES1..4 exit constants (retaining WEAR_RESERVED ABI guard) |
| `STUB-032` | `Remove` | `Medium` | `M` | Yes | Finish GameContext descriptor propagation and remove deprecated/dead helpers in comm.c |
| `STUB-033` | `Remove` | `Low` | `S` | Yes | Remove broken RIPscrip terminal command (do_rip) referencing missing system/mudrip.rip |
| `STUB-034` | `Remove` | `Low` | `S` | No | Update stale 'cast identify' hint in do_ide and remove dead commented blocks in act_comm.c |
| `STUB-035` | `Implement` | `Low` | `M` | Yes | Support offline comment targets, fix SUB_WRITING_NOTE mismatch recovery, and remove #ifdef NOTDEFD in comments.c |
| `STUB-036` | `Remove` | `Low` | `S` | No | Remove unused IDENT system buffer and dead commented workaround() in id.c |
| `STUB-060` | `Remove` | `High` | `L` | Yes | Unimplemented Resource/Gathering taxonomy (RESCLASS/RESRARITY/RST) and undefined resource_*_names externs across mud.h/db.c/build.c/olc2.c |
| `STUB-061` | `Implement` | `Medium` | `S` | Yes | Crafting wearloc lacks blocked-wear guards on armor/jewelry/container/comlink and silently falls back to ITEM_WEAR_BODY |
| `STUB-062` | `Implement` | `Medium` | `S` | No | do_craft_build hardcodes magic substate 1, leaves custom_name/extra_arg uncleared, leaks mutating cmds to abort, and fails 1% at skill 100 |
| `STUB-063` | `Implement` | `Medium` | `M` | No | Craft UX & loader gaps: craft_show_session hides slot types/vnums/items, list/select name mismatch, silent loader fallbacks, 2/18 hardcoded fallback |
| `STUB-064` | `Remove` | `Low` | `S` | No | Unused CraftAffectTarget enum in craft.h |
| `STUB-135` | `Remove` | `Medium` | `M` | Yes | 23+ declared ITEM_* types (stungrenade, trackingdevice, lockpick, fantasy bows/runes) have zero gameplay handlers |
| `STUB-156` | `Remove` | `Low` | `S` | Yes | Remove unused ship_data spaceobject/tracker fields and orphaned tracker_data struct |

### S3-B: Craft UX, Grub, Combat ATCK/DFND & Clans/Jails (11 Findings, 7 Design-Confirm)
- **Exclusive Primary Files (8 files):** `clans/clan.lst`, `src/build.c`, `src/clans.c`, `src/fight.c`, `src/grub.c`, `src/magic.c`, `src/special.c`, `system/herbs.dat`
- **Secondary / Cross-Shard Coordinated Files (4 files):** `clans/empire.clan`, `clans/hunters-guild.clan`, `src/mud.h`, `system/skills.dat`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-052` | `Remove` | `Low` | `S` | No | Legacy build.c carries dead commented-out SUB_REPEATCMD blocks and uncalled redit ex_* interactive exit stubs |
| `STUB-078` | `Implement` | `Medium` | `M` | No | Implement SWR pfile backing and lookup tables for do_grub |
| `STUB-079` | `Implement` | `Low` | `S` | No | Expand ogrub item type and affect tables for all 104 SWR ITEM_* types |
| `STUB-108` | `Implement` | `Medium` | `L` | Yes | Handle remaining 28 ATCK_* and 18 DFND_* mob combat flags in fight.c |
| `STUB-109` | `Implement` | `Medium` | `M` | Yes | Fix missing/zero ROOM_JAIL_* VNUMs and PLANET_CORUSCANT gap in spec_police / spec_police_jail |
| `STUB-110` | `Wire` | `Low` | `S` | Yes | Un-gate process_spell_components or provide Force focus item #43 |
| `STUB-111` | `Restore` | `Low` | `S` | No | Retain and verify raw_kill questmob completion hook against restored AUD-220 quest system |
| `STUB-112` | `Implement` | `Low` | `S` | Yes | Implement spec_questmaster behavior or wire marker mob for AUD-220 |
| `STUB-113` | `Implement` | `Low` | `M` | Yes | Populate world ITEM_PIPE/ITEM_HERB prototypes and fix pipeweed in system/herbs.dat |
| `STUB-134` | `Restore` | `Medium` | `S` | Yes | Configure clan enlist rooms and reconcile Rebel Alliance / Imperial recruitment |
| `STUB-136` | `Remove` | `Low` | `S` | Yes | Remove orphaned first_senator/last_senator and first_guard/last_guard globals |

### S3-C: World Void/Prototype Cleanup & Remaining Area Polish (1 Findings, 1 Design-Confirm)
- **Exclusive Primary Files (1 files):** `area/byss.jail`
- **Secondary / Cross-Shard Coordinated Files (3 files):** `area/kashyyyk`, `area/space.are`, `area/xfscolony.are`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-187` | `Remove` | `Medium` | `L` | Yes | Resolve void/placeholder rooms, byss.jail stub area, and active BV30 prototype flags |

### S3-D: Manuals, README & System Config Hygiene (3 Findings, 1 Design-Confirm)
- **Exclusive Primary Files (3 files):** `README.md`, `doc/class.txt`, `system/sysdata.dat`
- **Secondary / Cross-Shard Coordinated Files (8 files):** `doc/act.txt`, `doc/area.txt`, `doc/command.txt`, `doc/olc.txt`, `doc/player.txt`, `player/d/Darrik`, `system/log.txt`, `system/mudtitle.ans`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-197` | `Implement` | `Medium` | `M` | No | Update or archive stale Merc 2.1 / SMAUG 1.0 docs across doc/* |
| `STUB-198` | `Remove` | `Low` | `S` | Yes | Clean stale 2000-2001 runtime files in system/* and legacy Darrik pfile fields |
| `STUB-199` | `Implement` | `Low` | `S` | No | Update README.md for retired wilderness, OLC cfedit, and WSL build/test workflow |

### S3-E: Build Cleanup & Strict Const/GMCP E2E (4 Findings, 2 Design-Confirm)
- **Exclusive Primary Files (4 files):** `src/Makefile-win`, `tests/e2e/static_scanners.py`, `tests/e2e/tiers/tier1_f01_09.py`, `tests/e2e/tiers/tier2_f10_18.py`
- **Secondary / Cross-Shard Coordinated Files (3 files):** `src/gmcp.c`, `src/magic.c`, `tests/e2e/manifest.py`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-249` | `Implement` | `Medium` | `M` | No | Missing automated test coverage for OLC2/foldarea silent data-loss seams, direction bypass, and craft safety guards |
| `STUB-250` | `Implement` | `Low` | `M` | Yes | Runtime GMCP probe observes `Core/Char/Room` only; `Comm/Ship/Group/IRE.Misc` unemitted & `feel` unknown falls back to 'We didn't create that yet...' |
| `STUB-251` | `Remove` | `Low` | `S` | Yes | `src/Makefile-win` remains a retired 6-line abort/passthrough shim referenced by stale docs |
| `STUB-252` | `Wire` | `Low` | `S` | No | `static_scanners.py` tolerates 204 `nonmutating_do_const_call_sites` in `const_and_format_audit` |

## 2.4 Wave S4 (1 Findings)

### S4-A: Full OLC2 Schema Expansion (9 Remaining Domains) (1 Findings, 1 Design-Confirm)
- **Exclusive Primary Files (1 files):** `src/olc.c`
- **Secondary / Cross-Shard Coordinated Files (2 files):** `src/build.c`, `src/olc2.c`

| ID | Action | Impact | Effort | Design Confirm | Title |
|---|---|---|---|---|---|
| `STUB-053` | `Implement` | `High` | `L` | Yes | OLC2 entity coverage covers only 5 of 14 buildable entity types (9 subsystems lack schema editors) |

---

## 3. Design Confirmations Needed (109 Items — Concrete Proposed Defaults)

Every `needs_design_confirm: true` finding below already has a concrete `Implement`/`Wire`/`Restore`/`Remove` action and proposed default `fix_spec` scheduled into Waves `S1`–`S4`. Confirming or overriding any row updates the target behavior without ever deferring the work.

| ID | Wave | Subsystem | Proposed Action | Title | Proposed Default Spec |
|---|---|---|---|---|---|
| `STUB-004` | `Wave S2` | Core Engine, DB & Persistence | `Remove` | Complete retirement of half-removed AUD-102 wilderness flags and map stubs | Delete PULSE_WILD, MAP_INDEX_DATA, first_map, get_map_index(), init_maps(), and db.c:819 commented call; replace ROOM_WILD* (32..35) and EX_WILDERNESS (BV27) with explicit _RESERVED slots in mud.h/tables/flag parsers only if binary/numeric compatibility is required, otherwise retire them alongside unused 'M' map lines after mapper confirmation. |
| `STUB-005` | `Wave S2` | Core Engine, DB & Persistence | `Remove` | Retire commented-out load_production/load_depletion/load_supply stubs and dead area cargo arrays | Proposed default: remove load_production/load_depletion/load_supply, db.c:7063-7065 dispatch branches, area_data::production/depletion/supply (mud.h:3951-3953), area_update supply logic (db.c:2796-2799), do_astat/do_aset cargo arrays (build.c:8193,8495), and legacy area-supply ITEM_CARGO math in shops.c:629-649,735,941-978 (unless area-level cargo trading is restored with #PRODUCTION/#DEPLETION/#SUPPLY serialization in fold_area_file and db.c). |
| `STUB-006` | `Wave S2` | Core Engine, DB & Persistence | `Remove` | Clean up no-op set_alarm(), empty call_to_stop(), and raw stderr DEBUG prints in save.c | Delete call_to_stop() across save.c/db.c/mud.h and remove the 4 fprintf(stderr,"DEBUG: ...") lines in fread_char; for set_alarm(), either restore POSIX alarm() behind #ifndef _WIN32 (for Unix hang protection) or remove the dead watchdog and its 17 comm.c calls. |
| `STUB-008` | `Wave S2` | Core Engine, DB & Persistence | `Remove` | Remove or calibrate unfinished lck_app[26] and all-zero frc_app[26] attribute tables | Remove lck_app, frc_app, lck_app_type, and frc_app_type from const.c and mud.h (lines 1286-1294,5209-5210), unless design elects to calibrate positive Luck/Force bonus progressions and wire them into Force/crit/loot rolls. |
| `STUB-009` | `Wave S2` | Core Engine, DB & Persistence | `Remove` | Clean up npc_race -NPC placeholders and 31 dummy r60..r90 slots in const.c | Scan area/*.are mobs for race indices >= 60 and indices 43/59; replace unused r60..r90 slots by shrinking MAX_NPC_RACE to 60 (or naming real Star Wars species if mobs reference them) and unify Gand-NPC/Noghri-NPC labels. |
| `STUB-013` | `Wave S2` | Core Engine, DB & Persistence | `Wire` | Wire or prune implemented builder commands do_vnums and do_newzones missing from system/commands.dat | Add vnums and newzones immortal command entries (plus help.are entries) to system/commands.dat, or remove do_vnums/do_newzones from db.c, tables.c, and mud.h if superseded by vassign and zones. |
| `STUB-018` | `Wave S3` | Core Engine, DB & Persistence | `Implement` | Reconcile race_table language mismatches (Dug/Gran/Selonian/LANG_DROID) and Firrerreo mana comment drift | Update the Firrerreo comment at const.c:112 to +1000 (or change mana bonus to +1500 per design) and assign racial/droid languages consistently once design confirms whether Dug/Gran/Selonian/Droid races should switch from LANG_HUTT/LANG_COMMON/LANG_BINARY. |
| `STUB-019` | `Wave S3` | Core Engine, DB & Persistence | `Remove` | Clean up unused EX_SWIM and EX_RES1..4 exit constants (retaining WEAR_RESERVED ABI guard) | Remove unused EX_SWIM and EX_RES1..EX_RES4 from mud.h:3150-3161 (preserving bit-position slots in ex_flags[] at build.c:113 only if persisted .are exit bit indices depend on them); leave WEAR_RESERVED=24 intact as an ABI compatibility guard. |
| `STUB-020` | `Wave S1` | Networking, Telnet, GMCP & Comms | `Restore` | Populate empty boards/boards.txt manifest for 38 placed world board/mail terminals | Populate boards/boards.txt with entries for placed VNUMs: mail.brd (Vnum 38, Type 1 BOARD_MAIL, Read 0, Post 0, Remove 103, Max_posts 100), suggestions.brd (Vnum 90, Type 0, Read 0, Post 0, Remove 103), multiplay.brd (Vnum 106, Type 0, Read 103, Post 103, Remove 104), xfs_msg.brd (Vnum 1804, Type 0, Read 0, Post 0, Remove 103), hunters.brd (Vnum 6615, Type 0, Read 0, Post 0, Remove 103), mall_ideas.brd (Vnum 7312, Type 0, Read 0, Post 0, Remove 103), academy.brd (Vnum 10414, Type 0, Read 0, Post 0, Remove 103), detention.brd (Vnum 11601, Type 0, Read 102, Post 102, Remove 104), and galactic_net.brd (Vnum 32201, Type 0, Read 0, Post 0, Remove 103). |
| `STUB-021` | `Wave S1` | Networking, Telnet, GMCP & Comms | `Wire` | Wire CHANNEL_MUSIC and CHANNEL_QUEST into channel_table[] | Add CHANNEL_MUSIC (name "music", color AT_GOSSIP, no_scramble=false, use_drunk=true, uses_verb=true, self_fmt="You %s in %s, '%s'\n", other_fmt="$n %ss in $l, '$t'") and CHANNEL_QUEST (name "quest", color AT_GOSSIP, no_scramble=true, prefix_fmt="&z&Y(&WQuest&Y)&W", other_fmt="$n&Y: $t", use_act_to_char=true) rows to channel_table[] in src/act_comm.c. |
| `STUB-024` | `Wave S2` | Networking, Telnet, GMCP & Comms | `Implement` | Expand gmcp.c packages beyond initial Core/4-package subset and drop dead comments | Add area, sector, and exits map to build_room_info/gmcp_evt_room_change; add Char.Affects, Combat.Target, and Ship.Status emitters gated by gmcp_is_subscribed; register Core.Goodbye in gmcp_modules[]; remove commented calls at gmcp.c:896,920 (and unused gmcp_subs in mud.h). |
| `STUB-025` | `Wave S2` | Networking, Telnet, GMCP & Comms | `Wire` | Fix TELOPT_MSSP registration, remove dead TS_DO ECHO/NAWS arms, and wire TTYPE capability flags | Add TELOPT_MSSP cases to telopt() and is_known_telopt() in src/comm.c; remove dead TELPOLICY_ACCEPT arms for TELOPT_ECHO and TELOPT_NAWS in TS_DO (lines 1894-1904, 1958-1964); wire TTYPE terminal_type/client_name/supports_utf8/supports_ansi into descriptor defaults/diagnostics (or remove unused 256color/truecolor flags if 16-color SGR remains standard). |
| `STUB-026` | `Wave S2` | Networking, Telnet, GMCP & Comms | `Implement` | Replace hourly player_count and placeholder MSSP metadata in send_mssp() | Compute live online player count directly in send_mssp() from active descriptors (CON_PLAYING/CON_EDITING); read NAME from sysdata->mud_name; confirm and configure STATUS, CREATED, HOSTNAME, WEBSITE, and CONTACT fields. |
| `STUB-030` | `Wave S2` | Networking, Telnet, GMCP & Comms | `Remove` | Remove dead fork/execl hooks to missing bin/scripts/whocount.pl and daily.sh in cron() | Remove the fork/execl calls to ../bin/scripts/whocount.pl and ../bin/scripts/daily.sh from whocount() and cron() in src/comm.c. |
| `STUB-032` | `Wave S3` | Networking, Telnet, GMCP & Comms | `Remove` | Finish GameContext descriptor propagation and remove deprecated/dead helpers in comm.c | Ensure all descriptor/char/switch constructors assign GameContext* at creation and delete comm.c:645-653; set d->hostip in new_descriptor() (or remove hostip); delete write_to_descriptor_depreciated, dump_bytes, getcolor, send_eor, looks_preformatted, #ifdef DNS_SLAVE, #ifdef MALLOC_DEBUG, duplicate new_descriptor resets, and (subject to confirmation) control2/conclient/conjava listeners. |
| `STUB-033` | `Wave S3` | Networking, Telnet, GMCP & Comms | `Remove` | Remove broken RIPscrip terminal command (do_rip) referencing missing system/mudrip.rip | Remove do_rip, send_rip_screen, and send_rip_title from src/act_comm.c along with their mud.h/tables.c/commands.dat/help.are bindings and RIPSCREEN_FILE/RIPTITLE_FILE macros (or restore system/mudrip.rip and PLR_RIP if RIP support is desired). |
| `STUB-035` | `Wave S3` | Networking, Telnet, GMCP & Comms | `Implement` | Support offline comment targets, fix SUB_WRITING_NOTE mismatch recovery, and remove #ifdef NOTDEFD in comments.c | Add offline pfile load/save support for do_comment list/read/post/remove (or confirm online-only policy with staff loadup); call stop_editing(ch) and log a bug on SUB_WRITING_NOTE mismatch at comments.c:169-170; remove the dead #ifdef NOTDEFD block at comments.c:414-433. |
| `STUB-041` | `Wave S2` | OLC Engine & World Building | `Implement` | medit exposes non-prototype CHAR_DATA fields (force/max_mana, move/max_move, carry_weight) with no MOB_INDEX_DATA persistence | Either gate force/move/carry_weight in get_mobile_schema() behind instance-only editing (hide/reject in prototype mode and compute carry_weight from inventory), or add persistent prototype overrides to MOB_INDEX_DATA + fold_area_file/load_mobiles if custom NPC mana/move pools are desired. |
| `STUB-044` | `Wave S2` | OLC Engine & World Building | `Implement` | room_olc_save and prototype object_olc_save do nothing (commented-out fold_area) while olc_stop claims 'Changes saved.' | Standardize OLC2 disk persistence across all area-backed entities: either warn uniformly on room/object/mob/shop prototype save that changes are in-memory until foldarea/savearea (matching mobile_olc_save/shop_olc_save) or auto-save prototype areas via fold_area_file behind an explicit flag. |
| `STUB-053` | `Wave S4` | OLC Engine & World Building | `Implement` | OLC2 entity coverage covers only 5 of 14 buildable entity types (9 subsystems lack schema editors) | Define OlcField schemas and OlcOps adapters (clone/commit/revert/save/help) in olc2.c for areas (AREA_DATA) and resets first, then mudprogs, clans, planets, ships, skills, commands, and helps, registering subcommands under olc_dispatch_entry_command in src/olc.c. |
| `STUB-055` | `Wave S2` | Crafting & Resource System | `Implement` | Author missing help.are topics for 9/18 craft recipes and align Batch D prototypes (#61, #10432, #10433) | Author help.are entries for all 9 undocumented craft recipes, and apply the confirmed Batch D prototype decision from S09-025..027 (proposed default: keep shared create_proto #61 for chair/couch and populate stats on #10432/#10433, or replace with dedicated non-academy templates). |
| `STUB-056` | `Wave S2` | Crafting & Resource System | `Wire` | Ratify shared furniture prototype #61 in limbo.are (Batch D) | Unified Batch D decision (reconciling S09-025 vs S4-022): Proposed default — ratify #61 as the shared create_proto template for chair and couch (craft_recipes.dat overwrites name/short/desc/weight/values at build time) and refine its default long desc to 'A handcrafted piece of furniture is here.'; alternative — split into dedicated chair and couch templates in limbo.are. |
| `STUB-057` | `Wave S2` | Crafting & Resource System | `Implement` | Populate base weapon stats on prototype forcepike #10432 (Batch D) | Unified Batch D decision (reconciling S09-026 vs S4-022): Proposed default — set fallback weapon values '12 1 6 11' (condition 12, 1d6 pierce) and weight 3 on #10432 in area/newacad.are:799-800 matching craft_recipes.dat:122-125 (keeping craft-only acquisition); alternative — move prototype to a dedicated non-academy VNUM. |
| `STUB-058` | `Wave S2` | Crafting & Resource System | `Wire` | Confirm ITEM_DISGUISE prototype #10433 stats and wear flags (Batch D) | Unified Batch D decision (reconciling S09-027 vs S4-022): Proposed default — set fallback values '12 12 0 0' and cost 5000 on ITEM_DISGUISE (type 92) prototype #10433 at area/newacad.are:807-808 matching craft_recipes.dat:573-575; alternative — move prototype to a dedicated non-academy VNUM. |
| `STUB-060` | `Wave S3` | Crafting & Resource System | `Remove` | Unimplemented Resource/Gathering taxonomy (RESCLASS/RESRARITY/RST) and undefined resource_*_names externs across mud.h/db.c/build.c/olc2.c | Proposed default: remove the unlinked resource_class_names/resource_rarity_names/resource_subtype_names externs, RESCLASS_*/RESRARITY_*/RST_*/RST_IS_* taxonomy (mud.h:2701-2882), and ITEM_RESOURCE..ITEM_SALVAGE entries (mud.h:2697, db.c:3020-3024, build.c:331-335) — or, if resource harvesting is scheduled for completion, define the 3 flag_name tables in const.c, add the 5 g_olc_item_value_info rows in olc2.c (S4-007), and implement gathering/refining handlers and craft_recipes.dat slots. |
| `STUB-061` | `Wave S3` | Crafting & Resource System | `Implement` | Crafting wearloc lacks blocked-wear guards on armor/jewelry/container/comlink and silently falls back to ITEM_WEAR_BODY | Populate BlockedWearFlag exclusions (including bit 0 take and invalid equipment slots like wield/hold/disguise) on armor/jewelry/container/comlink in system/craft_recipes.dat, reject 'take' in craft_cmd_set wearloc validation, and fail validation rather than silently defaulting in craft_apply_extra_wearloc. |
| `STUB-073` | `Wave S2` | World Tick, Staff Tools & MUDProg Engine | `Implement` | Implement missing COMMANDO_ABILITY formula in update.c:max_level or retire ability 8 | Add 'if ( ability == COMMANDO_ABILITY )' in src/update.c:max_level() (proposed default: base 100 when main_ability==COMMANDO_ABILITY, 50 for COMBAT_ABILITY, 25 for HUNTING/SMUGGLING, plus perm_str+perm_dex+perm_con and combat racial offsets), remove the COMMANDO_ABILITY skips at act_info.c:4601,4724, and assign commando skills in system/skills.dat (or cleanly remove COMMANDO_ABILITY from mud.h, const.c, comm.c, and update.c). |
| `STUB-074` | `Wave S2` | World Tick, Staff Tools & MUDProg Engine | `Remove` | Complete removal of half-disabled COND_FULL/COND_THIRST branches in gain_condition | Aligned COND_FULL/COND_THIRST decision (with S07-002): Proposed default — Remove the orphaned COND_FULL/COND_THIRST switch cases at src/update.c:687-731 and commented-out blocks (406-412, 452-458, 493-500, 613-634, 656-676, 1440-1452), returning early in gain_condition for COND_FULL/COND_THIRST (alternative: restore hunger/thirst decay and regen penalties across update.c and misc.c). |
| `STUB-075` | `Wave S2` | World Tick, Staff Tools & MUDProg Engine | `Remove` | Remove dead norecall($n) FALSE stub from mprog_do_ifcheck and help.are | Remove the dead 'norecall' ifcheck arm at src/mud_prog.c:889-890 and remove the stale Norecall/Isdevoted entries from area/help.are:5727 (unless ROOM_NO_RECALL is reintroduced). |
| `STUB-076` | `Wave S2` | World Tick, Staff Tools & MUDProg Engine | `Implement` | Implement or remove RANDIW_PROG and SPEECHIW_PROG trigger flags | Add RANDIW_PROG/SPEECHIW_PROG cases to src/mud_comm.c:mprog_type_to_name() and dispatch worn-object random/speech triggers in src/mud_prog.c & src/update.c (or remove RANDIW_PROG/SPEECHIW_PROG from mud.h:7150-7151 and db.c:5727-5728 since 0 areas currently use them). |
| `STUB-077` | `Wave S2` | World Tick, Staff Tools & MUDProg Engine | `Remove` | Retire inert APPLY_PALM affect slot from builder tables or handle legacy loads cleanly | Remove 'palm' from builder-editable a_types (src/build.c:381) and reject APPLY_PALM in affect creation while mapping any legacy numeric 38 on load to APPLY_NONE, or remove APPLY_PALM completely from mud.h:3019, handler.c:949,2859, and player.c:441 if no saved objects/pfiles reference 38. |
| `STUB-080` | `Wave S1` | Force Powers, Skills & Combat | `Implement` | Implement check_illegal_psteal protection in do_steal | In check_illegal_psteal (skills.c:4027), return TRUE when !IS_NPC(victim) and (NOT_AUTHED(victim) \|\| IS_IMMORTAL(victim) \|\| (!IS_NPC(ch) && BV_IS_SET(ch->act, PLR_NICE))). |
| `STUB-081` | `Wave S1` | Force Powers, Skills & Combat | `Remove` | Remove 28 dormant legacy fantasy spell_* functions from magic.c, tables.c, and mud.h | Delete the 28 fantasy spell_* definitions from src/magic.c (including make_poly_mob at magic.c:4460), remove their DECLARE_SPELL_FUN declarations from src/mud.h, remove their entries from skill_function/spell_function/spell_name tables in src/tables.c, and prune orphaned help.are topic 'create water'. |
| `STUB-089` | `Wave S1` | Force Powers, Skills & Combat | `Remove` | Remove empty learn_from_failure no-op and its 35+ dead call sites | Delete learn_from_failure from src/skills.c and src/mud.h and remove its no-op call sites across src/*.c (unless design opts to restore 1-point failure gains). |
| `STUB-091` | `Wave S1` | Force Powers, Skills & Combat | `Remove` | Remove empty death_cry stub and its mud_prog.c call site | Delete death_cry from src/fight.c and src/mud.h, and remove the death_cry(mob) call at src/mud_prog.c:2110 (or restore directional room death cries). |
| `STUB-095` | `Wave S1` | Force Powers, Skills & Combat | `Remove` | Remove 6 inert legacy skill rows (gemcutting, bite, claw, sting, tail, brew) from skills.dat | Remove those 6 #SKILL blocks from system/skills.dat and clean up their unused gsn_* declarations/ASSIGN_GSN/APPLY_BREW references in src/db.c, src/mud.h, and src/handler.c. |
| `STUB-098` | `Wave S2` | Force Powers, Skills & Combat | `Wire` | Wire 15 dormant Force-compatible spell_* powers into system/skills.dat | Add 15 #SKILL Type Spell entries in system/skills.dat (Guild 7) for curse (Slot 304, L25), locate object (Slot 305, L22), pass door (Slot 306, L30), recharge (Slot 308, L25), knock (Slot 309, L20), spiral blast (Slot 310, L65, Align -1001), sonic resonance (Slot 311, L40, Align -1001), mind wrack (Slot 312, L30, Align -1001), mind wrench (Slot 313, L38, Align -1001), revive (Slot 314, L18), galvanic whip (Slot 315, L16, Align -1001), magnetic thrust (Slot 316, L35, Align -1001), quantum spike (Slot 317, L92, Align -1001), black hand (Slot 318, L12, Align -1001), black fist (Slot 319, L32, Align -1001), and replace 'You fail to breathe.' at magic.c:4560 with 'You cannot channel that energy here.'. |
| `STUB-099` | `Wave S2` | Force Powers, Skills & Combat | `Implement` | Implement PC target affect stripping in spell_dispel_magic | Replace the !IS_NPC(victim) stub at magic.c:2469-2473 with safe/PK-validated PC affect removal using affect_remove() on a randomly chosen non-intrinsic affect (preserving racial race_table[victim->race].affected bits) and emitting successful_casting. |
| `STUB-100` | `Wave S2` | Force Powers, Skills & Combat | `Wire` | Fix ITEM_BOOK check and mortal gating on do_study | Add obj->item_type != ITEM_BOOK to the guard at skills.c:4263-4264, set Code do_study in system/skills.dat:2763, and lower study Level in system/commands.dat:4163 from 105 to 1. |
| `STUB-101` | `Wave S2` | Force Powers, Skills & Combat | `Implement` | Fix do_bind silent return and unreachable NPC handling in aff_paralysis | Check if (victim->position != POS_STUNNED) { send_to_char("You will have to stun them first.\n", ch); return; } before deducting alignment/WAIT_STATE at swskills.c:3013, and either allow binding non-exempt NPCs (removing IS_NPC(victim) from :3017) or prune dead IS_NPC(victim) code in aff_paralysis:3048-3053. |
| `STUB-102` | `Wave S2` | Force Powers, Skills & Combat | `Implement` | Unify or separate do_disguise/cloak and integrate ITEM_DISGUISE crafting | Give 'cloak' a dedicated do_cloak Force-skill or pass distinct command context so Force cloak trains gsn_cloak, and update do_disguise to either require/consume an equipped/carried ITEM_DISGUISE or use ITEM_DISGUISE objects directly to set DISGUISE(ch). |
| `STUB-103` | `Wave S2` | Force Powers, Skills & Combat | `Implement` | Add AFF_ICESHIELD retaliation and remove duplicate check in one_hit | Remove the duplicate retcode check at fight.c:1158-1159 and add an AFF_ICESHIELD retaliation block using off_shld_lvl(victim, ch) to deal cold spell damage (e.g. cold RIS_COLD hit or spell_chill_touch/frost effect). |
| `STUB-104` | `Wave S2` | Force Powers, Skills & Combat | `Wire` | Fix swapped punch/stun wiring between skills.dat and commands.dat | Set Code do_punch on 'punch' in system/skills.dat:2387 (and register 'punch' -> do_punch at Level 1 in system/commands.dat), set Code do_stun and Guild 0 (Minlevel 55) on 'stun' in system/skills.dat:2775, and lower 'stun' Level in system/commands.dat:4100 from 101 to 1. |
| `STUB-105` | `Wave S2` | Force Powers, Skills & Combat | `Wire` | Unlock 5 mortal-gated live skills/spells in system/skills.dat | Update system/skills.dat: makefurniture Minlevel 30; slicing Guild 2, Minlevel 45; fake signal Minlevel 60; aqua breath Guild 7, Minlevel 20; dispel dark Minlevel 40. |
| `STUB-106` | `Wave S2` | Force Powers, Skills & Combat | `Implement` | Handle remaining SA_* action arms in spell_obj_inv | Return rSPELL_FAILED (with bug() log for unsupported SA_* combinations) on unhandled SA_DESTROY/SA_RESIST/SA_SUSCEPT/SA_CHANGE/SD_FIRE paths in spell_obj_inv so misconfigured spell_smaug object spells fail cleanly instead of awarding Force XP. |
| `STUB-107` | `Wave S2` | Force Powers, Skills & Combat | `Wire` | Wire or clean up remaining Force skill help gaps and check_skill/study alignment | Confirm whether 'create fire' should keep its legacy name or be renamed/aliased to 'energy absorb' (updating help.are and area/ references), clear 'Dice none~', and clarify SP_MINOR Flags 512 handling in spell_affect. |
| `STUB-108` | `Wave S3` | Force Powers, Skills & Combat | `Implement` | Handle remaining 28 ATCK_* and 18 DFND_* mob combat flags in fight.c | Expand one_hit (fight.c:803-830) to sample all set bits in ch->attacks (0..31) and dispatch natural attacks (bite/claw/tail/sting/bash/stun/gouge) and spell attacks (breaths/poison/harm/fireball/colorspray/weaken/spiral_blast) via spell_lookup/do_fun, and add DFND_* healing/buff/iceshield checks in violence_update/damage_optional_fighting (or remove unsupported flags from mud.h/build.c). |
| `STUB-109` | `Wave S3` | Force Powers, Skills & Combat | `Implement` | Fix missing/zero ROOM_JAIL_* VNUMs and PLANET_CORUSCANT gap in spec_police / spec_police_jail | Add PLANET_CORUSCANT case to spec_police (special.c:728), map valid existing jail/detention room VNUMs (or fine fallback when no planet jail room exists) for the remaining planets, and resolve/remove nonexistent VNUMs 29108/21148/21149. |
| `STUB-110` | `Wave S3` | Force Powers, Skills & Combat | `Wire` | Un-gate process_spell_components or provide Force focus item #43 | Set require_spell_components = true in src/magic.c:889 (or remove the gate) and verify Jedi/Sith trainers/shops stock VNUM #43 (limbo.are:940) or replace V@43~ with a Force focus crystal. |
| `STUB-112` | `Wave S3` | Force Powers, Skills & Combat | `Implement` | Implement spec_questmaster behavior or wire marker mob for AUD-220 | Implement periodic quest-available barks/prompts in spec_questmaster (respecting !IS_AWAKE/fighting/in_room) and assign spec_questmaster to the designated questmaster mob in area/ when restoring AUD-220. |
| `STUB-113` | `Wave S3` | Force Powers, Skills & Combat | `Implement` | Populate world ITEM_PIPE/ITEM_HERB prototypes and fix pipeweed in system/herbs.dat | Add pipeweed Target 3, Code spell_smaug, and mild Hitvict/Hitroom flavor (or minor move/mental_state effect) in system/herbs.dat, and author at least one ITEM_PIPE, ITEM_HERB_CON, and ITEM_HERB prototype stocked by a cantina/merchant in active area/. |
| `STUB-114` | `Wave S1` | Gameplay, Quests, Economy & Clans | `Implement` | Replace hardcoded Lck: ?? and Frc: ?? stubs in do_score and do_oldscore | Format %2d with get_curr_lck(ch) and get_curr_frc(ch) in both do_score (player.c:150) and do_oldscore (player.c:523), preserving Frc masking only if design confirms Force stat should stay hidden until FORCE_ABILITY awakening. |
| `STUB-119` | `Wave S1` | Gameplay, Quests, Economy & Clans | `Implement` | Fix do_rembounty silent no-op, remove unused first_bounty globals, and review hunter clan check | Have remove_disintigration return bool and make do_rembounty (src/bounty.c:530-543) validate empty args, missing target, and save failure with clear messages; remove dead first_bounty/last_bounty from src/bounty.c:39-40 and src/mud.h:5331-5332; extend is_bounty_hunter (src/bounty.c:244-251) to match clan->clan_type == CLAN_GUILD in addition to legacy names (confirm if non-hunter guilds exist). |
| `STUB-120` | `Wave S1` | Gameplay, Quests, Economy & Clans | `Implement` | Fix do_score/do_level FORCE_ABILITY > 1 gate, parity gaps vs do_oldscore, and duplicated language loop | Extract a shared show_player_languages() helper (dropping dead IS_NPC branches after player.c:66), add glory/autocred/pdeaths/mdeaths/POS_SHOVE/POS_DRAG parity to do_score, and gate Force Max/Next display cleanly on Force sensitivity (ch->perm_frc > 0 \|\| skill_level[FORCE_ABILITY] >= 1, pending design confirmation). |
| `STUB-124` | `Wave S1` | Gameplay, Quests, Economy & Clans | `Remove` | Remove dead brief variable and stale exit-trap comment in move_char | Proposed default: remove the dead brief variable and branch (src/act_move.c:617,1188-1189) and remove the stale comment at src/act_move.c:999 (or wire check_room_for_traps(ch, trap_door[door]) before moving if directional movement traps are desired). |
| `STUB-129` | `Wave S2` | Gameplay, Quests, Economy & Clans | `Implement` | Re-enable and complete do_aquest request and generate_quest loop | 1) In do_aquest request (src/misc.c:4188-4193), verify !BV_IS_SET(ch->act, PLR_QUESTOR) and ch->nextquest <= 0 (reporting remaining cooldown if > 0) and invoke generate_quest(ch, questman). 2) In generate_quest (src/misc.c:4287-4445), iterate live loaded NPCs in first_char excluding ACT_TRAIN, ACT_PRACTICE, ACT_IMMORTAL, pShop != NULL, ROOM_SAFE, and AFLAG_NOQUEST (uncommenting src/misc.c:4318-4322); replace IS_EVIL-only gate with level-appropriate hostiles; NULL-check get_obj_index(objvnum) before create_object; set BV_SET_BIT(ch->act, PLR_QUESTOR), ch->questgiver = questman, and ch->countdown = number_range(15, 30); update Moongate fantasy/gold text (src/misc.c:4052,4395-4404) to Star Wars credits/lore. 3) Assign spec_questmaster to mission-broker NPCs and replace placeholder #72/#74 items in area/limbo.are (Wave S3). |
| `STUB-130` | `Wave S2` | Gameplay, Quests, Economy & Clans | `Implement` | Expand do_auction item_type allowlist and type-specific item inspection | Proposed default: add ITEM_WEAPON, ITEM_DEVICE, ITEM_TOOLKIT, ITEM_MEDPAC, ITEM_COMLINK, ITEM_AMMO, ITEM_BATTERY, ITEM_SCOPE, ITEM_DISGUISE, ITEM_FIGHTERCOMP, ITEM_MIDCOMP, ITEM_CAPITALCOMP, ITEM_FURNITURE, ITEM_SPICE, ITEM_SALVE, ITEM_DRINK_CON, and ITEM_FOOD to do_auction's switch (src/act_obj.c:3258); add ITEM_WEAPON (damage dice/weapon type), ITEM_DEVICE (charges/spell), ITEM_CONTAINER (capacity), and ship-component inspection cases at src/act_obj.c:3016. |
| `STUB-131` | `Wave S2` | Gameplay, Quests, Economy & Clans | `Remove` | Reconcile commented-out COND_FULL/COND_THIRST gates in do_eat and do_drink | Aligned COND_FULL/COND_THIRST decision (with STUB-S05-009): Proposed default — Remove remaining COND_FULL/COND_THIRST mutations and commented-out survival gates across do_drink, do_eat, fountains, pills, and salves in src/misc.c (1542-1575, 1631-1680, 737, 1718, 1808) so all consumables match update.c; alternative — restore fullness/thirst gain_condition and decay across both misc.c and update.c. |
| `STUB-133` | `Wave S2` | Gameplay, Quests, Economy & Clans | `Implement` | Fix do_who empty name fallback and remove dead RIS block in do_showstatistic_web | Confirm design rule so disguised players (S06-017) keep real name hidden from peers/lower-level characters while non-disguised players who omit their name from pcdata->title still show wch->name in do_who (src/act_info.c:2749-2750,2783); remove the dead commented flag_string block at src/act_info.c:4585-4590. |
| `STUB-134` | `Wave S3` | Gameplay, Quests, Economy & Clans | `Restore` | Configure clan enlist rooms and reconcile Rebel Alliance / Imperial recruitment | Proposed default: add Enlist1 32096 to clans/empire.clan and ROOM_RECRUIT (BV27) to room #32096 in area/space.are; either add rebel-alliance.clan (Type 0, Enlist1 32044) to clans/clan.lst or update #32044's recruiting desk and ROOM_RECRUIT flag if Rebel Alliance is not an active faction; configure Enlist1/Board/Storeroom for hunters-guild.clan. |
| `STUB-135` | `Wave S3` | Gameplay, Quests, Economy & Clans | `Remove` | 23+ declared ITEM_* types (stungrenade, trackingdevice, lockpick, fantasy bows/runes) have zero gameplay handlers | Proposed default: verify area/*.are numeric item_type occurrences first; implement ITEM_STUNGRENADE stun-grenade detonation in update.c/act_obj.c/swskills.c if desired, and retire unused fantasy/stub ITEM_* constants from mud.h, db.c, build.c, olc2.c, and grub.c (retaining _reserved_ indices where area files still store numeric IDs). |
| `STUB-136` | `Wave S3` | Gameplay, Quests, Economy & Clans | `Remove` | Remove orphaned first_senator/last_senator and first_guard/last_guard globals | Remove first_senator/last_senator and SENATE_DATA (plus dead issenator mprog check in src/mud_prog.c:946-955) and remove first_guard/last_guard and GUARD_DATA (plus dead list loops in src/act_wiz.c:5695, src/db.c:6398, src/mud.h) unless planetary guard spawning is approved for implementation. |
| `STUB-137` | `Wave S1` | Space Systems, Transit & Planets | `Wire` | Rebel shipyard #1900 and three non-core shipyards fail ordering due to missing space/*.space dock records | Add a space/*.space orbital dock record (e.g., space/rebel-shipyard.space registered in space/space.lst) with Doca 1900 so Rebel Alliance Shipyard #1900 resolves via spaceobject_from_vnum; confirm with design whether legacy yards #1102, #5993, and #100 should be removed from do_ordership at src/space2.c:3064 or given active rooms with ROOM_CAN_LAND and .space docks. |
| `STUB-138` | `Wave S1` | Space Systems, Transit & Planets | `Restore` | Coruscant turbocar #226 and 5 Serin public shuttle routes are inactive or missing world rooms | With design confirmation on which transit lines should be active: (1) restore rooms 215..226 in Coruscant streets and register space/turbocar.menar1.coruscant in space/ship.lst (or remove update_traffic/turbocar if retired); (2) normalize Owner fields on serin6.ship/filename.ship, prune or restore missing destination dock VNUMs across serin3.ship, serin4.ship, serin6.ship, filename.ship, and serin.odani so each has >=2 valid stops, and add desired routes to space/ship.lst. |
| `STUB-139` | `Wave S1` | Space Systems, Transit & Planets | `Implement` | Cargo search is mortal-blocked, spaceobjects have zero Cargo data, and ship->maxcargo is ignored | Unify cargo capacity on ship->maxcargo (populated by cargo bay modules/templates and enforced in do_loadcargo/do_transfercargo, displayed in do_showship), seed Cargo definitions or boot/periodic randomize_spaceobject_cargo calls across active space/*.space markets, fix do_cargo unreachable search syntax at src/space2.c:3967/4166, lower commands.dat:957 level to mortal gameplay level if cargo trading is enabled, and update area/help.are:942. |
| `STUB-141` | `Wave S1` | Space Systems, Transit & Planets | `Wire` | do_sabotage and do_repair_module are missing from commands.dat, immortal-gated in skills.dat, and have bug()/penalties | Confirm intended skill levels/classes with design, lower repair_module (skills.dat:2408) and sabotage (skills.dat:2433) from 110/120 to reachable mortal levels (and assign an active teacher mob for 206 or wire via commands.dat), remove normal-path bug() logging at src/space2.c:1539, and guard obj->value[0] modification at src/space2.c:4243. |
| `STUB-143` | `Wave S1` | Space Systems, Transit & Planets | `Implement` | build_template_ship initializes zero hull/energy/speed/cargo and do_transship mis-checks CAPITAL_SHIP | Set safe baseline maxhull/hull/maxenergy/realspeed (or enforce pre-launch module readiness check and template base stats) in build_template_ship (src/space2.c:2984-3019), and enforce the exact class/mob predicate matching the error message in do_transship (src/space2.c:1202-1206). |
| `STUB-144` | `Wave S1` | Space Systems, Transit & Planets | `Restore` | 10 of 11 active space/*.space files omit Gravity and none define SPACE_SUN, leaving interdiction/sun evasion dormant | Define canonical Gravity values (and optionally SPACE_SUN entries per starsystem) across active space/*.space files after design balance confirmation, ensuring space_in_range_h interdiction and launch clearance behave consistently. |
| `STUB-145` | `Wave S1` | Space Systems, Transit & Planets | `Restore` | All 8 planets/*.planet files omit BaseValue, Flags, and PopSupport, zeroing planetary taxes and NOCAPTURE | With design sign-off on planet values and capture rules, populate BaseValue, PopSupport, and Flags (including PLANET_NOCAPTURE on core worlds such as coruscant.planet) across all 8 planets/*.planet files. |
| `STUB-146` | `Wave S1` | Space Systems, Transit & Planets | `Remove` | 350 inactive ship files with broken VNUMs, 0-byte tz32462.ship, and malformed space/Wroona remain on disk | Delete 0-byte space/tz32462.ship and prune or relocate the 350 broken-VNUM #SHIP files and broken space/Wroona out of space/ after design sign-off on archival policy; explicitly audit the 247 valid-VNUM inactive ships (especially Trainer/public/clan vessels) and either register approved vessels in space/ship.lst or remove them. |
| `STUB-148` | `Wave S2` | Space Systems, Transit & Planets | `Remove` | Historical do_fly/do_bomb removal leaves HEAVY_BOMB dead code while atmospheric flight lives in do_drive | With design confirmation: either remove HEAVY_BOMB from src/mud.h:1599, new_missile (src/space.c:6467), and do_radar (src/space.c:10373) (and remove any help/skill references if not desired), or implement bomb firing via fire_projectile_weapon/do_fire targeting landed/surface targets; keep atmospheric flight on do_drive. |
| `STUB-149` | `Wave S2` | Space Systems, Transit & Planets | `Remove` | Retired do_upgradeship/do_degradeship leaves upgradeblock, alarm, and stale help entries stranded | Remove dead ship->upgradeblock from ship_data/save_ship_file/fread_ship_internal/do_setship/do_showship (or enforce it in install_module if builders rely on locking ships), wire alarm installation into a module type or remove alarm if unused, and remove/rewrite stale upgradeship/installalarm entries at area/help.are:2085-2086. |
| `STUB-150` | `Wave S2` | Space Systems, Transit & Planets | `Implement` | Non-landed ship flight vectors, hyperspace jumps, and runtime state are not persisted across reboot | Determine with design whether non-mob player ships in realspace/hyperspace should persist coordinates, starsystem, and currspeed or intentionally dock-reset on reboot; if persisted, serialize realspace/location coordinates and starsystem in save_ship_file/fread_ship_internal and honor them in resetship. |
| `STUB-154` | `Wave S2` | Space Systems, Transit & Planets | `Remove` | Unwired or write-only ship and spaceobject fields (trackers, destin, crash, caughtsmugcargo, autospeed, inorbitof) | After confirming whether orbit/smuggling telemetry should surface in status/scan, remove dead fields (crash, caughtsmugcargo, autospeed) from mud.h and save/load routines, and either display ship->inorbitof in do_status/do_info or remove it (trackers/destin handled in S2-009). |
| `STUB-156` | `Wave S3` | Space Systems, Transit & Planets | `Remove` | Remove unused ship_data spaceobject/tracker fields and orphaned tracker_data struct | Remove struct tracker_data, TRACKER_DATA typedef, ship_data::trackers, next_in_spaceobject, prev_in_spaceobject, and destin from mud.h (unless Shard 08 restores homing tracker or orbital-list mechanics). |
| `STUB-158` | `Wave S1` | World Areas, Resets & World MUDProgs | `Wire` | Wire 8 unreachable/disconnected active areas into world navigation graph | 1) Add bidirectional exits between coruscant_streets (#447/#448) and monument.plaza (#26020/#26051). 2) Register space/planets/ships for darkhand (#600, required for Harlef courier), xfscolony (#1800/#1900), dagobah (#8200), hoth (#11206), and mc90 (#6700), or wire shuttle/turbocar stops. 3) Wire questmaze.are (#23500) to a quest portal/NPC or remove from active rotation if event-only. |
| `STUB-160` | `Wave S1` | World Areas, Resets & World MUDProgs | `Remove` | Clean up 18 empty-body MUDProgs across hunters.guild, quarren.are, and Ryloth.are | Remove the 17 empty-body/empty-keyword triggers in quarren.are and Ryloth.are; for hunters.guild:173, implement Hasti Troujow bounty capture turn-in matching :175-'Willard' or remove the empty hook if Hasti is retired. |
| `STUB-161` | `Wave S1` | World Areas, Resets & World MUDProgs | `Remove` | Remove disabled debug speech_prog goober123goober in omni_complex R#122 (Batch B) | Delete lines 515-517 ('> speech_prog goober123goober ~' through '~') from room #122 in area/omni_complex. |
| `STUB-162` | `Wave S1` | World Areas, Resets & World MUDProgs | `Remove` | Remove disabled speech_prog autopilot stub on limbo.are M#40 (Batch B) | Delete '> speech_prog autopilot~' (area/limbo.are:576-578) from M#40 (or replace 'break' with an explanatory 'say' line if M#40 is wired into ship upgrade flows under AUD-306). |
| `STUB-163` | `Wave S1` | World Areas, Resets & World MUDProgs | `Remove` | Remove mispaired Corellian Diktat package trigger on Master Yoda M#50 (Batch B) | Delete the mispaired '> act_prog package.~' block (limbo.are:595-607) from Master Yoda M#50, leaving #10208 delivery exclusively on Corellian Diktat M#10504. |
| `STUB-164` | `Wave S1` | World Areas, Resets & World MUDProgs | `Remove` | Remove broken test MUDProgs on limbo.are Room #10 (Batch B) | Remove both test programs (limbo.are:1475-1486) from R#10 (alternative if keeping R#10 active: fix line 1476 to 'if isimmort($n)' and rename trigger at :1480 to 'speech_prog ration~'). |
| `STUB-166` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Resolve historical exit removals & orphaned Akatamer prose (AUD-246) | Wire a bidirectional city exit into hunters.guild #6600 (proposed: link D2 south from #6600 to an active Coruscant/Kuat street room) and remove the orphaned 'To the east is the land and city of Akatamer' sentence at quarren.are:4675 (keep grand_towers #5064 and mosespa #3301 exits removed). |
| `STUB-167` | `Wave S2` | World Areas, Resets & World MUDProgs | `Remove` | Remove duplicate Hapes jewels if rand(0) branch on Koh'shak in Ryloth.are | Remove the dead if rand(0)..endif branch (Ryloth.are:116-124) and duplicate Hapes speech_prog (Ryloth.are:128-136) on Koh'shak M#822, consolidating the Queen Mother's jewels turn-in on Kuat M#23094 (S09-008). Alternative if Ryloth is kept instead of Kuat: author distinct item VNUM, consume via mpat 10299, and remove drop 250000 credits. |
| `STUB-168` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore special Ryll Ale turn-in on Ryloth bartender M#899 (Batch A) | Author object #2100 ('special ryll ale', ITEM_DRINK_CON, TAKE, weight 2, cost 100) in Ryloth.are (or an approved supplier area), restore 'if ovnuminv(2100) >= 1' at Ryloth.are:419, consume 1 ale via existing 'mpat 10299 drop all'/'mpat 10299 mppurge', pay 5,000 credits + 100,000 smuggling XP once per delivered bottle, and remove line 427. |
| `STUB-169` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore Locke bounty turn-in on Coruscant M#10209 (Batch A) | Author a dedicated corpse object #10219 ('the corpse of Locke', ITEM_TRASH, TAKE, weight 100, matching #10212-#10216 in corus.pt2) and a corresponding Locke target mobile/drop source, replace 'if rand(0)' at corus.pt2:343 with 'if ovnuminv(10219) >= 1', retain 5,000 credits + 5,000 bounty XP payout, and purge consumed corpse in #10299. |
| `STUB-170` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore Riiice stolen disk courier quest on M#10248 (Batch A) | Author object #10598 ('diskstolen stolen disk', 'a stolen data disk', ITEM_TRASH, TAKE, weight 1) in area/corellia.are and reset it on a Corellia bandit NPC/container; restore 'if ovnuminv(10598) >= 1' at corus.pt2:533, consume disk via #10299, award 3,000 credits and proposed 50,000 leadership XP (vs unscaled 1,000,000 at :538). |
| `STUB-171` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore or unify Commander Willard dead-bounty turn-in in hunters.guild (Batch A) | Author object #11113 ('the corpse of Commander Willard', ITEM_TRASH, TAKE, weight 100) and a Commander Willard mobile in hoth.are (or hunters.guild), merge :145 and :175 into a single '> act_prog Willard~' block handling both 'if name($n) == Willard' (15,000 cr / 15,000 XP) and 'if ovnuminv(11113) >= 1' (10,000 cr / 5,000 XP), and remove duplicate 'drop 10000 credits' at :152. |
| `STUB-172` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore missing bounty turn-in branch for VNUM 3202 in hunters.guild (Batch A) | Author object #3202 (proposed: 'the corpse of Wulgren', ITEM_TRASH, TAKE, weight 100, matching #6617:545) with a corresponding mobile drop source, restore 'if ovnuminv(3202) >= 1' at hunters.guild:222, consume corpse via #10299, award 15,000 credits + 16,000 bounty XP, and delete 'drop 20000 credits' at :228. |
| `STUB-173` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore Queen Mother of Hapes jewel turn-in in kuatcity.are (Batch A) | Author object #24611 ('royal jewels queen hapes', 'the Queen Mother's royal jewels', ITEM_TREASURE, TAKE, weight 1) and place it on a high-level royal/vault reset; restore 'if ovnuminv(24611) == 1' at kuatcity.are:288, consume item via #10299, and confirm single payout (proposed 25,000 credits vs original 250,000). |
| `STUB-174` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore MC90 Captain package delivery quest on M#6703 (Batch A) | Author object #21209 ('package mc90 captain', 'a package addressed to the MC90 Captain', ITEM_TRASH, TAKE, weight 2) issued by a Rebel/Riiice quest giver, restore 'if ovnuminv(21209) >= 1' at mc90:89, remove duplicate 'drop 2500 credits' at :93, keep 2,500 credits + 100,000 leadership XP once per consumed package, and pair with active MC90 ship wiring. |
| `STUB-175` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore Masoc missing package #22502 delivery in coruscant_streets (Batch B) | Author object #22502 ('package masoc sealed', 'a sealed package for Masoc', ITEM_TRASH, TAKE, weight 2) with an issuing NPC or courier reset, add 'mpat 10299 mppurge' cleanup (fixing partial 'purge package' at :1104), and confirm the 10,000-credit / 40,000-XP payout. |
| `STUB-176` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore 2 unavailable prototype resets in corulag.are (Batch C) | Author mob #10104 ('corulag diplomat guard', lvl 25) or replace line 4279 with existing Corulag mob #21809; author object #28207 ('formal dress cloak', ITEM_ARMOR, TAKE\|WEAR_ABOUT) in corulag.are or replace line 4285 with existing Sharkar apparel and uncomment both resets. |
| `STUB-177` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore 12 unavailable resets in hunters.guild (Batch C) | Wire shared guard #204 (S09-018) at :1338-1341; author local hunters.guild objects (#6620-#6627 or original IDs) for Salesman item (#5652), medical cabinet/chair (#2205), bar counter (#2213), and 5 bar drinks (#2214,#2218,#2220,#2222,#9551), and uncomment all 12 resets. |
| `STUB-178` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Fix 5 remaining active-area MUDProgs disabled with 0% probability and invalid commands (Ryloth.are:632 deduped to S09-031) | Restore quarren.are:218 to '> all_greet_prog 100~' and corellia.are:1785,1788 to '> rand_prog 20~' / '> greet_prog 100~' using valid 'mpecho'/'say' commands; remove dead test/broken triggers at mall:425-430 and quarren.are:1061-1063 (Ryloth.are:632 removed under S09-031). |
| `STUB-179` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Repair 77 EX_LOCKED doors with key -1 across 15 active areas | Clear EX_LOCKED (bit 4, e.g. 7 -> 3 or 1) on non-jail/non-apartment doors where no key is intended (kuatcity #23055-#23112, grand_towers_suites #5108-#5109, hunter.ships #6480-#6482, xfscolony #1837), or author matching keycard items for restricted security doors (jail cells, ship bridges). |
| `STUB-180` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Resolve turkey vs packaged ration #10313 substitution in omni_complex R#101 (Batch B) | Author object #21016 ('turkey roast meal', 'a delicious roast turkey', ITEM_FOOD, TAKE, value0=50, weight=5) in area/omni_complex and restore 'mpoload 21016'/'drop turkey' at :146-147 (alternative: rename trigger at :145 to 'speech_prog ration~' if keeping #10313). |
| `STUB-181` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore unavailable weapon reset #28100 in honoghr (Batch C) | Replace #28100 at honoghr:1620 with existing Noghri weapon #1001 or #53 (vibroblade) used on adjacent resets (:1613, :1625), or author #28100, and uncomment the E reset. |
| `STUB-182` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore or retire 3 generic crew resets #204 in hunter.ships (Batch C) | Author shared generic security/crew mob #204 ('shipboard security trooper', lvl 15, sentinel) in coruscant_streets (or limbo.are) and uncomment lines 1809-1811; alternative if Boarding Bay #6407 should stay unguarded, remove lines 1809-1811. |
| `STUB-183` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore unavailable food/drink shop reset #31522 in kashyyyk (Batch C) | Author #31522 ('travel ration stew', ITEM_FOOD, TAKE, value0=24, cost=15) or substitute #10313 (packaged ration) at kashyyyk:1746 and uncomment the G reset. |
| `STUB-184` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore 4 unavailable resets in area/mall (Batch C) | Wire shared guard #204 (S09-018) at :1764-1765; author mall fixture objects (#7312 desk/terminal for #7311 and #7313 complaint box/chair for #7388, or original #21203/#1454) and uncomment the resets. |
| `STUB-185` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore 3 unavailable shop/guard resets in mosespa.are (Batch C) | Substitute #10314 (water canteen) for #31506 at :1741, wire #28207 (S09-016) at :1733, and author #24600 (customs pass/badge or blaster gear) at :1759, then uncomment all 3 G resets. |
| `STUB-186` | `Wave S2` | World Areas, Resets & World MUDProgs | `Restore` | Restore 7 unavailable cook/cell resets in quarren.are (Batch C) | Wire #31522 (S09-020) at :5494 and author #21115 (cell bench/cot, ITEM_FURNITURE) + #21116 (cell basin/bucket, ITEM_FOUNTAIN or ITEM_TRASH) in quarren.are, then uncomment all 7 resets. |
| `STUB-187` | `Wave S3` | World Areas, Resets & World MUDProgs | `Remove` | Resolve void/placeholder rooms, byss.jail stub area, and active BV30 prototype flags | Remove stub-only area/byss.jail from area/area.lst (and delete unused dud/void rooms #1850-#1870 etc. after verifying no ship/reset refs); rename xfscolony.are #1811-#1816 from 'placeholder' to descriptive simulator tokens; author descriptions for active non-void rooms or mark as ship/template interiors; clear BV30 PROTOTYPE flags on finalized areas. |
| `STUB-195` | `Wave S2` | Help, System Config & Documentation | `Remove` | Clean up 41 empty-body and 4 explicit unfinished help topics in area/help.are | Delete accidental draft/personal headers (SAVE *, IMMD1, ROBERT LEVEL 1, KEYWORD DELETE, MASTRO, '104.REMOVE', 'HELP PILOT'), populate active topic bodies (CORPSES, TRACTORBEAM, OFFICER, HSET/HEDIT, REDIT_FLAGS, COMBAT_CLASS), and reconcile '(not implemented)' notes in ACTFLAGS/ATTACKS/DEFENSES against live code. |
| `STUB-198` | `Wave S3` | Help, System Config & Documentation | `Remove` | Clean stale 2000-2001 runtime files in system/* and legacy Darrik pfile fields | Reset system/log.txt, system/usage.txt, and system/halloffame.lst to empty/header-only baselines; clear/update sysdata.dat Guildadvisor and retired Muse/Think fields; populate mudtitle.{ans,asc,rip} or unify greeting; dedupe Clones in player/d/Darrik and rotate legacy DES password on next save. |
| `STUB-235` | `Wave S2` | Build, Runtime Probe, Scanners & E2E Tests | `Wire` | `T1-F17-06` passes trivially on 'Huh?' for `fly`/`bomb`/`upgradeship`/`degradeship` and `T2-F17-01` skips Rebel yard #1900 & transit #226 | Update `test_t1_f17_06` (`tier1_f10_18.py:2066`) to reject `'Huh?'` on active space commands and exercise `cargo search overprice`/`underprice` end-to-end; add Rebel shipyard `#1900` launch-path, `#226` transit, and `buyship`/`sellship`/`clanbuyship`/`clansellship` assertions in `tier1_f10_18.py`/`tier2_f10_18.py` once Shard 08/09 resolve space defects. |
| `STUB-239` | `Wave S2` | Build, Runtime Probe, Scanners & E2E Tests | `Implement` | OLC entity coverage incomplete (`olc area/clan/ship/planet/skill/board` unsupported; `hedit` bare opens raw write buffer) | Add T1-F11 negative and completeness assertions in tests/e2e/tiers/tier1_f10_18.py verifying bare hedit syntax rejection (V2-002) and asserting explicit OLC2 support status across all builder domains as S4-001 lands. |
| `STUB-250` | `Wave S3` | Build, Runtime Probe, Scanners & E2E Tests | `Implement` | Runtime GMCP probe observes `Core/Char/Room` only; `Comm/Ship/Group/IRE.Misc` unemitted & `feel` unknown falls back to 'We didn't create that yet...' | Extend F06 E2E tests in `tests/e2e/tiers/tier1_f01_09.py` to trigger `say`/`tell` (`Comm.Channel`), group formation (`Group.*`), and ship telemetry (`Ship.*`), asserting emitted GMCP packages or tightening `Core.Supports` supported module list. |
| `STUB-251` | `Wave S3` | Build, Runtime Probe, Scanners & E2E Tests | `Remove` | `src/Makefile-win` remains a retired 6-line abort/passthrough shim referenced by stale docs | Remove `src/Makefile-win` (or replace with explicit WSL `wsl make -C src` delegation) and update `doc/swripwin.txt` and `static_scanners.py` references to point exclusively to `src/Makefile` in WSL. |
