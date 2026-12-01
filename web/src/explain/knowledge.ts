/** What the system calls, errors and signals of the samples mean, in plain words. */
interface CallInfo {
  summary: string;
  args: string[];
  result?: string;
}

const FD = "file descriptor: the number the kernel gave to an open file (0 keyboard, 1 screen, 2 errors)";
const BUFFER = "address of the bytes in the program's memory; strace shows the bytes themselves";
const PATH = "path of the file";
const FLAGS_OPEN = "how to open it: read only, write only, create it, close it on exec...";

const CALLS: Record<string, CallInfo> = {
  execve: { summary: "Replaces the program running in the process with a new one, read from a file. Every trace starts here.", args: [PATH, "the program's arguments (argv)", "its environment variables, only counted"], result: "0: the new program starts; it never returns otherwise" },
  brk: { summary: "Moves the end of the heap, the memory malloc hands out.", args: ["new end, or NULL to ask where it is"], result: "the end of the heap" },
  mmap: { summary: "Maps memory: fresh zeroed memory, or the contents of a file (how libraries are loaded).", args: ["address wanted, NULL to let the kernel choose", "size in bytes", "protection: read, write, execute", "shared or private, anonymous or from a file", FD, "offset in the file"], result: "the address of the new memory" },
  mmap2: { summary: "Maps memory, the 32-bit version of mmap (the offset counts 4 KiB pages).", args: ["address wanted, NULL to let the kernel choose", "size in bytes", "protection: read, write, execute", "shared or private, anonymous or from a file", FD, "offset in the file, in pages"], result: "the address of the new memory" },
  munmap: { summary: "Gives memory back to the kernel.", args: ["address", "size in bytes"] },
  mprotect: { summary: "Changes what a memory region allows: read, write, execute.", args: ["address", "size in bytes", "new protection"] },
  open: { summary: "Opens a file and gets a file descriptor for it.", args: [PATH, FLAGS_OPEN, "permissions if the file is created (octal)"], result: "the new file descriptor" },
  openat: { summary: "Opens a file, relative to a directory (AT_FDCWD: the current one).", args: ["directory", PATH, FLAGS_OPEN, "permissions if the file is created (octal)"], result: "the new file descriptor" },
  close: { summary: "Closes a file descriptor.", args: [FD] },
  read: { summary: "Reads bytes from a file descriptor into the program's memory.", args: [FD, BUFFER, "the most bytes to read"], result: "how many bytes were read, 0 at the end of the file" },
  write: { summary: "Writes bytes from the program's memory to a file descriptor: this is how text reaches the screen.", args: [FD, BUFFER, "how many bytes"], result: "how many bytes were written" },
  writev: { summary: "Writes several buffers at once: the C library uses it for printf and puts.", args: [FD, "the buffers (iov_base: the bytes, iov_len: their size)", "how many buffers"], result: "how many bytes were written in all" },
  readv: { summary: "Reads into several buffers at once.", args: [FD, "the buffers", "how many buffers"] },
  lseek: { summary: "Moves the read and write position in a file.", args: [FD, "offset", "from where: start, current position or end"] },
  _llseek: { summary: "Moves the read and write position in a file (32-bit version, 64-bit offsets).", args: [FD, "high half of the offset", "low half", "where the new position is written", "from where"] },
  ioctl: { summary: "A device specific request. TIOCGWINSZ asks a terminal its size: the C library does it to decide how to buffer output.", args: [FD, "the request", "its data"] },
  fstat: { summary: "Gets the type, size and permissions of an open file.", args: [FD, "where the kernel writes the information"] },
  fstat64: { summary: "Gets the type, size and permissions of an open file.", args: [FD, "where the kernel writes the information"] },
  stat64: { summary: "Gets the type, size and permissions of a file.", args: [PATH, "where the kernel writes the information"] },
  newfstatat: { summary: "Gets the type, size and permissions of a file.", args: ["directory", PATH, "where the kernel writes the information", "options"] },
  fstatat64: { summary: "Gets the type, size and permissions of a file.", args: ["directory", PATH, "where the kernel writes the information", "options"] },
  statx: { summary: "Gets detailed information about a file.", args: ["directory", PATH, "options", "which fields", "where the kernel writes them"] },
  access: { summary: "Checks whether the program may read, write or run a file.", args: [PATH, "what to check"] },
  exit_group: { summary: "Ends the program, with an exit status. It never returns, hence the ?.", args: ["exit status: 0 means success"] },
  exit: { summary: "Ends the calling thread.", args: ["exit status"] },
  getpid: { summary: "Asks the process for its own process id.", args: [], result: "the process id" },
  gettid: { summary: "Asks the thread for its id.", args: [], result: "the thread id" },
  getppid: { summary: "Asks for the id of the parent process.", args: [] },
  kill: { summary: "Sends a signal to a process, here to itself.", args: ["process id", "signal"] },
  tkill: { summary: "Sends a signal to one thread.", args: ["thread id", "signal"] },
  tgkill: { summary: "Sends a signal to one thread of a process.", args: ["process id", "thread id", "signal"] },
  rt_sigaction: { summary: "Sets what to do when a signal arrives: run a function (a handler), ignore it, or the default.", args: ["signal", "the new action", "where the old one is written", "size of a signal set"] },
  rt_sigprocmask: { summary: "Blocks or unblocks signals: a blocked signal waits until it is unblocked.", args: ["block, unblock or set", "the signals", "where the old set is written", "size of a signal set"] },
  rt_sigreturn: { summary: "Returns from a signal handler: the kernel restores what the program was doing.", args: ["the signal mask it restores"] },
  sigreturn: { summary: "Returns from a signal handler (old form).", args: ["the signal mask it restores"] },
  fork: { summary: "Creates a child process, a copy of this one.", args: [], result: "the child's process id (the child itself sees 0)" },
  vfork: { summary: "Creates a child process that shares memory until it runs a program.", args: [] },
  clone: { summary: "Creates a child process or a thread; the C library's fork uses it.", args: ["stack, flags and ids of the child"], result: "the child's id" },
  wait4: { summary: "Waits for a child process to end, and reads how it ended.", args: ["which child (-1: any)", "where its status is written", "options", "resource usage"], result: "the id of the child that ended" },
  waitpid: { summary: "Waits for a child process to end.", args: ["which child", "where its status is written", "options"] },
  nanosleep: { summary: "Sleeps for a time.", args: ["how long", "the time left if interrupted"] },
  clock_nanosleep: { summary: "Sleeps for a time, measured by a clock.", args: ["the clock", "options", "how long", "the time left if interrupted"] },
  clock_nanosleep_time64: { summary: "Sleeps for a time (the 64-bit time version 32-bit programs use).", args: ["the clock", "options", "how long", "the time left if interrupted"] },
  restart_syscall: { summary: "The kernel resumes a sleep that a signal interrupted.", args: ["the interrupted call"] },
  set_thread_area: { summary: "Sets up thread local storage for 32-bit programs: the C library does it at start up.", args: ["the descriptor"] },
  set_tid_address: { summary: "Tells the kernel where to clear the thread id when the thread ends: done at start up.", args: ["address"], result: "the thread id" },
  arch_prctl: { summary: "Sets up thread local storage for 64-bit programs.", args: ["what to set", "the address"] },
  set_robust_list: { summary: "Registers the thread's list of locks, done at start up.", args: ["address", "size"] },
  rseq: { summary: "Registers restartable sequences, a fast per-CPU mechanism, done at start up.", args: ["address", "size", "flags", "signature"] },
  prlimit64: { summary: "Reads or changes a resource limit (here, the stack size).", args: ["process (0: itself)", "which limit", "new limit", "where the old one is written"] },
  getrandom: { summary: "Gets random bytes from the kernel, to protect the program's memory layout.", args: ["where the bytes are written", "how many", "options"] },
  pread64: { summary: "Reads bytes at a given position of a file.", args: [FD, BUFFER, "how many", "position"] },
  getcwd: { summary: "Gets the current directory.", args: ["where it is written", "the room there"] },
  uname: { summary: "Gets the name and version of the system.", args: ["where they are written"] },
  pipe: { summary: "Creates a pipe: what is written in one end can be read from the other.", args: ["where the two descriptors are written"] },
  pipe2: { summary: "Creates a pipe, with options.", args: ["where the two descriptors are written", "options"] },
  dup2: { summary: "Makes one file descriptor a copy of another.", args: ["old descriptor", "new descriptor"] },
  fcntl: { summary: "Reads or changes the settings of a file descriptor.", args: [FD, "the command", "its argument"] },
  fcntl64: { summary: "Reads or changes the settings of a file descriptor.", args: [FD, "the command", "its argument"] },
  getdents64: { summary: "Reads the entries of a directory.", args: [FD, "where they are written", "the room there"] },
  madvise: { summary: "Gives the kernel a hint about how memory will be used.", args: ["address", "size", "the advice"] },
  futex: { summary: "Waits or wakes up threads on a memory word: the base of locks.", args: ["address", "operation", "value"] },
};

