import "@fontsource-variable/inter";
import "@fontsource/jetbrains-mono/latin-400.css";
import "@fontsource/jetbrains-mono/latin-600.css";
import "./styles/main.css";
import allowedText from "../../subject/allowed-libraries.txt?raw";
import forbiddenText from "../../subject/forbidden-functions.txt?raw";
import requestsText from "../../subject/forbidden-ptrace-requests.txt?raw";
import { complete, HELP, parseCommand } from "./core/commands";
import { Guest } from "./core/guest";
import { parseLine } from "./explain/parse";
import { compareTraces, summarize } from "./explain/summary";
import { SAMPLES, STEPS } from "./samples";
import { parsePatterns, subjectCheck } from "./subject/recording";
import { BootStatus } from "./ui/boot-status";
import { h } from "./ui/dom";
import { ExplainPanel } from "./ui/explain-panel";
import { SamplesPanel } from "./ui/samples-panel";
import { GuidedSteps } from "./ui/steps";
import { renderList, renderSubjectCheck } from "./ui/subject-check";
import { TerminalView } from "./ui/terminal";

/** What CI recorded on the compiled strace, embedded by the build of the same run when there is one. */
const recordings = import.meta.glob<unknown>("./generated/functions.json", { eager: true, import: "default" });

function showSubjectRules(): void {
  document.querySelector("#subject-libraries")?.replaceChildren(renderList(parsePatterns(allowedText), "Libraries the check accepts", false));
  document.querySelector("#subject-forbidden")?.replaceChildren(renderList(parsePatterns(forbiddenText), "Functions the check refuses", true));
  document.querySelector("#subject-requests")?.replaceChildren(renderList(parsePatterns(requestsText), "ptrace requests the check refuses", true));
  const check = subjectCheck(recordings["./generated/functions.json"], import.meta.env.VITE_COMMIT);
  document.querySelector("#subject-check")?.replaceChildren(renderSubjectCheck(check));
}

const WORDS = ["./strace", "strace", "compare", "help", "clear", "ls", "cat", "-s", "-p", ...SAMPLES.flatMap((sample) => [`./${sample.name}`, `${sample.name}.c`])];

/** Lines of the error output that are strace's, not the program's own errors. */
function traceLines(text: string): string[] {
  return text.split("\n").filter((line) => line !== "" && parseLine(line).kind !== "output");
}

async function start(): Promise<void> {
  const mount = document.querySelector<HTMLElement>("#app");
  if (mount === null) return;
  const boot = new BootStatus();
  let guest: Guest | null = null;
  let terminal: TerminalView;
  const run = (command: string): void => void terminal.type(command);
  const steps = new GuidedSteps(STEPS, run);
  const explain = new ExplainPanel({
    run,
    selectLine: (index) => {
      const rows = terminal.lastRows();
      const row = rows.filter((candidate) => candidate.classList.contains("t-trace"))[index] ?? null;
      terminal.highlight(row);
      if (row !== null) explain.showLine(parseLine(row.textContent ?? ""));
    },
  });

  async function capture(command: string): Promise<{ text: string; code: number }> {
    if (guest === null) return { text: "", code: 1 };
    let text = "";
    terminal.begin(command);
    const result = await guest.run(command, (stream, chunk) => {
      if (stream === "trace") text += chunk;
      terminal.append(stream, chunk);
    });
    terminal.end(result.code, result.durationMs);
    return { text, code: result.code };
  }

  async function submit(line: string): Promise<void> {
    steps.mark(line);
    const command = parseCommand(line);
    if (command.kind === "help") {
      terminal.write(HELP.map((text) => ({ text, className: "t-dim" })));
      explain.showHelp(HELP);
    } else if (command.kind === "clear") {
      terminal.clear();
      explain.showIntro();
    } else if (command.kind === "usage") {
      terminal.write([{ text: command.message, className: "t-error" }]);
      explain.showUsage(command.message);
    } else if (command.kind === "compare") {
      const ours = await capture(`./strace -s ${command.program}`);
      const theirs = await capture(`strace ${command.program}`);
      explain.showComparison(compareTraces(traceLines(ours.text), traceLines(theirs.text)), command.program);
    } else {
      const result = await capture(command.line);
      explain.showRun(summarize(traceLines(result.text).map(parseLine)), command.line, result.code);
    }
  }

  terminal = new TerminalView({
    submit,
    stop: () => guest?.interrupt(),
    complete: (line) => complete(line, WORDS),
    select: (line) => explain.showLine(line),
  });
  terminal.setReady(false);
  const samples = new SamplesPanel(SAMPLES, run);
  mount.replaceChildren(boot.element, steps.element, terminal.element, explain.element, samples.element);
  mount.removeAttribute("aria-busy");
  terminal.write([{ text: "Starting a PC emulated in this tab (v86), then Linux 6.1 on it…", className: "t-info" }]);
  const started = performance.now();
  try {
    guest = await Guest.boot((progress) => boot.update(progress));
  } catch (error) {
    const message = "The emulated PC could not start. Check your connection, then reload the page.";
    boot.failed(message);
    terminal.write([{ text: message, className: "t-error" }, { text: `Details: ${error instanceof Error ? error.message : String(error)}`, className: "t-dim" }]);
    return;
  }
  boot.done(performance.now() - started);
  terminal.setReady(true);
  terminal.write([{ text: "Linux is running. This strace is ./strace; strace is the real one, version 6.1.", className: "t-info" }]);
  await terminal.type(STEPS[0]?.command ?? "help");
}

function showStartError(error: unknown): void {
  const mount = document.querySelector<HTMLElement>("#app");
  mount?.removeAttribute("aria-busy");
  mount?.replaceChildren(
    h(
      "div",
      { class: "loading loading--error", role: "alert" },
      h("p", {}, "The demo could not start in this browser."),
      h("p", { class: "loading__detail" }, `Reload the page to try again. Details: ${error instanceof Error ? error.message : String(error)}`),
    ),
  );
}

showSubjectRules();
start().catch(showStartError);
