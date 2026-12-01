/** Programs shipped in the guest, built from web/guest/samples with musl for i386. */
export interface Sample {
  name: string;
  description: string;
}

export const SAMPLES: Sample[] = [
  { name: "hello", description: "prints one line" },
  { name: "files", description: "reads, copies, and fails twice on purpose" },
  { name: "signals", description: "sends itself two signals" },
  { name: "crash", description: "reads address 0 and is stopped" },
  { name: "exitcode", description: "ends with exit status 3" },
  { name: "children", description: "starts a child and waits for it" },
  { name: "sleeper", description: "a dot every half second, to attach to" },
  { name: "hello_dynamic", description: "hello, with the C library loaded at run time" },
];

/** The guided first steps: one plain goal each, and the command that answers it. */
export const STEPS: { title: string; detail: string; command: string }[] = [
  { title: "Watch a program talk to the kernel", detail: "Every request hello makes, decoded: strings, flags, results.", command: "./strace -s ./hello" },
  { title: "See a call fail", detail: "A missing file and a closed descriptor, with the error the kernel returns.", command: "./strace -s ./files" },
  { title: "Follow signals", detail: "A signal handled by the program, then one it ignores.", command: "./strace -s ./signals" },
  { title: "The raw form of the subject", detail: "The same calls, arguments and results in hexadecimal.", command: "./strace ./hello" },
  { title: "Compare with the real strace", detail: "strace 6.1 traces the same program: the lines should match.", command: "compare ./files" },
];