export function callInfo(name: string): CallInfo | undefined {
  return CALLS[name];
}

const ERRORS: Record<string, string> = {
  ENOENT: "There is no file at that path.",
  EBADF: "The number is not an open file descriptor.",
  EACCES: "The permissions of the file do not allow it.",
  EPERM: "The operation is not allowed for this process.",
  EEXIST: "The file already exists.",
  EISDIR: "It is a directory, not a file.",
  ENOTDIR: "A part of the path is not a directory.",
  EINVAL: "An argument is not valid for this call.",
  EFAULT: "An address points outside the program's memory.",
  ENOMEM: "Not enough memory.",
  ENOTTY: "The file descriptor is not a terminal (for a terminal request).",
  EAGAIN: "Nothing is ready yet: try again later.",
  EINTR: "A signal interrupted the call.",
  ECHILD: "There is no child process to wait for.",
  ESRCH: "There is no such process.",
  ENOSYS: "The kernel does not have this call.",
  EPIPE: "Nobody reads the other end of the pipe.",
  ESPIPE: "This file cannot change position (a pipe or a terminal).",
  ERESTARTSYS: "A signal interrupted the call; the kernel will restart it if the handler allows.",
  ERESTARTNOHAND: "A signal interrupted the call; it restarts only if no handler runs.",
  ERESTART_RESTARTBLOCK: "A signal interrupted the call; restart_syscall resumes it.",
  ERESTARTNOINTR: "A signal interrupted the call; it always restarts.",
};

