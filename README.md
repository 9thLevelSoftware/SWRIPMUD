# SWRIPMUD

SWRIP (Star Wars: Rise in Power) MUD codebase, derived from Star Wars Reality (SWR) and SMAUG 1.0 with FUSS-era fixes, memory-leak cleanup, and ongoing C++ modernization.

## Key Features & Modernization

- **Schema-Driven OLC (OLC2) & Crafting:** Inline schema-based editing (`olc`, `olcset`, `olcshow` in `src/olc.c` and `src/olc2.c`) is active for **rooms** (`redit2` / `olc room`), **objects** (`oedit` / `olc object`), **mobiles** (`medit` / `olc mobile`), **shops** (`shopset` / `olc shop`), and **craft recipes** (`cfedit`, `cfcreate` / `olc craft`, backed by `src/craft.c` and `system/craft_recipes.dat`), alongside legacy builder commands (`redit`, `sedit`, etc.).
- **Telnet Protocols & GMCP:** Upgraded Telnet handling (`src/comm.c`, `src/gmcp.c`) supporting `MCCP`/`MCCP2` (`-DMCCP`), `GMCP` JSON telemetry, `NAWS`, `TTYPE`, `SGA`, `EOR`, and `MSSP`, with UTF-8-aware output and improved descriptor/game flow.
- **Data Structures & Encapsulation:** Many bitmasks have been migrated to `BitSet` / `FLAG_SET` (`src/mud.h`), `sysdata` is encapsulated in `GameContext`, and most non-`do_fun` helpers use `std::string` instead of raw `char*`.
- **Space & Ship Templates:** Includes space/planet simulation (`src/space.c`) and template-based ship layouts (`src/space2.c`, `src/templateparse.c`).
- **Retired Wilderness:** The previously planned wilderness system has been retired and removed (only reserved `ROOM_WILDERNESS` / `EX_WILDERNESS` flag indices remain in `src/mud.h` for persisted `.are` compatibility).

## Building & Running (WSL / Linux)

Native Windows and Cygwin builds are retired; on Windows hosts, build and run inside **WSL** (see [doc/swripwin.txt](doc/swripwin.txt)).

### Dependencies & Toolchain

- Linux C++ toolchain (`g++`, tested in WSL with GCC 15.2 / C++17 default) and GNU Make
- Development headers for `zlib`, `OpenSSL`, and `libcrypt` (`-lz -lm -lssl -lcrypto -lcrypt`)
- `src/Makefile` builds all 45 `.c` translation units with AddressSanitizer and UndefinedBehaviorSanitizer enabled (`-fsanitize=address,undefined -fno-omit-frame-pointer`), strict warnings (`-Wall -Wextra -Wformat=2 -Wshift-overflow=2 -Wimplicit-fallthrough=2 -Wno-write-strings`), and `-DMCCP`

### Build & Start

From the repository root inside WSL:

```sh
make -C src
```

This installs the executable at `bin/swrip`. Start the server via `bin/startup` (runs `bin/swrip` from `area/` on port `7000` by default; pass `[port] [base_dir]` to override):

```sh
./bin/startup 7000
```

## Repository Layout

- `src/` — Core C++ source files (45 `.c` units), headers, and `Makefile`
- `area/` — World area files (`area/area.lst` listing 40 areas, `area/help.are`)
- `system/` — Server config and tables (`sysdata.dat`, `commands.dat`, `skills.dat`, `socials.dat`, `craft_recipes.dat`, `WIZLIST`, etc.)
- `space/`, `planets/` — Space systems, ships, and planet definitions
- `clans/`, `boards/`, `gods/`, `player/` — Persistent clan, message board, immortal, and player data
- `bin/` — Compiled `swrip` binary output and `startup` script
- `doc/` — License files, MUDProg notes (`doc/mudprogs/`), and WSL build instructions (`doc/swripwin.txt`)
- `tests/` — Static scanners, E2E test suite (`tests/e2e/`), and persistence recovery tests (`tests/persistence/`)

## Testing (WSL)

See [TEST_READY.md](TEST_READY.md) and [tests/e2e/README.md](tests/e2e/README.md) for full runner details. `tests/e2e/wsl_env.py` stages disposable copies under `/var/tmp/swrip-e2e-*` so the working tree stays clean, provisions `/var/tmp/swrip-sysroot`, and validates ASan/UBSan/LSan cleanliness (`0` errors, `0` leaked bytes in `gate` mode).

- **Static Scanners (all 5 checks):**
  ```powershell
  wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/static_scanners.py --repo /mnt/d/SWRIPMUD --mode post-remediation --check all
  ```
- **Harness Self-Check & Manifest Listing:**
  ```powershell
  wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/run_e2e.py --self-check --mode diagnostic
  wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/run_e2e.py --list
  ```
- **Harness Unit Tests (from repo root in WSL):**
  ```sh
  python3 -B -m unittest tests.e2e.test_gate
  ```
- **E2E Gate (`--tier 1|2|3|4|all`, or scoped via `--feature Fxx` / `--test <ID>`):**
  ```powershell
  wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/run_e2e.py --tier all --mode gate --json-out /var/tmp/swrip-e2e-report.json
  ```
  (On Linux/WSL setups requiring an isolated loopback network namespace as non-root, wrap with `unshare --user --map-root-user --net` as documented in [tests/e2e/README.md](tests/e2e/README.md).)
- **Persistence Recovery Checks (`tests/persistence/`):** `home_recovery_test.py`, `bounty_recovery_test.py`, `clone_save_test.py`, and `clan_roster_test.py` validate crash/fault recovery against a built candidate binary (`--binary "$candidate"`; see [tests/persistence/home_bounty_recovery.md](tests/persistence/home_bounty_recovery.md)).
