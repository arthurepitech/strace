import { readFileSync } from "node:fs";
import { describe, expect, it } from "vitest";
import { imageLabel, parsePatterns, parseRecording, shortSha, subjectCheck, summary } from "../../src/subject/recording";

const COMMIT = "0123456789abcdef0123456789abcdef01234567";

const ptrace = (changes: Record<string, unknown> = {}) => ({
  requests: ["PTRACE_GETREGS", "PTRACE_SINGLESTEP"],
  refused: [],
  execve: ["/work/strace", "/work/strace"],
  children: 1,
  traced_program: "/work/tests/fixtures/bin/sleeper_static",
  passed: true,
  ...changes,
});

const binary = (functions: unknown[], libraries = ["libc.so.6"], name = "strace", trace: unknown = ptrace()) => ({
  binary: name,
  libraries,
  functions,
  startup: ["__libc_start_main", "__cxa_finalize"],
  ptrace: trace,
});

/** A recording as ci/check_subject.py writes it, with optional changes. */
function recording(changes: Record<string, unknown> = {}): Record<string, unknown> {
  return {
    commit: COMMIT,
    runner: "Linux x86_64, Debian GNU/Linux 12 (bookworm)",
    compiler: "cc (Debian 12.2.0-14+deb12u1) 12.2.0",
    allowed_libraries: ["libc.so.6", "libelf.so.1", "libm.so.6"],
    forbidden: ["execl*", "system"],
    forbidden_ptrace_requests: ["PTRACE_SYSCALL", "PTRACE_SYSEMU"],
    image: "debian:bookworm-20251117@sha256:3d957cd5e0693cf44cbb65aa43033fb701443df6b0afa4dcc9293c9bb7a258f9",
    makefile: { fclean: true, all: true, clean: true, re: true, "-C bonus all": true },
    binaries: [
      binary([
        { name: "ptrace", library: "libc.so.6", authorized: true },
        { name: "execve", library: "libc.so.6", authorized: true },
      ]),
    ],
    passed: true,
    ...changes,
  };
}

describe("subjectCheck", () => {
  it("verifies only a passing recording of the commit the site is built from", () => {
    expect(subjectCheck(recording(), COMMIT).state).toBe("verified");
  });

  it("says so when the recording comes from another commit", () => {
    const check = subjectCheck(recording(), "fedcba9876543210fedcba9876543210fedcba98");
    expect(check).toMatchObject({ state: "other-commit", buildCommit: "fedcba9876543210fedcba9876543210fedcba98" });
  });

  it("cannot verify a site built outside CI, which does not know its commit", () => {
    expect(subjectCheck(recording(), undefined).state).toBe("unknown-build");
    expect(subjectCheck(recording(), "").state).toBe("unknown-build");
  });

  it("reports a failure the passed flag would hide", () => {
    const refused = [
      recording({ binaries: [binary([{ name: "system", library: "libc.so.6", authorized: false }])] }),
      recording({ binaries: [binary([], ["libc.so.6", "libcurl.so.4"])] }),
      recording({ binaries: [binary([], ["libc.so.6"], "strace", ptrace({ refused: ["PTRACE_SYSCALL"] }))] }),
      recording({ binaries: [binary([]), binary([], ["libc.so.6"], "bonus/strace", ptrace({ passed: false }))] }),
      recording({ makefile: { re: false, all: true } }),
      recording({ passed: false }),
    ];
    for (const raw of refused) expect(subjectCheck(raw, COMMIT).state).toBe("failed");
  });

  it("treats a missing or malformed recording as no recording", () => {
    const malformed = [
      undefined,
      null,
      "{}",
      [],
      {},
      recording({ commit: 42 }),
      recording({ binaries: [] }),
      recording({ passed: "yes" }),
      recording({ binaries: [binary([], ["libc.so.6"], "strace", null)] }),
      recording({ allowed_libraries: undefined }),
      recording({ binaries: [binary([{ name: "puts" }])] }),
    ];
    for (const raw of malformed) expect(subjectCheck(raw, COMMIT).state).toBe("missing");
  });
});

