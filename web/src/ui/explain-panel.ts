import { callInfo, descriptorName, errorMeaning, signalMeaning } from "../explain/knowledge";
import type { TraceLine } from "../explain/parse";
import type { Comparison, RunSummary } from "../explain/summary";
import { h } from "./dom";

interface ExplainHandlers {
  run: (command: string) => void;
  selectLine: (index: number) => void;
}

function card(title: string, ...children: (Node | string | null)[]): HTMLElement {
  return h("section", { class: "explain__card" }, h("h4", {}, title), ...children);
}

function tag(text: string, className = "tag"): HTMLElement {
  return h("li", { class: className }, text);
}

function resultText(line: Extract<TraceLine, { kind: "call" }>): string {
  switch (line.result.kind) {
    case "none":
      return "? : the call does not return";
    case "error":
      return `-1 ${line.result.errno}: ${errorMeaning(line.result.errno)}`;
    case "interrupted":
      return `? ${line.result.code}: ${errorMeaning(line.result.code)}`;
    case "value": {
      const info = callInfo(line.name);
      return info?.result !== undefined ? `${line.result.text}: ${info.result}` : line.result.text;
    }
  }
}

export class ExplainPanel {
  readonly element: HTMLElement;
  private readonly body: HTMLElement;

  constructor(private readonly handlers: ExplainHandlers) {
    this.body = h("div", { class: "explain__body", "aria-live": "polite" });
    this.element = h(
      "section",
      { class: "explain", "aria-labelledby": "explain-title" },
      h("header", { class: "explain__head" }, h("h3", { id: "explain-title" }, "What the output means")),
      this.body,
    );
    this.showIntro();
  }

  showIntro(): void {
    this.render(
      card(
        "Nothing to explain yet",
        h("p", {}, "Trace a program and its system calls are explained here. Pick any line of the trace to see each argument."),
        this.nextButton("./strace -s ./hello"),
      ),
      card(
        "Reading a line",
        h("p", { class: "explain__line" }, h("code", {}, 'write(1, "hello\\n", 6) = 6')),
        h(
          "dl",
          { class: "facts-list" },
          h("dt", {}, "write"),
          h("dd", {}, "the system call: what the program asks the kernel"),
          h("dt", {}, "1, ..."),
          h("dd", {}, "its arguments: where, what, how much"),
          h("dt", {}, "= 6"),
          h("dd", {}, "the result: here, 6 bytes written"),
        ),
      ),
    );
  }

  showHelp(lines: string[]): void {
    this.render(card("Commands", h("ul", { class: "commands" }, ...lines.map((line) => h("li", {}, h("code", {}, line))))));
  }

  showRun(summary: RunSummary, command: string, code: number): void {
    const cards: HTMLElement[] = [];
    if (summary.calls === 0) {
      cards.push(this.noTrace(command, code));
      return this.render(...cards);
    }
    const names = summary.byName.slice(0, 12).map(([name, count]) => tag(count > 1 ? `${name} ×${count}` : name));
    cards.push(
      card(
        `${summary.calls} system calls`,
        h("p", { class: "explain__note" }, summary.hex
          ? "The default output of the subject: every argument and result as a raw number, in hexadecimal. Add -s to decode them."
          : "Each line is one request to the kernel. Pick a line in the terminal to see its arguments."),
        h("ul", { class: "tags" }, ...names),
      ),
    );
    if (summary.failures.length > 0) {
      const rows = summary.failures.map((failure) => {
        const button = h("button", { class: "explain__pick", type: "button" }, h("code", {}, failure.name), h("span", {}, `${failure.errno}: ${errorMeaning(failure.errno)}`));
        button.addEventListener("click", () => this.handlers.selectLine(failure.line));
        return h("li", {}, button);
      });
      cards.push(card(`${summary.failures.length} failed`, h("ul", { class: "picks" }, ...rows)));
    }
    if (summary.signals.length > 0)
      cards.push(card("Signals", h("ul", { class: "facts" }, ...[...new Set(summary.signals)].map((signal) => h("li", {}, h("code", {}, signal), h("span", {}, signalMeaning(signal)))))));
    if (summary.end !== null) cards.push(this.endCard(summary.end));
    this.render(...cards);
  }

