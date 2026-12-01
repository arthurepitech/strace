import type { TraceLine } from "./parse";

export interface RunSummary {
  calls: number;
  byName: [string, number][];
  failures: { name: string; errno: string; line: number }[];
  signals: string[];
  end: { kind: "exit"; code: number } | { kind: "killed"; signal: string } | null;
  hex: boolean;
}

/** Counts what a trace shows. Pure: unit tested. */
export function summarize(lines: TraceLine[]): RunSummary {
  const counts = new Map<string, number>();
  const summary: RunSummary = { calls: 0, byName: [], failures: [], signals: [], end: null, hex: false };
  let hexCalls = 0;
  lines.forEach((line, index) => {
    if (line.kind === "call") {
      summary.calls++;
      if (line.hex) hexCalls++;
      counts.set(line.name, (counts.get(line.name) ?? 0) + 1);
      if (line.result.kind === "error") summary.failures.push({ name: line.name, errno: line.result.errno, line: index });
    } else if (line.kind === "signal") {
      summary.signals.push(line.signal);
    } else if (line.kind === "exit") {
      summary.end = { kind: "exit", code: line.code };
    } else if (line.kind === "killed") {
      summary.end = { kind: "killed", signal: line.signal };
    }
  });
  summary.byName = [...counts.entries()].sort((a, b) => b[1] - a[1] || a[0].localeCompare(b[0]));
  summary.hex = summary.calls > 0 && hexCalls === summary.calls;
  return summary;
}

/** Process ids and the address of the tracer's own environment differ from one run to another. */
function normalize(text: string): string {
  return text
    .replace(/^(execve\(.*\], )0x[0-9a-f]+ /, "$1ENVP ")
    .replace(/^((?:getpid|gettid|set_tid_address|fork|vfork|clone|wait4|waitpid)\(.*\)\s+= )\d+$/, "$1PID")
    .replace(/^((?:kill|tkill|wait4|waitpid)\()\d+,/, "$1PID,")
    .replace(/si_pid=\d+/g, "si_pid=PID")
    .replace(/si_utime=\d+, si_stime=\d+/g, "si_utime=T, si_stime=T");
}

export interface Comparison {
  same: number;
  differences: { ours: string | null; theirs: string | null }[];
}

/** Lines of two traces, in order, once run-dependent values are masked. Pure: unit tested. */
export function compareTraces(ours: string[], theirs: string[]): Comparison {
  const a = ours.map(normalize);
  const b = theirs.map(normalize);
  const comparison: Comparison = { same: 0, differences: [] };
  for (let i = 0; i < Math.max(a.length, b.length); i++) {
    if (a[i] === b[i]) comparison.same++;
    else comparison.differences.push({ ours: ours[i] ?? null, theirs: theirs[i] ?? null });
  }
  return comparison;
}
