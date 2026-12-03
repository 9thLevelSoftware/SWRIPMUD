# Shard 03 Audit Report: Networking, Protocols & Communications

**Scope:** `src/comm.c`, `src/act_comm.c`, `src/boards.c`, `src/interp.c`, `src/gmcp.c`, `src/comments.c`, `src/id.c`, `src/alias.c`, `src/alias.h`, `boards/boards.txt` (10 files, 15,426 LOC).  
**Method:** Filtered all 6 Phase 0 scanner JSON outputs to Shard 03 files, followed by full sequential end-to-end inspection of every assigned file and cross-file symbol verification across `src/`, `system/`, `bin/`, and `area/`. Zero production files were modified.

---

## Summary Counts

| Metric | Breakdown | Total |
| :--- | :--- | ---: |
| **By Origin** | `NEW`: 13, `PARTIAL-FIX`: 2, `REGRESSED`: 0, `PREVIOUSLY-DEFERRED`: 1 | **16** |
| **By Detection Class** | `PARTIAL-MIGRATION`: 5, `WORLD-DATA-STUB`: 3, `UNWIRED-ORPHAN`: 2, `FEATURE-GATE`: 2, `EMPTY-NOOP`: 1, `EXPLICIT-STUB`: 1, `ENUM-SWITCH-GAP`: 1, `DOC-BUILD-DRIFT`: 1 | **16** |
| **By Recommended Action** | `Remove`: 7, `Implement`: 5, `Wire`: 3, `Restore`: 1 | **16** |
| **By Impact** | `High`: 2, `Medium`: 6, `Low`: 8 | **16** |

---

## Detailed Findings

