/** One line of strace's output, read back. Pure: unit tested. */
export type TraceLine =
  | { kind: "call"; name: string; args: string[]; result: CallResult; hex: boolean }
  | { kind: "unfinished"; name: string; args: string[] }
  | { kind: "signal"; signal: string; details: string }
  | { kind: "exit"; code: number }
  | { kind: "killed"; signal: string; core: boolean }
  | { kind: "notice"; text: string }
  | { kind: "output"; text: string };

type CallResult =
  | { kind: "value"; text: string; comment: string | null }
  | { kind: "error"; errno: string; message: string }
  | { kind: "interrupted"; code: string; message: string }
  | { kind: "none" };

const CALL = /^([a-z_][a-z_0-9]*)\((.*)\) += (.+)$/;
const RESULT_ERROR = /^-1 (E[A-Z0-9]+) \((.*)\)$/;
const RESULT_RESTART = /^\? (ERESTART[A-Z_]*) \((.*)\)$/;
const RESULT_VALUE = /^(\S+)(?: \((.*)\))?$/;
const HEX = /^(0x[0-9a-f]+|0)$/;
const CLOSERS: Record<string, string> = { "(": ")", "[": "]", "{": "}" };

/** Splits arguments on the commas that are not inside a string, a list or a structure. */
export function splitArguments(text: string): string[] {
  const args: string[] = [];
  const stack: string[] = [];
  let current = "";
  let quoted = false;
  for (let i = 0; i < text.length; i++) {
    const c = text[i] as string;
    current += c;
    if (quoted) {
      if (c === "\\") current += text[++i] ?? "";
      else if (c === '"') quoted = false;
    } else if (c === '"') {
      quoted = true;
    } else if (c in CLOSERS) {
      stack.push(CLOSERS[c] as string);
    } else if (c === stack.at(-1)) {
      stack.pop();
    } else if (c === "," && stack.length === 0) {
      args.push(current.slice(0, -1).trim());
      current = "";
    }
  }
  if (current.trim() !== "" || args.length > 0) args.push(current.trim());
  return args;
}

function parseResult(text: string): CallResult {
  if (text === "?") return { kind: "none" };
  const error = RESULT_ERROR.exec(text);
  if (error !== null) return { kind: "error", errno: error[1] as string, message: error[2] as string };
  const restart = RESULT_RESTART.exec(text);
  if (restart !== null) return { kind: "interrupted", code: restart[1] as string, message: restart[2] as string };
  const value = RESULT_VALUE.exec(text);
  return { kind: "value", text: value?.[1] ?? text, comment: value?.[2] ?? null };
}

export function parseLine(text: string): TraceLine {
  let match = /^--- (SIG[A-Z0-9_]+) (.*) ---$/.exec(text);
  if (match !== null) return { kind: "signal", signal: match[1] as string, details: match[2] as string };
  match = /^\+\+\+ exited with (\d+) \+\+\+$/.exec(text);
  if (match !== null) return { kind: "exit", code: Number(match[1]) };
  match = /^\+\+\+ killed by (SIG[A-Z0-9_]+)( \(core dumped\))? \+\+\+$/.exec(text);
  if (match !== null) return { kind: "killed", signal: match[1] as string, core: match[2] !== undefined };
  if (/^(\S*strace: |\[ Process PID=)/.test(text)) return { kind: "notice", text };
  match = /^([a-z_][a-z_0-9]*)\((.*?),? +<detached \.\.\.>$/.exec(text);
  if (match !== null) return { kind: "unfinished", name: match[1] as string, args: splitArguments(match[2] as string) };
  match = CALL.exec(text);
  if (match === null) return { kind: "output", text };
  const args = splitArguments(match[2] as string);
  const result = parseResult(match[3] as string);
  const hex = args.every((arg) => HEX.test(arg)) && (result.kind === "none" || (result.kind === "value" && HEX.test(result.text)));
  return { kind: "call", name: match[1] as string, args, result, hex };
}
