#!/usr/bin/env python3
"""Compares this strace with the real one on every case of a list.

Usage: compare_strace.py ./strace [--cases FILE] [--raw-constants] (after
`make fixtures`). Both tracers run the same command with address space
randomization off, so that they see the same addresses. Mode -s is compared
with strace's default output, mode hex with `strace -e raw=all`, whose
padding and decoded errors are turned into the raw notation first. With
--raw-constants, the real strace runs with -X raw: it prints its constants
and flags as numbers, as the program does (naming them is a bonus). Values
that change from one run to another (process ids, random bytes, the address
of the tracer's own environment) are masked on both sides.

Environment: REAL_STRACE (default strace), ONLY (case names, separated by
commas), JOBS. ASAN_OPTIONS and UBSAN_OPTIONS are passed on to both tracers.
"""

from __future__ import annotations

import argparse
import difflib
import errno
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent
BIN = ROOT / "fixtures" / "bin"
RESTART_CODES = {
    "ERESTARTSYS": 512,
    "ERESTARTNOINTR": 513,
    "ERESTARTNOHAND": 514,
    "ERESTART_RESTARTBLOCK": 516,
}
PID_CALLS = (
    "getpid|gettid|getppid|set_tid_address|fork|vfork|clone|clone3|wait4|waitpid"
)
MASKS = [
    (re.compile(r"^(execve\(.*\], )0x[0-9a-f]+ "), r"\1ENVP "),
    (
        re.compile(r"^execve\(0x[0-9a-f]+, 0x[0-9a-f]+, 0x[0-9a-f]+\)"),
        "execve(PATH, ARGV, ENVP)",
    ),
    (re.compile(rf"^({PID_CALLS})\((.*)\)( +)= (0x)?[0-9a-f]+$"), r"\1(\2)\3= PID"),
    (re.compile(r"^(wait4|waitpid|kill|tkill)\((0x)?-?[0-9a-f]+,"), r"\1(PID,"),
    (re.compile(r"^tgkill\((0x)?[0-9a-f]+, (0x)?[0-9a-f]+,"), "tgkill(PID, PID,"),
    (re.compile(r"si_pid=\d+"), "si_pid=PID"),
    (re.compile(r"si_utime=\d+, si_stime=\d+"), "si_utime=T, si_stime=T"),
    (re.compile(r"^getrandom\(\"[^\"]*\"(\.\.\.)?,"), 'getrandom("RANDOM",'),
    (re.compile(r"^\[ Process PID=\d+ "), "[ Process PID=PID "),
    (re.compile(r"^(strace: Process )\d+"), r"\1PID"),
]
RAW_ERROR = re.compile(r"= (-1 (E[A-Z0-9]+)|\? (ERESTART[A-Z_]+)) \(.*\)$")


@dataclass
class Case:
    name: str
    mode: str
    command: str


@dataclass
class Run:
    trace: list[str]
    stdout: bytes
    code: int


def mask(lines: list[str]) -> list[str]:
    masked = []
    for line in lines:
        for pattern, replacement in MASKS:
            line = pattern.sub(replacement, line)
        masked.append(line)
    return masked


def raw_error(match: re.Match[str]) -> str:
    name = match.group(2) or match.group(3)
    number = RESTART_CODES.get(name) or getattr(errno, name)
    return f"= {2**64 - number:#x}"


def from_raw_notation(lines: list[str]) -> list[str]:
    """strace -e raw=all pads results to column 40 and still names errors."""
    converted = []
    for line in lines:
        if re.match(r"^[a-z_0-9]+\(", line):
            line = re.sub(r"\) +=", ") =", line, count=1)
            line = RAW_ERROR.sub(raw_error, line)
        converted.append(line)
    return converted


def run(command: list[str]) -> Run:
    environment = {"PATH": "/usr/bin:/bin"}
    environment.update(
        {
            name: os.environ[name]
            for name in ("ASAN_OPTIONS", "UBSAN_OPTIONS")
            if name in os.environ
        }
    )
    done = subprocess.run(
        ["setarch", "-R", *command],
        cwd=BIN,
        env=environment,
        stdin=subprocess.DEVNULL,
        capture_output=True,
        timeout=3600,
        check=False,
    )
    return Run(
        done.stderr.decode(errors="replace").splitlines(), done.stdout, done.returncode
    )


def compare(ours: Path, real: list[str], case: Case) -> list[str]:
    words = (
        case.command.split("\t") if "\t" in case.command else case.command.split(" ")
    )
    if case.mode == "hex":
        expected = run([*real, "-e", "raw=all", *words])
        got = run([str(ours), *words])
        expected.trace = from_raw_notation(expected.trace)
    else:
        expected = run([*real, *words])
        got = run([str(ours), "-s", *words])
    want, have = mask(expected.trace), mask(got.trace)
    problems = []
    if want != have:
        problems += list(
            difflib.unified_diff(want, have, "strace", "ours", n=1, lineterm="")
        )[:40]
    if expected.stdout != got.stdout:
        problems.append("the program printed something else:")
        problems += list(
            difflib.unified_diff(
                expected.stdout.decode(errors="replace").splitlines(),
                got.stdout.decode(errors="replace").splitlines(),
                "under strace",
                "under ours",
                n=0,
                lineterm="",
            )
        )[:20]
    if expected.code != got.code:
        problems.append(f"exit code {got.code}, strace {expected.code}")
    return problems


def read_cases(path: Path) -> list[Case]:
    cases = []
    for line in path.read_text().splitlines():
        if line and not line.startswith("#"):
            name, mode, command = line.split("|", 2)
            cases.append(Case(name, mode, command))
    only = os.environ.get("ONLY")
    return [case for case in cases if only is None or case.name in only.split(",")]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("strace", type=Path, help="the strace to compare")
    parser.add_argument("--cases", type=Path, default=ROOT / "cases.txt")
    parser.add_argument("--raw-constants", action="store_true")
    options = parser.parse_args()
    ours = options.strace.resolve()
    real = [os.environ.get("REAL_STRACE", "strace")]
    if options.raw_constants:
        real += ["-X", "raw"]
    cases = read_cases(options.cases)
    failed = 0
    with ThreadPoolExecutor(max_workers=int(os.environ.get("JOBS", "1"))) as pool:
        for case, problems in zip(
            cases, pool.map(lambda case: compare(ours, real, case), cases)
        ):
            if problems:
                failed += 1
                print(f"FAIL {case.name} ({case.mode} {case.command})")
                print("\n".join(f"  {line}" for line in problems))
            else:
                print(f"ok   {case.name}", flush=True)
    print(f"compare: {len(cases) - failed} passed, {failed} failed", flush=True)
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