  showLine(line: TraceLine): void {
    if (line.kind === "call") return this.render(this.callCard(line));
    if (line.kind === "signal") return this.render(card(line.signal, h("p", {}, signalMeaning(line.signal)), h("p", { class: "explain__note" }, `The kernel delivers it to the process; strace shows its details: ${line.details}`)));
    if (line.kind === "exit" || line.kind === "killed") return this.render(this.endCard(line.kind === "exit" ? { kind: "exit", code: line.code } : { kind: "killed", signal: line.signal }));
    if (line.kind === "unfinished") return this.render(card(line.name, h("p", {}, "This call was still running when strace detached: the process goes on without it.")));
    if (line.kind === "notice") return this.render(card("strace itself", h("p", {}, line.text)));
  }

  showComparison(comparison: Comparison, program: string): void {
    const total = comparison.same + comparison.differences.length;
    if (comparison.differences.length === 0) {
      this.render(card(`${total}/${total} lines identical`, h("p", {}, `This strace and strace 6.1 print the same trace for ${program}, once the process ids are masked.`)));
      return;
    }
    const rows = comparison.differences.slice(0, 8).map((difference) =>
      h("li", {}, h("code", { class: "compare__ours" }, difference.ours ?? "(nothing)"), h("code", { class: "compare__theirs" }, difference.theirs ?? "(nothing)")),
    );
    this.render(card(`${comparison.same}/${total} lines identical`, h("p", {}, "Lines that differ, this strace first, then strace 6.1:"), h("ul", { class: "compare" }, ...rows)));
  }

  showUsage(message: string): void {
    this.render(card("Not quite", h("p", {}, message), this.nextButton("compare ./files")));
  }

  private callCard(line: Extract<TraceLine, { kind: "call" }>): HTMLElement {
    const info = callInfo(line.name);
    const rows = line.args.flatMap((value, index) => {
      const meaning = info?.args[index] ?? "";
      const fd = index === 0 && /descriptor/.test(meaning) ? descriptorName(value) : null;
      return [h("dt", {}, h("code", {}, value)), h("dd", {}, fd === null ? meaning : `${meaning}: ${fd}`)];
    });
    return card(
      line.name,
      h("p", {}, info?.summary ?? "A system call this page has no description for; its name says what it does."),
      rows.length > 0 ? h("dl", { class: "facts-list facts-list--args" }, ...rows) : null,
      h("p", { class: `explain__result${line.result.kind === "error" ? " is-error" : ""}` }, h("strong", {}, "Result "), resultText(line)),
      line.hex ? h("p", { class: "explain__note" }, "Raw numbers: run it again with -s to see them decoded.") : null,
    );
  }

  private endCard(end: NonNullable<RunSummary["end"]>): HTMLElement {
    if (end.kind === "exit")
      return card(`Exited with ${end.code}`, h("p", {}, end.code === 0 ? "The program ended normally: status 0 means success." : `The program ended with status ${end.code}: a program says it failed with a status other than 0.`));
    return card(`Killed by ${end.signal}`, h("p", {}, signalMeaning(end.signal)));
  }

  private noTrace(command: string, code: number): HTMLElement {
    if (code === 127) return card("Command not found", h("p", {}, `${command.split(" ")[0] ?? ""} is not a program of this system. The samples are in the current directory: start them with ./`), this.nextButton("ls"));
    return card("No system call shown", h("p", {}, "This command ran without strace. Put ./strace -s in front to trace it."), this.nextButton("./strace -s ./hello"));
  }

  private nextButton(command: string): HTMLElement {
    const button = h("button", { class: "explain__next", type: "button" }, h("span", {}, "Run"), h("code", {}, command));
    button.addEventListener("click", () => this.handlers.run(command));
    return button;
  }

  private render(...cards: HTMLElement[]): void {
    this.body.replaceChildren(...cards);
    this.body.scrollTop = 0;
  }
}
