#!/usr/bin/env python3
"""Full-depth non-destructive live runtime stub probe for SWRIPMUD (Shard 01).

Stages/reuses the out-of-tree GCC ASan/UBSan build under
`/var/tmp/swrip-stub-audit-runtime`, boots an isolated server inside a
non-root loopback-only Linux namespace, logs in as mortal (`Probemortal`) and
immortal (`Immtest`), and probes:
  1. Telnet (SGA, EOR, TTYPE, NAWS, MCCP2, MSSP) and GMCP JSON payloads
  2. `help <cmd/skill>` coverage across system/commands.dat & system/skills.dat
  3. All safe registered commands in system/commands.dat (mortal + Immtest)
  4. All OLC editor entry points (olc, redit2, redit, oedit, medit, cfedit,
     shopset, sedit, hedit, cedit, mpedit, opedit, rpedit, rreset, reset, etc.)
  5. Subsystems: crafting, shops/repairs, boards/mail, clans/planets, quests
     (aquest), arena/bounty/trivia, space/transit, and dormant spells
  6. Clean server shutdown with ASan/UBSan/LSan and boot-log BUG audit.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import socket
import subprocess
import sys
import tempfile
import time
from dataclasses import asdict
from pathlib import Path
from typing import Any

REPO_ROOT = Path("/mnt/d/SWRIPMUD")
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from tests.e2e.static_scanners import _parse_tilde_stanzas
from tests.e2e.telnet_client import (
    DEFAULT_PROMPT_RE,
    TELOPT_COMPRESS2,
    TELOPT_EOR,
    TELOPT_GMCP,
    TELOPT_MSSP,
    TELOPT_NAWS,
    TELOPT_SGA,
    TELOPT_TTYPE,
    TelnetClient,
    strip_ansi,
)
from tests.e2e.wsl_env import (
    DEFAULT_SYSROOT,
    RUNTIME_SUBDIRS,
    STAGE_SUBDIRS,
    SwripProcess,
    _ignore_src_artifacts,
    build_server,
    ensure_sysroot,
    seed_immortal_fixture,
)

BUILD_ROOT = Path("/var/tmp/swrip-stub-audit-runtime")
DEFAULT_OUT = REPO_ROOT / "docs/audit/stubs-e2e/scanners/runtime_stub_probe_results.json"

IMM_NAME = "Immtest"
IMM_PASS = "E2eImmPass1"
MORT_NAME = "Probemortal"
MORT_PASS = "ProbePass1"

STUB_REGEX = re.compile(
    r"(?:"
    r"not implemented|currently disabled|currently unavailable|"
    r"under construction|coming soon|didn't create that yet|"
    r"not yet implemented|has been disabled|is disabled|"
    r"no longer (?:available|supported|active)|"
    r"todo\b|stub\b"
    r")",
    re.IGNORECASE,
)

# Commands that end the connection, shut down/reboot the server, enter modal
# substate editors, block on target/destructive actions, or require special
# dedicated probes rather than bare no-arg sweeping.
SKIP_BARE_SWEEP: dict[str, str] = {
    # Session / server termination
    "quit": "session_lifecycle",
    "qui": "prefix_trap",
    "shutdown": "server_lifecycle",
    "shutdow": "prefix_trap",
    "reboot": "server_lifecycle",
    "reboo": "prefix_trap",
    "disconnect": "session_lifecycle",
    "fquit": "session_lifecycle",
    "suicide": "session_lifecycle",
    # Destructive world/player commands
    "destroy": "destructive_player",
    "destro": "prefix_trap",
    "slay": "destructive_combat",
    "sla": "prefix_trap",
    "balzhur": "destructive_player",
    "deny": "destructive_player",
    "ban": "destructive_admin",
    "freeze": "destructive_player",
    "silence": "destructive_player",
    "hell": "destructive_player",
    "litterbug": "destructive_player",
    "undead": "destructive_player",
    "retire": "destructive_admin",
    "purge": "destructive_room",
    "mpurge": "destructive_room",
    "rdelete": "destructive_world",
    "shipdelete": "destructive_space",
    "foldarea": "disk_mutation",
    "savearea": "disk_mutation",
    "unfoldarea": "disk_mutation",
    "installarea": "disk_mutation",
    "makewizlist": "disk_mutation",
    "chaos": "world_mutation",
    "mp_chaos": "world_mutation",
    "wizlock": "server_state",
    "forceclose": "session_lifecycle",
    "switch": "modal_control",
    "return": "modal_control",
    "delay": "player_state",
    # Modal editors & substate repeat commands (probed in OLC/editor section)
    "olc": "modal_olc",
    "redit": "modal_olc",
    "redit2": "modal_olc",
    "rwalk": "modal_olc",
    "oedit": "modal_olc",
    "medit": "modal_olc",
    "sedit": "modal_olc",
    "cfedit": "modal_olc",
    "cfcreate": "modal_olc",
    "craft": "modal_craft",
    "hedit": "modal_olc",
    "mpedit": "modal_olc",
    "opedit": "modal_olc",
    "rpedit": "modal_olc",
    "cedit": "modal_olc",
    "reset": "modal_olc",
    "rreset": "modal_olc",
    "note": "modal_editor",
    "message": "modal_editor",
    "mail": "modal_editor",
    "comment": "modal_editor",
    "description": "modal_editor",
    "bio": "modal_editor",
    # Movement / combat / state commands with side effects
    "north": "movement",
    "south": "movement",
    "east": "movement",
    "west": "movement",
    "up": "movement",
    "down": "movement",
    "northeast": "movement",
    "northwest": "movement",
    "southeast": "movement",
    "southwest": "movement",
    "ne": "movement",
    "nw": "movement",
    "se": "movement",
    "sw": "movement",
    "enter": "movement",
    "leave": "movement",
    "leaveship": "movement",
    "kill": "combat",
    "murder": "combat",
    "murde": "prefix_trap",
    "hitall": "combat",
    "sleep": "position_change",
    "rest": "position_change",
    "sit": "position_change",
    "flee": "combat",
    "at": "world_redirect",
    "rat": "world_redirect",
    "for": "world_redirect",
    "force": "world_redirect",
    "goto": "movement",
    "regoto": "movement",
    "transfer": "world_redirect",
    "retran": "world_redirect",
    "restoretime": "world_mutation",
    "setboot": "world_mutation",
    "save": "disk_mutation",
    "password": "interactive_auth",
    "formpass": "auth_tool",
    "form_password": "auth_tool",
    "compress": "protocol_toggle",
    "ansi": "config_toggle",
    "pager": "config_toggle",
    "pagelength": "config_toggle",
    "prompt": "config_toggle",
    "fprompt": "config_toggle",
    "invis": "state_toggle",
    "holylight": "state_toggle",
    "dnd": "state_toggle",
    "afk": "state_toggle",
}


def _in_private_netns() -> bool:
    try:
        ifaces = {name for _, name in socket.if_nameindex()}
    except OSError:
        return False
    return os.geteuid() != 0 and ifaces == {"lo"}


def _ensure_build_ready() -> Path:
    bin_path = BUILD_ROOT / "bin" / "swrip"
    if bin_path.is_file():
        ensure_sysroot(DEFAULT_SYSROOT)
        return bin_path
    ensure_sysroot(DEFAULT_SYSROOT)
    if BUILD_ROOT.exists():
        shutil.rmtree(BUILD_ROOT)
    BUILD_ROOT.mkdir(parents=True, exist_ok=True)
    for subdir in STAGE_SUBDIRS:
        s = REPO_ROOT / subdir
        d = BUILD_ROOT / subdir
        if s.exists():
            shutil.copytree(s, d, symlinks=True, ignore=_ignore_src_artifacts)
        else:
            d.mkdir(parents=True, exist_ok=True)
    for rt in RUNTIME_SUBDIRS:
        (BUILD_ROOT / rt).mkdir(parents=True, exist_ok=True)
    res = build_server(BUILD_ROOT)
    if not res.success or res.binary_path is None:
        raise RuntimeError(f"Out-of-tree build failed: {res.errors[:10]}")
    return res.binary_path


def _stage_probe_run_dir(binary_path: Path) -> Path:
    run_dir = Path(
        tempfile.mkdtemp(prefix=f"swrip-stub-audit-runtime-probe-p{os.getpid()}-", dir="/var/tmp")
    )
    for subdir in STAGE_SUBDIRS:
        if subdir == "src":
            (run_dir / "src").mkdir(parents=True, exist_ok=True)
            continue
        s = REPO_ROOT / subdir
        d = run_dir / subdir
        if s.exists():
            shutil.copytree(s, d, symlinks=True, ignore=_ignore_src_artifacts)
        else:
            d.mkdir(parents=True, exist_ok=True)
    for rt in RUNTIME_SUBDIRS:
        (run_dir / rt).mkdir(parents=True, exist_ok=True)
    dst_bin = run_dir / "bin" / "swrip"
    dst_bin.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(binary_path, dst_bin)
    dst_bin.chmod(0o755)
    seed_immortal_fixture(run_dir, IMM_NAME, IMM_PASS, level=110)
    return run_dir


def _login_existing(client: TelnetClient, name: str, password: str, timeout: float = 10.0) -> str:
    transcript: list[str] = []
    transcript.append(client.read_until(r"(?:Please enter your name:|Name:)\s*$", timeout=timeout))
    client.send_line(name)
    transcript.append(client.read_until(r"Password:\s*", timeout=timeout))
    client.send_line(password)
    stage = client.read_until(
        r"(?:Press enter\.\.\.|Welcome to Rise in Power !!|Press \[ENTER\]|Wrong password\.|Reconnecting\.|Already playing)",
        timeout=timeout,
    )
    transcript.append(stage)
    clean_stage = strip_ansi(stage)
    if "Wrong password." in clean_stage:
        raise RuntimeError(f"Wrong password for {name}")
    if "Reconnecting." in clean_stage or "Already playing" in clean_stage:
        if not DEFAULT_PROMPT_RE.search(clean_stage):
            transcript.append(client.read_until(DEFAULT_PROMPT_RE, timeout=timeout))
        return strip_ansi("".join(transcript))
    client.send_line("")
    stage2 = client.read_until(
        re.compile(r"(?:Press \[ENTER\]|Health:\s*\d+/\d+\s+Movement:\s*\d+/\d+\s*>)"),
        timeout=timeout,
    )
    transcript.append(stage2)
    if "Press [ENTER]" in strip_ansi(stage2):
        client.send_line("")
        transcript.append(client.read_until(DEFAULT_PROMPT_RE, timeout=timeout))
    return strip_ansi("".join(transcript))


PROMPT_RESIDUE_RE = re.compile(r"^\s*Force:\s*-?\d+/\d+\s+Align:\s*-?\d+\s*$", re.MULTILINE)


def _safe_cmd(
    client: TelnetClient,
    cmd_text: str,
    *,
    timeout: float = 4.0,
    prompt_pattern: str | re.Pattern[str] = DEFAULT_PROMPT_RE,
    require_prompt: bool | None = None,
) -> dict[str, Any]:
    try:
        raw = client.cmd(
            cmd_text,
            timeout=timeout,
            prompt_pattern=prompt_pattern,
            require_prompt=require_prompt,
        )
        cleaned = strip_ansi(raw)
        # Strip echoed trailing prompt line and SWRIP Force/Align prompt prefix so body can be inspected
        body = DEFAULT_PROMPT_RE.sub("", cleaned)
        body = PROMPT_RESIDUE_RE.sub("", body).strip()
        return {"ok": True, "raw": cleaned, "body": body, "error": None}
    except Exception as exc:
        tail = strip_ansi(client.drain(0.1)) if not client.eof else ""
        return {"ok": False, "raw": tail, "body": tail.strip(), "error": f"{type(exc).__name__}: {exc}"}


def _strip_log_lines(body: str) -> str:
    lines = [
        ln
        for ln in body.splitlines()
        if not re.match(r"^(?:Log|Build):\s+", ln.strip())
    ]
    return "\n".join(lines).strip()


def _classify_response(res: dict[str, Any]) -> str:
    if not res["ok"]:
        return "error_or_timeout"
    body = _strip_log_lines(res["body"])
    if not body:
        return "silent_noop"
    if body == "Huh?" or body.startswith("Huh?\n") or "\nHuh?" in body:
        return "huh"
    if STUB_REGEX.search(body):
        return "stub_message"
    if re.search(r"^(?:Usage|Syntax)\s*:", body, re.IGNORECASE | re.MULTILINE):
        return "usage_or_syntax"
    return "domain_output"


def _probe_telnet_and_gmcp(port: int) -> dict[str, Any]:
    with TelnetClient("127.0.0.1", port, timeout=10.0) as cli:
        greeting = strip_ansi(cli.read_until(r"(?:Please enter your name:|Name:)\s*$", timeout=10.0))
        cli.drain(0.2)

        # MSSP probe
        mssp = cli.request_mssp(timeout=5.0)

        # NAWS custom resize
        cli.send_naws(132, 48)

        # GMCP subscribe before login
        cli.enable_gmcp()
        cli.send_gmcp("Core.Hello", {"client": "RuntimeStubProbe", "version": "1.0"})
        cli.send_gmcp(
            "Core.Supports.Set",
            ["Room 1", "Char 1", "Comm 1", "Ship 1", "Group 1", "IRE.Misc 1"],
        )

        # MCCP2 enable
        mccp_on = cli.enable_mccp2(wait=True, timeout=3.0)

        # Login as Immtest
        cli.send_line(IMM_NAME)
        cli.read_until(r"Password:\s*", timeout=5.0)
        cli.send_line(IMM_PASS)
        stage = cli.read_until(
            r"(?:Press enter\.\.\.|Welcome to Rise in Power !!|Press \[ENTER\]|Reconnecting\.)",
            timeout=5.0,
        )
        if "Reconnecting." not in strip_ansi(stage):
            cli.send_line("")
            stage2 = cli.read_until(
                re.compile(r"(?:Press \[ENTER\]|Health:\s*\d+/\d+\s+Movement:\s*\d+/\d+\s*>)"),
                timeout=5.0,
            )
            if "Press [ENTER]" in strip_ansi(stage2):
                cli.send_line("")
                cli.read_until(DEFAULT_PROMPT_RE, timeout=5.0)

        cli.drain(0.3)
        mccpstat_on = _safe_cmd(cli, "mccpstat", require_prompt=True)
        mccp_off = cli.disable_mccp2(wait=True, timeout=3.0)
        cli.drain(0.1)
        mccpstat_off = _safe_cmd(cli, "mccpstat", require_prompt=True)

        # Trigger GMCP packages via gameplay commands
        cli.send_gmcp("Core.Ping", {})
        _safe_cmd(cli, "goto 10300", require_prompt=True)
        _safe_cmd(cli, "say gmcp probe", require_prompt=True)
        _safe_cmd(cli, "restore Immtest", require_prompt=True)
        _safe_cmd(cli, "goto 100", require_prompt=True)
        cli.drain(0.3)

        gmcp_modules: dict[str, list[Any]] = {}
        gmcp_invalid: list[dict[str, Any]] = []
        for ev in cli.gmcp_events:
            if not ev.json_valid:
                gmcp_invalid.append({"module": ev.module, "raw": ev.raw_body, "error": ev.error})
            else:
                gmcp_modules.setdefault(ev.module, []).append(ev.data)

        _safe_cmd(cli, "quit", timeout=2.0, require_prompt=False)
        cli.drain(0.2)

        return {
            "greeting_saw_name_prompt": "Name:" in greeting or "name:" in greeting.lower(),
            "null_byte_count": cli.null_byte_count,
            "raw_null_byte_count": cli.raw_null_byte_count,
            "server_options": {
                "SGA": cli.server_options.get(TELOPT_SGA),
                "EOR": cli.server_options.get(TELOPT_EOR),
                "GMCP": cli.server_options.get(TELOPT_GMCP),
                "MSSP": cli.server_options.get(TELOPT_MSSP),
                "COMPRESS2": cli.server_options.get(TELOPT_COMPRESS2),
            },
            "client_options": {
                "TTYPE": cli.client_options.get(TELOPT_TTYPE),
                "NAWS": cli.client_options.get(TELOPT_NAWS),
            },
            "will_eor_count": cli.will_eor_count,
            "eor_count": cli.eor_count,
            "mccp2": {
                "activated": mccp_on,
                "deactivated": mccp_off,
                "activations": cli.mccp2_activations,
                "deactivations": cli.mccp2_deactivations,
                "mccpstat_on": mccpstat_on["body"],
                "mccpstat_off": mccpstat_off["body"],
            },
            "mssp": {
                "keys": mssp,
                "port_matches_server": mssp.get("PORT") == str(port),
            },
            "gmcp": {
                "event_count": len(cli.gmcp_events),
                "invalid_json_count": len(gmcp_invalid),
                "invalid_events": gmcp_invalid,
                "modules_observed": sorted(gmcp_modules.keys()),
                "sample_payloads": {k: v[-1] for k, v in sorted(gmcp_modules.items())},
                "subscribed_but_unemitted_prefixes": [
                    pkg
                    for pkg in ("Comm", "Ship", "Group", "IRE.Misc")
                    if not any(m.startswith(pkg + ".") for m in gmcp_modules)
                ],
            },
        }


HELP_MISSING_RE = re.compile(r"No help on (?:'.*?' found\.|that word\.)", re.IGNORECASE)


def _parse_nohelps_sections(text: str) -> dict[str, list[str]]:
    sections: dict[str, list[str]] = {"commands": [], "skills": [], "areas": []}
    cur: str | None = None
    for raw_line in text.splitlines():
        line = raw_line.strip()
        if line.startswith("Commands for which there are no help files"):
            cur = "commands"
            continue
        if line.startswith("Skills/Spells for which there are no help files"):
            cur = "skills"
            continue
        if line.startswith("Areas for which there are no help files"):
            cur = "areas"
            continue
        if not line or line.startswith("Log:") or "LAG:" in line:
            continue
        if cur in ("commands", "skills", "areas"):
            tokens = [t.strip() for t in re.split(r"\s{2,}", raw_line.strip()) if t.strip()]
            sections[cur].extend(tokens)
    return sections


def _probe_help_coverage(
    imm: TelnetClient,
    cmds: list[dict[str, Any]],
    skills: list[dict[str, Any]],
) -> dict[str, Any]:
    _safe_cmd(imm, "config -pager", require_prompt=True)
    _safe_cmd(imm, "config -ansi", require_prompt=True)

    seen_cmds: list[str] = []
    seen_set: set[str] = set()
    for c in cmds:
        nm = c.get("name", "").strip()
        if nm and nm not in seen_set:
            seen_set.add(nm)
            seen_cmds.append(nm)

    cmd_missing: list[dict[str, Any]] = []
    cmd_present = 0
    for nm in seen_cmds:
        # Single-punctuation alias commands (' , . : ;) are tested as `help <nm>` too
        res = _safe_cmd(imm, f"help {nm}", timeout=4.0, require_prompt=True)
        body = _strip_log_lines(res["body"])
        if not res["ok"] or not body or HELP_MISSING_RE.search(body):
            cmd_missing.append({"name": nm, "reply": body[:160] or res["error"]})
        else:
            cmd_present += 1

    seen_skills: list[str] = []
    skill_set: set[str] = set()
    for sk in skills:
        nm = sk.get("name", "").strip()
        if nm and nm.lower() != "reserved" and nm not in skill_set:
            skill_set.add(nm)
            seen_skills.append(nm)

    skill_missing: list[dict[str, Any]] = []
    skill_present = 0
    for nm in seen_skills:
        res = _safe_cmd(imm, f"help {nm}", timeout=4.0, require_prompt=True)
        body = _strip_log_lines(res["body"])
        if not res["ok"] or not body or HELP_MISSING_RE.search(body):
            skill_missing.append({"name": nm, "reply": body[:160] or res["error"]})
        else:
            skill_present += 1

    nohelps_out = _safe_cmd(imm, "nohelps", timeout=5.0, require_prompt=True)
    nohelps_parsed = _parse_nohelps_sections(nohelps_out["body"])

    return {
        "commands_unique_tested": len(seen_cmds),
        "commands_with_help": cmd_present,
        "commands_missing_help_count": len(cmd_missing),
        "commands_missing_help": cmd_missing,
        "skills_unique_tested": len(seen_skills),
        "skills_with_help": skill_present,
        "skills_missing_help_count": len(skill_missing),
        "skills_missing_help": skill_missing,
        "nohelps_reported_counts": {k: len(v) for k, v in nohelps_parsed.items()},
        "nohelps_reported": nohelps_parsed,
        "nohelps_command_output": nohelps_out["body"],
    }


def _probe_commands_sweep(
    imm: TelnetClient,
    mort: TelnetClient,
    cmds: list[dict[str, Any]],
) -> dict[str, Any]:
    _safe_cmd(imm, "goto 100", require_prompt=True)
    _safe_cmd(imm, "config -pager", require_prompt=True)
    _safe_cmd(imm, "config -ansi", require_prompt=True)
    _safe_cmd(mort, "config -pager", require_prompt=True)
    _safe_cmd(mort, "config -ansi", require_prompt=True)

    imm_results: list[dict[str, Any]] = []
    imm_summary: dict[str, int] = {}

    for c in cmds:
        nm = c.get("name", "").strip()
        code = c.get("code", "")
        lvl = int(c.get("level", 0))
        if not nm:
            continue
        if nm in SKIP_BARE_SWEEP:
            cat = "skipped_" + SKIP_BARE_SWEEP[nm]
            imm_summary[cat] = imm_summary.get(cat, 0) + 1
            continue

        res = _safe_cmd(imm, nm, timeout=4.0, require_prompt=True)
        cls = _classify_response(res)
        imm_summary[cls] = imm_summary.get(cls, 0) + 1
        imm_results.append(
            {
                "name": nm,
                "code": code,
                "level": lvl,
                "classification": cls,
                "ok": res["ok"],
                "snippet": res["body"][:240],
            }
        )
        # Recover room/position just in case a command moved or posed Immtest
        if not res["ok"]:
            break

    # Mortal sweep on all level <= 1 non-skipped commands + sample gated checks
    mort_results: list[dict[str, Any]] = []
    mort_summary: dict[str, int] = {}
    for c in cmds:
        nm = c.get("name", "").strip()
        code = c.get("code", "")
        lvl = int(c.get("level", 0))
        if not nm or lvl > 1:
            continue
        if nm in SKIP_BARE_SWEEP:
            cat = "skipped_" + SKIP_BARE_SWEEP[nm]
            mort_summary[cat] = mort_summary.get(cat, 0) + 1
            continue
        res = _safe_cmd(mort, nm, timeout=4.0, require_prompt=True)
        cls = _classify_response(res)
        mort_summary[cls] = mort_summary.get(cls, 0) + 1
        mort_results.append(
            {
                "name": nm,
                "code": code,
                "level": lvl,
                "classification": cls,
                "ok": res["ok"],
                "snippet": res["body"][:240],
            }
        )
        if not res["ok"]:
            break

    # Enroll mortal into The Empire briefly to verify clan-gated commands (`members`, `roster`, etc.)
    _safe_cmd(imm, f"mset {MORT_NAME} clan The Empire", require_prompt=True)
    clan_probe: dict[str, str] = {}
    for clan_cmd in ("members The Empire", "roster The Empire", "showclan The Empire"):
        res = _safe_cmd(mort, clan_cmd, timeout=4.0, require_prompt=True)
        clan_probe[clan_cmd] = res["body"][:240]

    def _is_expected_huh(entry: dict[str, Any]) -> bool:
        nm = entry.get("name", "")
        code = entry.get("code", "")
        return nm == "name" or code.startswith("do_mp") or (nm.startswith("mp") and nm != "mp_chaos")

    return {
        "immortal": {
            "total_commands_dat": len(cmds),
            "probed_count": len(imm_results),
            "summary_counts": dict(sorted(imm_summary.items())),
            "stubs": [r for r in imm_results if r["classification"] == "stub_message"],
            "huh_on_registered": [
                r for r in imm_results if r["classification"] == "huh" and not _is_expected_huh(r)
            ],
            "expected_huh_guards": [
                r for r in imm_results if r["classification"] == "huh" and _is_expected_huh(r)
            ],
            "silent_noops": [r for r in imm_results if r["classification"] == "silent_noop"],
            "errors": [r for r in imm_results if r["classification"] == "error_or_timeout"],
        },
        "mortal": {
            "probed_count": len(mort_results),
            "summary_counts": dict(sorted(mort_summary.items())),
            "stubs": [r for r in mort_results if r["classification"] == "stub_message"],
            "huh_on_registered": [
                r for r in mort_results if r["classification"] == "huh" and not _is_expected_huh(r)
            ],
            "silent_noops": [r for r in mort_results if r["classification"] == "silent_noop"],
            "errors": [r for r in mort_results if r["classification"] == "error_or_timeout"],
            "clan_enrolled_checks": clan_probe,
        },
    }


def _probe_olc_editors(imm: TelnetClient) -> dict[str, Any]:
    out: dict[str, Any] = {}
    _safe_cmd(imm, "goto 100", require_prompt=True)

    # 1. Generic OLC dispatchers
    out["olc_bare"] = _safe_cmd(imm, "olc", require_prompt=True)["body"]
    out["olc_help"] = _safe_cmd(imm, "olc help", require_prompt=True)["body"]
    out["olc_invalid"] = _safe_cmd(imm, "olc invalid", require_prompt=True)["body"]
    out["olcset_bare"] = _safe_cmd(imm, "olcset", require_prompt=True)["body"]
    out["olcshow_bare"] = _safe_cmd(imm, "olcshow", require_prompt=True)["body"]

    # 2. Room OLC (redit2 / olc room) + legacy redit
    out["redit_bare"] = _safe_cmd(imm, "redit", require_prompt=True)["body"]
    r_enter = _safe_cmd(imm, "redit2 start", require_prompt=True)
    r_help = _safe_cmd(imm, "help", require_prompt=True)
    r_show = _safe_cmd(imm, "show", require_prompt=True)
    r_status = _safe_cmd(imm, "status", require_prompt=True)
    r_abort = _safe_cmd(imm, "stop abort", require_prompt=True)
    out["redit2_session"] = {
        "enter": r_enter["body"],
        "help": r_help["body"],
        "show": r_show["body"],
        "status": r_status["body"],
        "stop_abort": r_abort["body"],
    }

    # 3. Object OLC (oedit)
    _safe_cmd(imm, "oinvoke 10311", require_prompt=True)
    o_enter = _safe_cmd(imm, "oedit glowrod", require_prompt=True)
    o_help = _safe_cmd(imm, "help", require_prompt=True)
    o_show = _safe_cmd(imm, "show", require_prompt=True)
    o_abort = _safe_cmd(imm, "stop abort", require_prompt=True)
    _safe_cmd(imm, "drop glowrod", require_prompt=True)
    _safe_cmd(imm, "purge glowrod", require_prompt=True)
    out["oedit_session"] = {
        "enter": o_enter["body"],
        "help": o_help["body"],
        "show": o_show["body"],
        "stop_abort": o_abort["body"],
    }

    # 4. Mobile OLC (medit)
    _safe_cmd(imm, "minvoke 10345", require_prompt=True)
    m_enter = _safe_cmd(imm, "medit chadoyn", require_prompt=True)
    m_help = _safe_cmd(imm, "help", require_prompt=True)
    m_show = _safe_cmd(imm, "show", require_prompt=True)
    m_abort = _safe_cmd(imm, "stop abort", require_prompt=True)
    _safe_cmd(imm, "mpurge chadoyn", require_prompt=True)
    out["medit_session"] = {
        "enter": m_enter["body"],
        "help": m_help["body"],
        "show": m_show["body"],
        "stop_abort": m_abort["body"],
    }

    # 5. Craft Recipe OLC (cfedit)
    c_enter = _safe_cmd(imm, "cfedit spice", require_prompt=True)
    c_help = _safe_cmd(imm, "help", require_prompt=True)
    c_show = _safe_cmd(imm, "show", require_prompt=True)
    c_abort = _safe_cmd(imm, "stop abort", require_prompt=True)
    out["cfedit_session"] = {
        "enter": c_enter["body"],
        "help": c_help["body"],
        "show": c_show["body"],
        "stop_abort": c_abort["body"],
    }

    # 6. Shopset, sedit, hedit, cedit, mpedit, opedit, rpedit, missing OLCs
    out["shopset_10370"] = _safe_cmd(imm, "shopset 10370", require_prompt=True)["body"]
    out["shopset_stop_abort"] = _safe_cmd(imm, "stop abort", require_prompt=True)["body"]
    out["sedit_bare"] = _safe_cmd(imm, "sedit", require_prompt=True)["body"]
    out["hedit_bare"] = _safe_cmd(imm, "hedit", require_prompt=False)["body"]
    out["hedit_abort"] = _safe_cmd(imm, "/a", require_prompt=True)["body"]
    out["cedit_bare"] = _safe_cmd(imm, "cedit", require_prompt=True)["body"]
    out["mpedit_bare"] = _safe_cmd(imm, "mpedit", require_prompt=True)["body"]
    out["opedit_bare"] = _safe_cmd(imm, "opedit", require_prompt=True)["body"]
    out["rpedit_bare"] = _safe_cmd(imm, "rpedit", require_prompt=True)["body"]
    out["rreset_bare"] = _safe_cmd(imm, "rreset", require_prompt=True)["body"]
    out["reset_bare"] = _safe_cmd(imm, "reset", require_prompt=True)["body"]

    # Check all 14 OLC2 schema domains (M7.2)
    olc2_domains: dict[str, str] = {}
    for cmd in (
        "olc room 100",
        "olc obj 10311",
        "olc mob 10345",
        "olc shop 10370",
        "olc craft spice",
        "olc area newacad.are",
        "olc reset 100",
        "olc mudprog 10345",
        "olc clan The Empire",
        "olc planet Coruscant",
        "olc ship",
        "olc skill blaster",
        "olc command look",
        "olc help look",
    ):
        reply = _safe_cmd(imm, cmd, require_prompt=True)["body"]
        olc2_domains[cmd] = reply
        if "unknown olc" not in reply.lower() and "usage:" not in reply.lower():
            _safe_cmd(imm, "stop abort", require_prompt=True)
    out["olc2_domains"] = olc2_domains
    return out


def _probe_subsystems(imm: TelnetClient, mort: TelnetClient, crafts: list[dict[str, Any]]) -> dict[str, Any]:
    out: dict[str, Any] = {}

    # 1. Crafting
    craft_enter = _safe_cmd(imm, "craft", require_prompt=True)
    craft_list = _safe_cmd(imm, "list", require_prompt=True)
    craft_help = _safe_cmd(imm, "help", require_prompt=True)
    craft_infos: dict[str, str] = {}
    for cr in crafts:
        nm = cr.get("name", "")
        if nm:
            craft_infos[nm] = _safe_cmd(imm, f"info {nm}", require_prompt=True)["body"][:300]
    craft_cancel = _safe_cmd(imm, "cancel", require_prompt=True)
    out["craft"] = {
        "enter": craft_enter["body"],
        "list": craft_list["body"],
        "help": craft_help["body"],
        "recipes_info_sample": craft_infos,
        "cancel": craft_cancel["body"],
    }

    # 2. Shops & Repairs (use mortal speaking Common for repairman at 7312 too)
    _safe_cmd(imm, "goto 10321", require_prompt=True)
    shop_list = _safe_cmd(imm, "list", require_prompt=True)["body"]
    _safe_cmd(imm, "goto 7312", require_prompt=True)
    _safe_cmd(imm, "oinvoke 10308", require_prompt=True)
    _safe_cmd(imm, "drop vest", require_prompt=True)
    _safe_cmd(imm, f"transfer {MORT_NAME} 7312", require_prompt=True)
    mort.drain(0.2)
    _safe_cmd(mort, "get vest", require_prompt=True)
    repair_appraise = _safe_cmd(mort, "appraise vest", require_prompt=True)["body"]
    repair_cmd = _safe_cmd(mort, "repair vest", require_prompt=True)["body"]
    _safe_cmd(mort, "drop vest", require_prompt=True)
    _safe_cmd(imm, "purge vest", require_prompt=True)
    _safe_cmd(imm, f"transfer {MORT_NAME} 10300", require_prompt=True)
    mort.drain(0.2)
    out["shops_repairs"] = {
        "shop_10321_list": shop_list,
        "repair_7312_appraise": repair_appraise,
        "repair_7312_repair": repair_cmd,
    }

    # 3. Boards & Mail
    _safe_cmd(imm, "goto 100", require_prompt=True)
    out["boards_mail"] = {
        "boards": _safe_cmd(imm, "boards", require_prompt=True)["body"],
        "board": _safe_cmd(imm, "board", require_prompt=True)["body"],
        "note_list": _safe_cmd(imm, "note list", require_prompt=True)["body"],
        "mail_list": _safe_cmd(imm, "mail list", require_prompt=True)["body"],
    }

    # 4. Clans & Planets
    out["clans_planets"] = {
        "clans": _safe_cmd(imm, "clans", require_prompt=True)["body"],
        "planets": _safe_cmd(imm, "planets", require_prompt=True)["body"],
        "showclan_empire": _safe_cmd(imm, "showclan The Empire", require_prompt=True)["body"],
        "roster_empire": _safe_cmd(imm, "roster The Empire", require_prompt=True)["body"],
        "showplanet_coruscant": _safe_cmd(imm, "showplanet Coruscant", require_prompt=True)["body"],
        "clanbuyship": _safe_cmd(imm, "clanbuyship", require_prompt=True)["body"],
        "clansellship": _safe_cmd(imm, "clansellship", require_prompt=True)["body"],
    }

    # 5. Quests (aquest with spec_questmaster NPC)
    _safe_cmd(imm, "goto 11", require_prompt=True)
    _safe_cmd(imm, "minvoke 14", require_prompt=True)
    _safe_cmd(imm, "mset cat spec spec_questmaster", require_prompt=True)
    out["aquest"] = {
        "aquest_bare": _safe_cmd(imm, "aquest", require_prompt=True)["body"],
        "aquest_list": _safe_cmd(imm, "aquest list", require_prompt=True)["body"],
        "aquest_request": _safe_cmd(imm, "aquest request", require_prompt=True)["body"],
        "aquest_info": _safe_cmd(imm, "aquest info", require_prompt=True)["body"],
        "aquest_complete": _safe_cmd(imm, "aquest complete", require_prompt=True)["body"],
        "aquest_points": _safe_cmd(imm, "aquest points", require_prompt=True)["body"],
    }
    _safe_cmd(imm, "mpurge cat", require_prompt=True)

    # 6. Arena, Bounty, Trivia
    out["arena_bounty_trivia"] = {
        "arena": _safe_cmd(imm, "arena", require_prompt=True)["body"],
        "awho": _safe_cmd(imm, "awho", require_prompt=True)["body"],
        "ahall": _safe_cmd(imm, "ahall", require_prompt=True)["body"],
        "bet": _safe_cmd(imm, "bet", require_prompt=True)["body"],
        "bounties": _safe_cmd(imm, "bounties", require_prompt=True)["body"],
        "addbounty_bare": _safe_cmd(imm, "addbounty", require_prompt=True)["body"],
        "trivia_bare": _safe_cmd(imm, "trivia", require_prompt=True)["body"],
        "tscore": _safe_cmd(imm, "tscore", require_prompt=True)["body"],
        "tquestion": _safe_cmd(imm, "tquestion", require_prompt=True)["body"],
    }

    # 7. Space & Transit (including Rebel shipyard #1900 and gated space commands)
    _safe_cmd(imm, "goto 1900", require_prompt=True)
    yard_1900_look = _safe_cmd(imm, "look", require_prompt=True)["body"]
    yard_1900_ordership = _safe_cmd(imm, "ordership 17 ProbeRebel", require_prompt=True)["body"]
    _safe_cmd(imm, "goto 100", require_prompt=True)
    out["space_transit"] = {
        "starsystems": _safe_cmd(imm, "starsystems", require_prompt=True)["body"],
        "ships": _safe_cmd(imm, "ships", require_prompt=True)["body"],
        "allships": _safe_cmd(imm, "allships", require_prompt=True)["body"][:400],
        "allspeeders": _safe_cmd(imm, "allspeeders", require_prompt=True)["body"][:400],
        "rebel_yard_1900_look": yard_1900_look,
        "rebel_yard_1900_ordership": yard_1900_ordership,
        "fly": _safe_cmd(imm, "fly", require_prompt=True)["body"],
        "bomb": _safe_cmd(imm, "bomb", require_prompt=True)["body"],
        "upgradeship": _safe_cmd(imm, "upgradeship", require_prompt=True)["body"],
        "degradeship": _safe_cmd(imm, "degradeship", require_prompt=True)["body"],
        "cargo_bare": _safe_cmd(imm, "cargo", require_prompt=True)["body"],
        "cargo_search": _safe_cmd(imm, "cargo search", require_prompt=True)["body"],
        "buyship": _safe_cmd(imm, "buyship", require_prompt=True)["body"],
        "sellship": _safe_cmd(imm, "sellship", require_prompt=True)["body"],
        "findserin": _safe_cmd(imm, "findserin", require_prompt=True)["body"],
        "pluogus": _safe_cmd(imm, "pluogus", require_prompt=True)["body"],
        "transit_room_226": _safe_cmd(imm, "goto 226", require_prompt=True)["body"],
    }
    _safe_cmd(imm, "goto 100", require_prompt=True)

    # 8. Sample Force/Spell check (feel) & retired make* check
    out["magic_and_retired"] = {
        "feel_bare": _safe_cmd(imm, "feel", require_prompt=True)["body"],
        "feel_unknown": _safe_cmd(imm, "feel 'nonexistent'", require_prompt=True)["body"],
        "mortal_aquest": _safe_cmd(mort, "aquest", require_prompt=True)["body"],
        "mortal_board": _safe_cmd(mort, "board", require_prompt=True)["body"],
    }
    return out


def run_probe(keep_workspace: bool = False) -> dict[str, Any]:
    binary_path = _ensure_build_ready()
    run_dir = _stage_probe_run_dir(binary_path)
    cmds = _parse_tilde_stanzas(REPO_ROOT / "system/commands.dat", "#COMMAND")
    skills = _parse_tilde_stanzas(REPO_ROOT / "system/skills.dat", "#SKILL")
    crafts = _parse_tilde_stanzas(REPO_ROOT / "system/craft_recipes.dat", "#CRAFT")

    proc: SwripProcess | None = None
    imm: TelnetClient | None = None
    mort: TelnetClient | None = None
    try:
        proc = SwripProcess(run_dir)
        proc.start()
        boot = proc.wait_ready(timeout=35.0)
        if not boot.ready:
            raise RuntimeError(f"Server failed to boot:\n{boot.log_tail}")

        telnet_gmcp = _probe_telnet_and_gmcp(proc.port)

        # Log in Immtest and create & authorize Probemortal
        imm = TelnetClient("127.0.0.1", proc.port, timeout=10.0)
        _login_existing(imm, IMM_NAME, IMM_PASS)
        imm.drain(0.2)

        mort = TelnetClient("127.0.0.1", proc.port, timeout=10.0)
        mort.create_character(MORT_NAME, MORT_PASS)
        imm.drain(0.2)
        _safe_cmd(imm, f"authorize {MORT_NAME} yes", require_prompt=True)
        _safe_cmd(imm, f"mset {MORT_NAME} credits 50000", require_prompt=True)
        _safe_cmd(imm, f"transfer {MORT_NAME} 10300", require_prompt=True)
        mort.drain(0.3)

        help_cov = _probe_help_coverage(imm, cmds, skills)
        cmd_sweep = _probe_commands_sweep(imm, mort, cmds)
        olc_probe = _probe_olc_editors(imm)
        subsystems = _probe_subsystems(imm, mort, crafts)

        _safe_cmd(mort, "quit", timeout=2.0, require_prompt=False)
        mort.close()
        mort = None
        _safe_cmd(imm, "quit", timeout=2.0, require_prompt=False)
        imm.close()
        imm = None

        shutdown = proc.shutdown_clean(IMM_NAME, IMM_PASS, timeout=20.0)
        boot_text = proc.read_boot_log()
        runtime_bugs = [
            line.strip()
            for line in boot_text.splitlines()
            if "[*****] BUG:" in line or " BUG: " in line
        ]

        return {
            "meta": {
                "timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
                "build_root": str(BUILD_ROOT),
                "probe_run_dir": str(run_dir),
                "port": proc.port,
            },
            "boot": {
                "ready": boot.ready,
                "duration_s": round(boot.duration_s, 3),
                "area_count": boot.area_count,
                "boot_bug_lines": boot.bug_lines,
                "assign_gsn_failures": boot.assign_gsn_failures,
                "init_language_failures": boot.init_language_failures,
                "boot_errors": boot.boot_errors,
            },
            "telnet_gmcp": telnet_gmcp,
            "help_coverage": help_cov,
            "command_sweep": cmd_sweep,
            "olc_probe": olc_probe,
            "subsystems": subsystems,
            "shutdown_and_sanitizers": {
                "clean_exit": shutdown.clean_exit,
                "exit_code": shutdown.exit_code,
                "normal_termination": shutdown.normal_termination,
                "used_fallback_kill": shutdown.used_fallback_kill,
                "duration_s": round(shutdown.duration_s, 3),
                "sanitizer_clean": shutdown.sanitizer_report.clean,
                "asan_errors": shutdown.sanitizer_report.asan_errors,
                "ubsan_errors": shutdown.sanitizer_report.ubsan_errors,
                "lsan_leaks": shutdown.sanitizer_report.lsan_leaks,
                "leaked_bytes": shutdown.sanitizer_report.leaked_bytes,
                "leaked_allocations": shutdown.sanitizer_report.leaked_allocations,
                "runtime_bug_lines": runtime_bugs,
            },
        }
    finally:
        for cli in (mort, imm):
            if cli is not None:
                try:
                    cli.close()
                except Exception:
                    pass
        if proc is not None and proc.is_running():
            proc.terminate()
        if not keep_workspace and run_dir.exists():
            shutil.rmtree(run_dir, ignore_errors=True)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json-out", type=Path, default=DEFAULT_OUT)
    parser.add_argument("--keep-workspace", action="store_true")
    parser.add_argument("--_inside-netns", action="store_true", help=argparse.SUPPRESS)
    args = parser.parse_args(argv)

    if not _in_private_netns():
        if args._inside_netns:
            raise RuntimeError("Failed to enter non-root loopback-only private network namespace")
        _ensure_build_ready()
        cmd = [
            "unshare",
            "--user",
            "--map-root-user",
            "--net",
            "sh",
            "-c",
            'ip link set lo up && exec unshare --user --map-user=1000 --map-group=1000 "$@"',
            "sh",
            sys.executable,
            "-B",
            str(Path(__file__).resolve()),
            "--_inside-netns",
            "--json-out",
            str(args.json_out),
        ]
        if args.keep_workspace:
            cmd.append("--keep-workspace")
        proc = subprocess.run(cmd, check=False)
        return proc.returncode

    payload = run_probe(keep_workspace=args.keep_workspace)
    args.json_out.parent.mkdir(parents=True, exist_ok=True)
    args.json_out.write_text(json.dumps(payload, indent=2), encoding="utf-8")

    sd = payload["shutdown_and_sanitizers"]
    hc = payload["help_coverage"]
    cs = payload["command_sweep"]
    print(
        json.dumps(
            {
                "boot_areas": payload["boot"]["area_count"],
                "telnet_gmcp_modules": payload["telnet_gmcp"]["gmcp"]["modules_observed"],
                "help_cmd_missing": hc["commands_missing_help_count"],
                "help_skill_missing": hc["skills_missing_help_count"],
                "imm_probed": cs["immortal"]["probed_count"],
                "imm_summary": cs["immortal"]["summary_counts"],
                "mort_probed": cs["mortal"]["probed_count"],
                "mort_summary": cs["mortal"]["summary_counts"],
                "clean_exit": sd["clean_exit"],
                "sanitizer_clean": sd["sanitizer_clean"],
                "runtime_bugs": len(sd["runtime_bug_lines"]),
            },
            indent=2,
        )
    )
    return 0 if sd["clean_exit"] and sd["sanitizer_clean"] else 1


if __name__ == "__main__":
    sys.exit(main())
