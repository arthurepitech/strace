import { describe, expect, it } from "vitest";
import { callInfo, descriptorName, errorMeaning, signalMeaning } from "../../src/explain/knowledge";
import { parseLine, splitArguments } from "../../src/explain/parse";
import { compareTraces, summarize } from "../../src/explain/summary";

const parseTrace = (lines: string[]) => lines.map(parseLine);

describe("splitArguments", () => {
  it("splits on top level commas only", () => {
    expect(splitArguments('1, "a, b", [2, 3], {x=1, y=2}, f(4, 5)')).toEqual(['1', '"a, b"', "[2, 3]", "{x=1, y=2}", "f(4, 5)"]);
  });

  it("handles escaped quotes and empty argument lists", () => {
    expect(splitArguments('"say \\"hi\\", ok", 2')).toEqual(['"say \\"hi\\", ok"', "2"]);
    expect(splitArguments("")).toEqual([]);
  });
});

describe("parseLine", () => {
  it("reads a decoded call and its result", () => {
    const line = parseLine('write(1, "hello\\n", 6)                  = 6');
    expect(line).toEqual({ kind: "call", name: "write", args: ["1", '"hello\\n"', "6"], result: { kind: "value", text: "6", comment: null }, hex: false });
  });

  it("reads errors, restarts and calls that do not return", () => {
    expect(parseLine('open("missing.txt", O_RDONLY|O_LARGEFILE) = -1 ENOENT (No such file or directory)')).toMatchObject({
      result: { kind: "error", errno: "ENOENT", message: "No such file or directory" },
    });
    expect(parseLine("read(0, 0xbf, 1) = ? ERESTARTSYS (To be restarted if SA_RESTART is set)")).toMatchObject({
      result: { kind: "interrupted", code: "ERESTARTSYS" },
    });
    expect(parseLine("exit_group(0)                           = ?")).toMatchObject({ kind: "call", result: { kind: "none" } });
  });

  it("recognizes the hexadecimal form of the subject", () => {
    expect(parseLine("write(0x1, 0x7ef23a43, 0x4) = 0x4")).toMatchObject({ hex: true });
    expect(parseLine("exit_group(0) = ?")).toMatchObject({ hex: true });
    expect(parseLine("fcntl(3, F_GETFL) = 0x8002 (flags O_RDWR|O_LARGEFILE)")).toMatchObject({
      hex: false,
      result: { kind: "value", text: "0x8002", comment: "flags O_RDWR|O_LARGEFILE" },
    });
  });

  it("reads signals, the end, notices and program output", () => {
    expect(parseLine("--- SIGUSR1 {si_signo=SIGUSR1, si_code=SI_USER, si_pid=42, si_uid=0} ---")).toMatchObject({ kind: "signal", signal: "SIGUSR1" });
    expect(parseLine("+++ exited with 3 +++")).toEqual({ kind: "exit", code: 3 });
    expect(parseLine("+++ killed by SIGSEGV (core dumped) +++")).toEqual({ kind: "killed", signal: "SIGSEGV", core: true });
    expect(parseLine("./strace: Process 42 attached")).toMatchObject({ kind: "notice" });
    expect(parseLine("[ Process PID=42 runs in 32 bit mode. ]")).toMatchObject({ kind: "notice" });
    expect(parseLine("nanosleep({tv_sec=0, tv_nsec=500000000},  <detached ...>")).toMatchObject({ kind: "unfinished", name: "nanosleep" });
    expect(parseLine("hello")).toEqual({ kind: "output", text: "hello" });
    expect(parseLine("child 12 ended with 7")).toEqual({ kind: "output", text: "child 12 ended with 7" });
  });
});

describe("summarize", () => {
  it("counts calls, failures, signals and the end", () => {
    const summary = summarize(
      parseTrace([
        'open("a", O_RDONLY) = 3',
        'open("b", O_RDONLY) = -1 ENOENT (No such file or directory)',
        "close(42) = -1 EBADF (Bad file descriptor)",
        "--- SIGUSR1 {si_signo=SIGUSR1} ---",
        "exit_group(0) = ?",
        "+++ exited with 0 +++",
      ]),
    );
    expect(summary.calls).toBe(4);
    expect(summary.byName).toEqual([["open", 2], ["close", 1], ["exit_group", 1]]);
    expect(summary.failures).toEqual([{ name: "open", errno: "ENOENT", line: 1 }, { name: "close", errno: "EBADF", line: 2 }]);
    expect(summary.signals).toEqual(["SIGUSR1"]);
    expect(summary.end).toEqual({ kind: "exit", code: 0 });
    expect(summary.hex).toBe(false);
  });

  it("knows a hexadecimal trace and a killed program", () => {
    const summary = summarize(parseTrace(["write(0x1, 0x10, 0x4) = 0x4", "+++ killed by SIGSEGV +++"]));
    expect(summary.hex).toBe(true);
    expect(summary.end).toEqual({ kind: "killed", signal: "SIGSEGV" });
  });
});

describe("compareTraces", () => {
  it("masks process ids and the tracer's environment address", () => {
    const ours = ['execve("./x", ["./x"], 0xbf801234 /* 3 vars */) = 0', "getpid()                                = 41", "kill(41, SIGUSR1) = 0"];
    const theirs = ['execve("./x", ["./x"], 0xbfff9876 /* 3 vars */) = 0', "getpid()                                = 57", "kill(57, SIGUSR1) = 0"];
    expect(compareTraces(ours, theirs)).toEqual({ same: 3, differences: [] });
  });

  it("lists the lines that differ, and missing ones", () => {
    expect(compareTraces(["close(3) = 0", "a"], ["close(4) = 0"])).toEqual({
      same: 0,
      differences: [{ ours: "close(3) = 0", theirs: "close(4) = 0" }, { ours: "a", theirs: null }],
    });
  });
});

describe("knowledge", () => {
  it("explains calls, errors, signals and the standard descriptors", () => {
    expect(callInfo("write")?.args).toHaveLength(3);
    expect(callInfo("no_such_call")).toBeUndefined();
    expect(errorMeaning("ENOENT")).toMatch(/no file/);
    expect(errorMeaning("EWHATEVER")).toMatch(/failed/);
    expect(signalMeaning("SIGSEGV")).toMatch(/memory/);
    expect(signalMeaning("SIGWINCH")).toMatch(/notification/);
    expect(descriptorName("1")).toMatch(/stdout/);
    expect(descriptorName("7")).toBeNull();
  });
});