export function errorMeaning(errno: string): string {
  return ERRORS[errno] ?? "The call failed: the name says why.";
}

const SIGNALS: Record<string, string> = {
  SIGSEGV: "The program touched memory it may not use: by default the kernel stops it.",
  SIGUSR1: "A signal with no fixed meaning, for programs to use as they wish.",
  SIGUSR2: "A second signal with no fixed meaning.",
  SIGCHLD: "A child process ended (or stopped).",
  SIGINT: "Ctrl-C: asks the program to stop.",
  SIGTERM: "Asks the program to end.",
  SIGKILL: "Ends the program at once; it cannot be caught.",
  SIGALRM: "A timer set with alarm went off.",
  SIGABRT: "The program aborted itself (abort, a failed assertion).",
  SIGPIPE: "The program wrote to a pipe nobody reads.",
  SIGSTOP: "Stops (pauses) the program; it cannot be caught.",
  SIGCONT: "Resumes a stopped program.",
  SIGTRAP: "A breakpoint or a trace trap.",
};

export function signalMeaning(signal: string): string {
  return SIGNALS[signal] ?? "A signal: a notification the kernel delivers to the process.";
}

/** The standard file descriptors, which most lines use. */
export function descriptorName(fd: string): string | null {
  return { "0": "stdin, the keyboard", "1": "stdout, the screen", "2": "stderr, the errors" }[fd] ?? null;
}
