import { parseLine } from "../explain/parse";

interface Segment {
  text: string;
  className?: string;
}

const TOKEN = /("(?:[^"\\]|\\.)*"(?:\.\.\.)?)|(\b[A-Z][A-Z0-9_]{2,}\b)|(\b0x[0-9a-f]+\b|-?\b\d+\b)/g;

function argumentSegments(text: string): Segment[] {
  const segments: Segment[] = [];
  let last = 0;
  for (const match of text.matchAll(TOKEN)) {
    if (match.index > last) segments.push({ text: text.slice(last, match.index) });
    const className = match[1] !== undefined ? "t-string" : match[2] !== undefined ? "t-flag" : "t-number";
    segments.push({ text: match[0], className });
    last = match.index + match[0].length;
  }
  if (last < text.length) segments.push({ text: text.slice(last) });
  return segments;
}

/** Splits one line of the terminal into styled pieces. Pure: unit tested. */
export function colorize(text: string): Segment[] {
  const line = parseLine(text);
  switch (line.kind) {
    case "call": {
      const open = text.indexOf("(");
      const equals = text.lastIndexOf(" = ");
      const result = text.slice(equals + 3);
      const close = text.lastIndexOf(")", equals);
      return [
        { text: line.name, className: "t-call" },
        { text: "(" },
        ...argumentSegments(text.slice(open + 1, close)),
        { text: text.slice(close, equals + 3) },
        { text: result, className: line.result.kind === "error" || line.result.kind === "interrupted" ? "t-error" : "t-result" },
      ];
    }
    case "signal":
      return [{ text, className: "t-signal" }];
    case "exit":
      return [{ text, className: line.code === 0 ? "t-end" : "t-end t-end--failed" }];
    case "killed":
      return [{ text, className: "t-end t-end--failed" }];
    case "notice":
    case "unfinished":
      return [{ text, className: "t-dim" }];
    default:
      return [{ text, className: "t-output" }];
  }
}
