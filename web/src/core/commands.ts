/**
 * What the page does itself: help, clear, compare. Every other line goes to the shell of
 * the guest. Pure: unit tested.
 */
type PageCommand =
  | { kind: "help" }
  | { kind: "clear" }
  | { kind: "compare"; program: string }
  | { kind: "guest"; line: string }
  | { kind: "usage"; message: string };

export function parseCommand(raw: string): PageCommand {
  const line = raw.trim();
  const [word, ...rest] = line.split(/\s+/);
  if (word === "help") return { kind: "help" };
  if (word === "clear") return { kind: "clear" };
  if (word === "compare") {
    const program = rest.join(" ");
    if (program === "") return { kind: "usage", message: "usage: compare ./program [arguments], for example compare ./files" };
    return { kind: "compare", program };
  }
  return { kind: "guest", line };
}

export const HELP = [
  "./strace -s ./PROGRAM   trace a program, arguments decoded",
  "./strace ./PROGRAM      the same, in hexadecimal (the subject's default output)",
  "./strace -p PID         attach to a running process; Stop (or Ctrl-C) detaches",
  "strace ./PROGRAM        the real strace 6.1, to compare",
  "compare ./PROGRAM       both, side by side, and the differences",
  "ls, cat FILE.c          the samples and their sources",
  "./sleeper & ./strace -s -p $!   attach to a program started in the background",
  "clear                   empty the screen",
];

export interface Completion {
  line: string;
  candidates: string[];
}

/** Completes the last word against the commands and the files of the guest's directory. */
export function complete(line: string, words: string[]): Completion {
  const start = line.lastIndexOf(" ") + 1;
  const prefix = line.slice(start);
  const candidates = words.filter((word) => word.startsWith(prefix));
  if (candidates.length === 0) return { line, candidates };
  let common = candidates[0] as string;
  for (const candidate of candidates) while (!candidate.startsWith(common)) common = common.slice(0, -1);
  const suffix = candidates.length === 1 ? " " : "";
  return { line: line.slice(0, start) + common + suffix, candidates };
}
