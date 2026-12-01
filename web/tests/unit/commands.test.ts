import { describe, expect, it } from "vitest";
import { complete, parseCommand } from "../../src/core/commands";
import { colorize } from "../../src/ui/colorize";

describe("parseCommand", () => {
  it("keeps help, clear and compare on the page, and sends the rest to the guest", () => {
    expect(parseCommand("help")).toEqual({ kind: "help" });
    expect(parseCommand("  clear ")).toEqual({ kind: "clear" });
    expect(parseCommand("compare ./files")).toEqual({ kind: "compare", program: "./files" });
    expect(parseCommand("compare")).toMatchObject({ kind: "usage" });
    expect(parseCommand("./strace -s ./hello")).toEqual({ kind: "guest", line: "./strace -s ./hello" });
  });
});

describe("complete", () => {
  const words = ["./strace", "./signals", "./sleeper", "signals.c"];

  it("completes a unique word and adds a space", () => {
    expect(complete("./str", words)).toEqual({ line: "./strace ", candidates: ["./strace"] });
  });

  it("completes the common prefix of several words", () => {
    expect(complete("./strace -s ./s", words)).toEqual({ line: "./strace -s ./s", candidates: ["./strace", "./signals", "./sleeper"] });
    expect(complete("./strace -s ./si", words)).toEqual({ line: "./strace -s ./signals ", candidates: ["./signals"] });
  });

  it("leaves the line alone without a match", () => {
    expect(complete("xyz", words)).toEqual({ line: "xyz", candidates: [] });
  });
});

describe("colorize", () => {
  it("styles the parts of a call", () => {
    const segments = colorize('open("missing.txt", O_RDONLY) = -1 ENOENT (No such file or directory)');
    expect(segments[0]).toEqual({ text: "open", className: "t-call" });
    expect(segments).toContainEqual({ text: '"missing.txt"', className: "t-string" });
    expect(segments).toContainEqual({ text: "O_RDONLY", className: "t-flag" });
    expect(segments.at(-1)).toEqual({ text: "-1 ENOENT (No such file or directory)", className: "t-error" });
    expect(segments.map((segment) => segment.text).join("")).toBe('open("missing.txt", O_RDONLY) = -1 ENOENT (No such file or directory)');
  });

  it("styles signals, the end and the program's own output", () => {
    expect(colorize("--- SIGSEGV {si_signo=SIGSEGV} ---")).toEqual([{ text: "--- SIGSEGV {si_signo=SIGSEGV} ---", className: "t-signal" }]);
    expect(colorize("+++ exited with 3 +++")[0]?.className).toBe("t-end t-end--failed");
    expect(colorize("hello")).toEqual([{ text: "hello", className: "t-output" }]);
  });
});
