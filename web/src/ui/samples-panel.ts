import type { Sample } from "../samples";
import { h } from "./dom";

const ACTIONS: { label: string; command: (name: string) => string }[] = [
  { label: "Trace", command: (name) => `./strace -s ./${name}` },
  { label: "Hex", command: (name) => `./strace ./${name}` },
  { label: "Compare", command: (name) => `compare ./${name}` },
  { label: "Source", command: (name) => `cat ${name.replace(/_dynamic$/, "")}.c` },
];

/** The sample programs, each with the commands that show it. */
export class SamplesPanel {
  readonly element: HTMLElement;

  constructor(samples: Sample[], run: (command: string) => void) {
    const items = samples.map((sample) => {
      const buttons = ACTIONS.map((action) => {
        const command = action.command(sample.name);
        const button = h("button", { class: "sample__action", type: "button", title: command }, h("span", {}, action.label), h("code", { class: "visually-hidden" }, command));
        button.addEventListener("click", () => run(command));
        return button;
      });
      return h(
        "li",
        { class: "sample" },
        h("div", { class: "sample__head" }, h("code", { class: "sample__name" }, sample.name), h("span", { class: "sample__description" }, sample.description)),
        h("div", { class: "sample__actions", role: "group", "aria-label": `Commands for ${sample.name}` }, ...buttons),
      );
    });
    this.element = h(
      "section",
      { class: "samples", "aria-labelledby": "samples-title" },
      h("header", { class: "samples__head" }, h("h3", { id: "samples-title" }, "Sample programs"), h("p", {}, "Small C programs built for this Linux. Trace them, or attach to sleeper with -p.")),
      h("ul", { class: "samples__list" }, ...items),
    );
  }
}