### 1. `S03-001` — Empty `boards/boards.txt` manifest disables all 38 placed world board/mail terminals
- **Class / Origin / Impact:** `WORLD-DATA-STUB` | `NEW` (prior `AUD-029`) | `High`
- **Action / Effort / Wave / Design Confirm:** `Restore` | `S` | `Wave S1` | `needs_design_confirm: true`
- **Anchors:** [boards.txt](file:///d:/SWRIPMUD/boards/boards.txt#L1), [boards.c](file:///d:/SWRIPMUD/src/boards.c#L1455-L1491) (`load_boards`, `find_board`)
- **Evidence:** `boards/boards.txt` contains only `$`. `load_boards()` parses zero boards (`first_board == NULL`), leaving `do_boards` reporting `"There are no boards."` and causing all **38** board/mail terminal `#RESETS` across 17 active area files (covering 9 object VNUMs: `#38`, `#90`, `#106`, `#1804`, `#6615`, `#7312`, `#10414`, `#11601`, `#32201`) to fail with `"There is no bulletin board here to look at."` / `"There is no mail facility here."`.
- **Fix Spec:** Populate `boards/boards.txt` with records for all 9 placed VNUMs (`mail.brd` Vnum 38 `BOARD_MAIL`; `suggestions.brd` Vnum 90; `multiplay.brd` Vnum 106; `xfs_msg.brd` Vnum 1804; `hunters.brd` Vnum 6615; `mall_ideas.brd` Vnum 7312; `academy.brd` Vnum 10414; `detention.brd` Vnum 11601; `galactic_net.brd` Vnum 32201) with explicit level/clan permissions.

### 2. `S03-002` — `do_music` and `do_quest` silently no-op (`CHANNEL_MUSIC` / `CHANNEL_QUEST` missing from `channel_table[]`)
- **Class / Origin / Impact:** `UNWIRED-ORPHAN` | `NEW` | `High`
- **Action / Effort / Wave / Design Confirm:** `Wire` | `S` | `Wave S1` | `needs_design_confirm: true`
- **Anchors:** [act_comm.c](file:///d:/SWRIPMUD/src/act_comm.c#L82-L189), [act_comm.c](file:///d:/SWRIPMUD/src/act_comm.c#L1037-L1064) (`do_music`, `do_quest`, `channel_table`, `get_channel_info`, `talk_channel`)
- **Evidence:** Both `music` (`do_music`) and `quest` (`do_quest`) are wired in `tables.c` and `system/commands.dat` and listed in `channel_names[]` and `act_info.c:do_channels`, yet neither `CHANNEL_MUSIC` nor `CHANNEL_QUEST` exists in `channel_table[]`. `get_channel_info()` returns `NULL` and `talk_channel()` (`act_comm.c:747-749`) returns silently with zero output.
- **Fix Spec:** Add `CHANNEL_MUSIC` and `CHANNEL_QUEST` descriptor rows to `channel_table[]` in `src/act_comm.c` with appropriate color/scramble/prefix formatting.

### 3. `S03-003` — Retired `pray`, `council`, `guild`, and `order` channels remain in `channel_names[]`
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `PARTIAL-FIX` (`AUD-318`) | `Low`
- **Action / Effort / Wave / Design Confirm:** `Remove` | `S` | `Wave S2` | `needs_design_confirm: false`
- **Anchors:** [act_comm.c](file:///d:/SWRIPMUD/src/act_comm.c#L3017-L3022) (`channel_names`)
- **Evidence:** `channel_names[]` still exports `"pray"`, `"council"`, `"guild"`, and `"order"` even though `AUD-318` retired `do_ot`/`do_ordertalk`/`do_guildtalk` and none exist in `channel_table[]` or have live commands.
- **Fix Spec:** Remove `CHANNEL_PRAY`, `CHANNEL_COUNCIL`, `CHANNEL_GUILD`, and `CHANNEL_ORDER` from `channel_names[]` (and coordinate cleanup of `act_info.c:do_channels` and `mud.h` `ChannelFlags`).

### 4. `S03-004` — `do_note` explicitly stubs `mail list <number>` and omits `IS_MAIL` vote/trust guards
- **Class / Origin / Impact:** `EXPLICIT-STUB` | `NEW` | `Medium`
- **Action / Effort / Wave / Design Confirm:** `Implement` | `S` | `Wave S2` | `needs_design_confirm: false`
- **Anchors:** [boards.c](file:///d:/SWRIPMUD/src/boards.c#L529-L543), [boards.c](file:///d:/SWRIPMUD/src/boards.c#L575-L589), [boards.c](file:///d:/SWRIPMUD/src/boards.c#L663-L709) (`do_note`)
- **Evidence:** `mail list <n>` hits `send_to_char( "You cannot use a list number (at this time) with mail.\n", ch); return;` (`boards.c:534`). Additionally, `vote` (`boards.c:694`) does not reject `IS_MAIL`, and `mail list`/`read` (`boards.c:583, 663`) use `> read_all_mail` while the empty check (`boards.c:575`) uses `< read_all_mail`.
- **Fix Spec:** Implement `first_list` offset filtering in the `IS_MAIL` branch of `do_note`, unify `read_all_mail` checks to `>=`, and reject `vote` when `IS_MAIL` is true.

### 5. `S03-005` — `do_bstat` omits `extra_removers`
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `NEW` | `Low`
- **Action / Effort / Wave / Design Confirm:** `Implement` | `S` | `Wave S2` | `needs_design_confirm: false`
- **Anchors:** [boards.c](file:///d:/SWRIPMUD/src/boards.c#L1676-L1685) (`do_bstat`)
- **Evidence:** `do_bstat` prints `Read_group`, `Post_group`, and `Extra_readers`, omitting `board->extra_removers` which is editable via `do_bset` (`boards.c:1561`) and persisted in `boards.txt` (`boards.c:197, 1356`).
- **Fix Spec:** Print `Extra_removers: %-10s` in `do_bstat`.

### 6. `S03-006` — `gmcp.c` missing documented gameplay/ship/room packages and leaving dead cache/comments
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `NEW` (prior `AUD-269`, `AUD-270`) | `Medium`
- **Action / Effort / Wave / Design Confirm:** `Implement` | `L` | `Wave S2` | `needs_design_confirm: true`
- **Anchors:** [gmcp.c](file:///d:/SWRIPMUD/src/gmcp.c#L39-L64), [gmcp.c](file:///d:/SWRIPMUD/src/gmcp.c#L111-L121), [gmcp.c](file:///d:/SWRIPMUD/src/gmcp.c#L287-L298) (`gmcp_modules`, `build_room_info`, `gmcp_core_hello`)
- **Evidence:** `gmcp_modules[]` only handles 5 `Core.*` inbound modules (`/* future modules go here */`), while lines 39-64 list unimplemented packages (configs/position/affects/skills/items, combat target, ship status/target/system/hyperspace, room occupants/objects/ships). Outbound `Room.Info` emits only `num`, `name`, `rentship`, and `serinstop` (missing `area`, `sector`, `exits`, `flags`). `Client.Name`/`Client.Version` cached by `gmcp_core_hello` are never read, and lines `896` and `920` retain commented-out `//gmcp_send_from_cache(...)` lines.
- **Fix Spec:** Extend `Room.Info` with `area`, `sector`, and `exits`; implement `Char.Affects`, `Combat.Target`, and `Ship.Status` packages gated by `gmcp_is_subscribed`; register `Core.Goodbye`; remove commented lines at `gmcp.c:896,920`.

### 7. `S03-007` — Telnet policy/switch gaps (`TELOPT_MSSP`, dead `TS_DO` `ECHO`/`NAWS` arms, write-only `TTYPE` flags)
- **Class / Origin / Impact:** `ENUM-SWITCH-GAP` | `PARTIAL-FIX` (`AUD-203`, `AUD-204`) | `Medium`
- **Action / Effort / Wave / Design Confirm:** `Wire` | `M` | `Wave S2` | `needs_design_confirm: true`
- **Anchors:** [comm.c](file:///d:/SWRIPMUD/src/comm.c#L1515-L1592), [comm.c](file:///d:/SWRIPMUD/src/comm.c#L1894-L1965), [comm.c](file:///d:/SWRIPMUD/src/comm.c#L2086-L2146) (`telopt`, `is_known_telopt`, `telnet_process`)
- **Evidence:** `TELOPT_MSSP` (70) is accepted in `telnet_policy` and `TS_DO`, yet absent from `telopt()` and `is_known_telopt()`. In `TS_DO`, the `TELOPT_ECHO` (`1894-1904`) and `TELOPT_NAWS` (`1958-1964`) accept branches are dead code because `telnet_policy()` rejects `ECHO` and ignores `DO NAWS`. `TTYPE` populates `client_type`, `client_name`, `terminal_type`, `supports_256color`, `supports_truecolor`, `supports_utf8`, and `supports_ansi`, none of which are ever read anywhere in `src/`.
- **Fix Spec:** Add `TELOPT_MSSP` to `telopt()` and `is_known_telopt()`; remove dead `TS_DO` `ECHO`/`NAWS` accept blocks; wire `TTYPE` capabilities into descriptor defaults/diagnostics or prune unused 256/truecolor flags.

### 8. `S03-008` — `send_mssp()` emits hourly-stale `player_count` and hardcoded testing literals
- **Class / Origin / Impact:** `WORLD-DATA-STUB` | `NEW` (prior `AUD-040`) | `Medium`
- **Action / Effort / Wave / Design Confirm:** `Implement` | `S` | `Wave S2` | `needs_design_confirm: true`
- **Anchors:** [comm.c](file:///d:/SWRIPMUD/src/comm.c#L1251), [comm.c](file:///d:/SWRIPMUD/src/comm.c#L6244-L6258), [comm.c](file:///d:/SWRIPMUD/src/comm.c#L7066-L7151) (`send_mssp`, `whocount`, `player_count`)
- **Evidence:** `new_descriptor` notes `// Temporary for testing MSSP`; `send_mssp` reads `player_count` (`comm.c:7086`), which is only recomputed once per hour in `whocount()` (`comm.c:6244-6255`), so `PLAYERS` reports `0` for up to an hour after startup; and `send_mssp()` hardcodes `"SWRIP2"`, `"swrip.net"`, `"Closed Beta"`, `"2001?"`, `"https://swrip.com"`, and `"darrik@swrip.net"`.
- **Fix Spec:** Count live connected players directly inside `send_mssp()`, source `NAME` from `sysdata->mud_name`, and finalize/configure `STATUS`/`CREATED`/`HOSTNAME`/`WEBSITE`/`CONTACT`.

### 9. `S03-009` — `whocount()` and `cron()` fork/exec missing `../bin/scripts/whocount.pl` and `daily.sh`
- **Class / Origin / Impact:** `UNWIRED-ORPHAN` | `NEW` (prior `AUD-054`) | `Low`
- **Action / Effort / Wave / Design Confirm:** `Remove` | `S` | `Wave S2` | `needs_design_confirm: true`
- **Anchors:** [comm.c](file:///d:/SWRIPMUD/src/comm.c#L6259-L6262), [comm.c](file:///d:/SWRIPMUD/src/comm.c#L6308-L6311) (`whocount`, `cron`)
- **Evidence:** `bin/` contains only `startup`; `bin/scripts/whocount.pl` and `bin/scripts/daily.sh` do not exist, so hourly and daily `fork()`/`execl()` calls in `comm.c` always fail and `_exit(0)`.
- **Fix Spec:** Remove the dead `fork()`/`execl()` script invocations from `whocount()` and `cron()` in `src/comm.c`.

### 10. `S03-010` — Bypassed `CON_GET_MSP` state and 9 unused `CON_*` enum entries
- **Class / Origin / Impact:** `FEATURE-GATE` | `NEW` | `Low`
- **Action / Effort / Wave / Design Confirm:** `Remove` | `S` | `Wave S2` | `needs_design_confirm: false`
- **Anchors:** [comm.c](file:///d:/SWRIPMUD/src/comm.c#L4068-L4111), [mud.h](file:///d:/SWRIPMUD/src/mud.h#L1043-L1048) (`nanny_get_want_ripansi`, `nanny_get_msp`, `nanny`, `connection_types`)
- **Evidence:** `nanny_get_want_ripansi()` comments out the MSP prompt and immediately passes `"n"` to `nanny_get_msp()` (`/* default to no MSP, because who uses it? DV 4-8-26*/`). Nine additional `CON_*` enum values in `mud.h:1043-1047` (`CON_GET_EMULATION`, `CON_TITLE`, `CON_WAIT_1..3`, `CON_ACCEPTED`, `CON_GET_PKILL`, `CON_READ_IMOTD`, `CON_GET_NEW_EMAIL`) have zero `nanny()` cases and zero references across `src/`.
- **Fix Spec:** Inline post-ANSI initialization into `nanny_get_want_ripansi()`, remove `nanny_get_msp()` and `case CON_GET_MSP`, and delete `CON_GET_MSP` plus the 9 unused `CON_*` enums from `src/mud.h`.

### 11. `S03-011` — `GameContext` per-tick hack, unpopulated `hostip`, extra listeners, and dead helpers in `comm.c`
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `PREVIOUSLY-DEFERRED` (`AUD-303`) | `Medium`
- **Action / Effort / Wave / Design Confirm:** `Remove` | `M` | `Wave S3` | `needs_design_confirm: true`
- **Anchors:** [comm.c](file:///d:/SWRIPMUD/src/comm.c#L645-L653), [comm.c](file:///d:/SWRIPMUD/src/comm.c#L3323-L3327) (`game_loop`, `write_to_descriptor_depreciated`, `new_descriptor`, `main`, `dump_bytes`, `getcolor`, `send_eor`, `looks_preformatted`)
- **Evidence:** `game_loop()` patches `d->game`, `d->character->game`, and `d->original->game` every pulse under `// Hack in game into this...`; `write_to_descriptor_depreciated()` (`comm.c:3323`) is a stub returning `FALSE`; `dump_bytes` (`2319`), `getcolor` (`5567`), `send_eor` (`5578`), and `looks_preformatted` (`6611`) are unreferenced dead functions; `#ifdef DNS_SLAVE` (`41, 195`) includes nonexistent `dns_slave.h`; `new_descriptor` duplicates `terminal_type`/`ttype_count` resets (`1083-1096`) and never sets `d->hostip` (read in `act_info.c:4461`/`act_wiz.c:4173`); and `control2`/`conclient`/`conjava` (`369-371`) open 3 undifferentiated extra ports.
- **Fix Spec:** Guarantee `GameContext*` assignment at creation and remove `comm.c:645-653`; populate `d->hostip` in `new_descriptor` (or remove `hostip`); remove `write_to_descriptor_depreciated`, unreferenced helper functions, `#ifdef DNS_SLAVE`, `#ifdef MALLOC_DEBUG`, duplicate `new_descriptor` resets, and obsolete secondary ports if unused.

### 12. `S03-012` — `do_rip` / `send_rip_screen` references missing `system/mudrip.rip` and toggles `PLR_ANSI`
- **Class / Origin / Impact:** `WORLD-DATA-STUB` | `NEW` | `Low`
- **Action / Effort / Wave / Design Confirm:** `Remove` | `S` | `Wave S3` | `needs_design_confirm: true`
- **Anchors:** [act_comm.c](file:///d:/SWRIPMUD/src/act_comm.c#L2022-L2071) (`send_rip_screen`, `send_rip_title`, `do_rip`)
- **Evidence:** `system/mudrip.rip` (`RIPSCREEN_FILE`) does not exist on disk and `PLR_RIP` does not exist in `src/`. `do_rip("on")` silently skips sending the missing RIP screen and sets `PLR_ANSI`, while `do_rip("off")` prints `"!|*\nRIP now off...\n"` with no flag change.
- **Fix Spec:** Remove `do_rip`, `send_rip_screen`, `send_rip_title`, `RIPSCREEN_FILE`, and `RIPTITLE_FILE` (plus `tables.c`/`commands.dat`/`mud.h` bindings) unless RIPscrip is explicitly restored.

### 13. `S03-013` — `do_ide` points to nonexistent `'cast identify'` and `act_comm.c` retains commented blocks
- **Class / Origin / Impact:** `DOC-BUILD-DRIFT` | `NEW` | `Low`
- **Action / Effort / Wave / Design Confirm:** `Remove` | `S` | `Wave S3` | `needs_design_confirm: false`
- **Anchors:** [act_comm.c](file:///d:/SWRIPMUD/src/act_comm.c#L1817-L1825), [act_comm.c](file:///d:/SWRIPMUD/src/act_comm.c#L1859-L1866), [act_comm.c](file:///d:/SWRIPMUD/src/act_comm.c#L2927-L2937) (`do_ide`, `do_rent`, `lang_array`)
- **Evidence:** `do_ide` instructs players `"Type 'cast identify <object>'."` despite `cast` not existing in SWRIPMUD; commented-out `do_rent` (`1859-1866`) and `lang_array[]` (`2927-2937`) remain in `act_comm.c`.
- **Fix Spec:** Remove the stale `cast identify` line from `do_ide` and delete the commented-out `do_rent` and `lang_array[]` blocks.

### 14. `S03-014` — `interp.c` OLC/craft/alias hook ordering, raw `SUB_CRAFT_MENU` arg, hardcoded `126`, and dead symbols
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `NEW` | `Medium`
- **Action / Effort / Wave / Design Confirm:** `Wire` | `S` | `Wave S2` | `needs_design_confirm: false`
- **Anchors:** [interp.c](file:///d:/SWRIPMUD/src/interp.c#L103), [interp.c](file:///d:/SWRIPMUD/src/interp.c#L275), [interp.c](file:///d:/SWRIPMUD/src/interp.c#L459-L504), [interp.c](file:///d:/SWRIPMUD/src/interp.c#L754-L773) (`interpret`, `multicommand`, `number_argument_old`)
- **Evidence:** `SUB_CRAFT_MENU` (`interp.c:461`) passes raw `argument` (before whitespace trim, `|` split, and `$` target substitution); `check_alias` (`interp.c:476`) runs before `olc_try_inline_interpret(..., OlcInterpretStage::LATE)` (`interp.c:502`), allowing player aliases to intercept OLC inline editing; `interp.c:275` hardcodes `126` instead of `COMMAND_HASH_BUCKETS`; and unused `multicommand` (`103`) and `number_argument_old()` (`754-773`) remain.
- **Fix Spec:** Pass normalized command/arg to `craft_interpret`; evaluate `OlcInterpretStage::LATE` before `check_alias` when inline OLC is active; use `COMMAND_HASH_BUCKETS` at line 275; delete `multicommand` and `number_argument_old()`.

### 15. `S03-015` — `comments.c` rejects offline targets, silently ignores `SUB_WRITING_NOTE` mismatch, and keeps `#ifdef NOTDEFD`
- **Class / Origin / Impact:** `FEATURE-GATE` | `NEW` (prior `AUD-026`, `AUD-264`) | `Low`
- **Action / Effort / Wave / Design Confirm:** `Implement` | `M` | `Wave S3` | `needs_design_confirm: true`
- **Anchors:** [comments.c](file:///d:/SWRIPMUD/src/comments.c#L169-L170), [comments.c](file:///d:/SWRIPMUD/src/comments.c#L186-L190), [comments.c](file:///d:/SWRIPMUD/src/comments.c#L414-L433) (`do_comment`)
- **Evidence:** `list`, `read`, `post`, and `remove` all fail for offline players (`"They're not logged on!\n" /* maybe fix this? */`); `SUB_WRITING_NOTE` mismatch returns silently without `stop_editing(ch)` (`comments.c:169-170`); and `#ifdef NOTDEFD` (`comments.c:414-433`) retains uncompilable legacy board file-append code.
- **Fix Spec:** Add offline pfile load/save fallback for `do_comment` (or confirm online-only with staff `loadup`); call `stop_editing(ch)` on `SUB_WRITING_NOTE` mismatch; delete `#ifdef NOTDEFD`.

### 16. `S03-016` — `id.c` discards parsed `system` field and retains commented `workaround()`
- **Class / Origin / Impact:** `EMPTY-NOOP` | `NEW` (prior `AUD-051`) | `Low`
- **Action / Effort / Wave / Design Confirm:** `Remove` | `S` | `Wave S3` | `needs_design_confirm: false`
- **Anchors:** [id.c](file:///d:/SWRIPMUD/src/id.c#L267-L276), [id.c](file:///d:/SWRIPMUD/src/id.c#L340-L361) (`read_auth`, `workaround`)
- **Evidence:** `read_auth()` parses `system[8]`, calls `smash_tilde(system)`, and discards it via `(void)system;`, while lines `340-361` retain a commented-out `workaround()` function referencing removed symbols.
- **Fix Spec:** Remove `system[8]` parsing in `read_auth()` and delete the commented-out `workaround()` block.

---

## Files Audited

- [x] [src/comm.c](file:///d:/SWRIPMUD/src/comm.c) — **7,151 lines** (inspected lines 1–7,151 end-to-end)
- [x] [src/act_comm.c](file:///d:/SWRIPMUD/src/act_comm.c) — **3,331 lines** (inspected lines 1–3,331 end-to-end)
- [x] [src/boards.c](file:///d:/SWRIPMUD/src/boards.c) — **1,724 lines** (inspected lines 1–1,724 end-to-end)
- [x] [src/interp.c](file:///d:/SWRIPMUD/src/interp.c) — **1,043 lines** (inspected lines 1–1,043 end-to-end)
- [x] [src/gmcp.c](file:///d:/SWRIPMUD/src/gmcp.c) — **1,010 lines** (inspected lines 1–1,010 end-to-end)
- [x] [src/comments.c](file:///d:/SWRIPMUD/src/comments.c) — **612 lines** (inspected lines 1–612 end-to-end)
- [x] [src/id.c](file:///d:/SWRIPMUD/src/id.c) — **361 lines** (inspected lines 1–361 end-to-end)
- [x] [src/alias.c](file:///d:/SWRIPMUD/src/alias.c) — **156 lines** (inspected lines 1–156 end-to-end; 0 stubs)
- [x] [src/alias.h](file:///d:/SWRIPMUD/src/alias.h) — **37 lines** (inspected lines 1–37 end-to-end; 0 stubs)
- [x] [boards/boards.txt](file:///d:/SWRIPMUD/boards/boards.txt) — **1 line** (inspected line 1; empty `$` manifest)