describe("parseRecording", () => {
  it("sorts the functions and judges each library against the allowed ones", () => {
    const parsed = parseRecording(recording({ binaries: [binary([], ["libc.so.6", "libcurl.so.4"])] }));
    expect(parsed?.libraries).toEqual([
      { name: "libc.so.6", authorized: true },
      { name: "libcurl.so.4", authorized: false },
    ]);
    expect(parseRecording(recording())?.functions.map((entry) => entry.name)).toEqual(["execve", "ptrace"]);
    expect(parseRecording(recording())?.startup).toEqual(["__cxa_finalize", "__libc_start_main"]);
    expect(parseRecording(recording())?.makefile).toContainEqual({ rule: "re", works: true });
    expect(parseRecording(recording())?.ptrace.programs).toEqual(["/work/strace"]);
  });
});

describe("two builds", () => {
  const both = recording({
    binaries: [
      binary([{ name: "write", library: "libc.so.6", authorized: true }]),
      binary(
        [
          { name: "write", library: "libc.so.6", authorized: true },
          { name: "qsort", library: "libc.so.6", authorized: true },
        ],
        ["libc.so.6", "libm.so.6"],
        "bonus/strace",
        ptrace({ requests: ["PTRACE_GETREGS", "PTRACE_SINGLESTEP", "PTRACE_SEIZE"], execve: ["/work/bonus/strace"] }),
      ),
    ],
  });

  it("lists each function once, with the builds that import it", () => {
    expect(parseRecording(both)?.functions).toEqual([
      { name: "qsort", authorized: true, binaries: ["bonus/strace"] },
      { name: "write", authorized: true, binaries: ["strace", "bonus/strace"] },
    ]);
    expect(parseRecording(both)?.binaries).toEqual(["strace", "bonus/strace"]);
  });

  it("gathers the libraries, the requests and the programs of both", () => {
    const parsed = parseRecording(both);
    expect(parsed?.libraries.map((entry) => entry.name)).toEqual(["libc.so.6", "libm.so.6"]);
    expect(parsed?.ptrace.requests).toEqual(["PTRACE_GETREGS", "PTRACE_SEIZE", "PTRACE_SINGLESTEP"]);
    expect(parsed?.ptrace.programs).toEqual(["/work/bonus/strace", "/work/strace"]);
    expect(subjectCheck(both, COMMIT).state).toBe("verified");
  });

  it("names the image of the check with enough of its digest to compare", () => {
    expect(imageLabel(parseRecording(both)?.image ?? "")).toBe("debian:bookworm-20251117 (sha256:3d957cd5e069)");
    expect(imageLabel("")).toBe("");
    expect(imageLabel("debian:bookworm")).toBe("debian:bookworm");
  });
});

describe("summary", () => {
  it("counts the imported functions and says whether all are authorized", () => {
    const parsed = parseRecording(recording());
    expect(parsed && summary(parsed)).toBe("2 functions imported, all authorized by the subject");
    const one = parseRecording(recording({ binaries: [binary([{ name: "exit", library: "libc.so.6", authorized: true }])] }));
    expect(one && summary(one)).toBe("1 function imported, all authorized by the subject");
    const refused = parseRecording(recording({ binaries: [binary([{ name: "popen", library: "libc.so.6", authorized: false }])] }));
    expect(refused && summary(refused)).toBe("1 function imported, 1 not authorized by the subject");
  });

  it("shortens a commit like git does", () => {
    expect(shortSha(COMMIT)).toBe("0123456");
  });
});

describe("parsePatterns", () => {
  it("skips comments and blank lines", () => {
    expect(parsePatterns("# rule\nexecl*\n\n  system  \n# end\n")).toEqual(["execl*", "system"]);
  });

  it("reads the lists the CI check uses", () => {
    const read = (name: string) => parsePatterns(readFileSync(new URL(`../../../subject/${name}`, import.meta.url), "utf8"));
    expect(read("allowed-libraries.txt")).toEqual(["libc.so.6", "libelf.so.1", "libm.so.6"]);
    expect(read("forbidden-functions.txt")).toEqual(expect.arrayContaining(["execl*", "execv", "system", "popen", "posix_spawn*"]));
    expect(read("forbidden-functions.txt")).not.toContain("execve");
    expect(read("forbidden-ptrace-requests.txt")).toEqual(expect.arrayContaining(["PTRACE_SYSCALL", "PTRACE_SYSEMU"]));
  });
});
