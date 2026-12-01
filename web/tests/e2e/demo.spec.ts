import { expect, test, type Page } from "@playwright/test";

const terminal = (page: Page) => page.getByRole("log", { name: "Output" });
const explanations = (page: Page) => page.getByRole("region", { name: "What the output means" });
const samples = (page: Page) => page.getByRole("region", { name: "Sample programs" });
const subjectLink = (page: Page) => page.getByRole("list", { name: "Elsewhere" }).getByRole("link").first();
const SUBJECT_URL = "https://github.com/Studio-17/Epitech-Subjects/blob/main/Semester-4/B-PSU-402/Strace/Strace/strace.pdf";

async function run(page: Page, command: string): Promise<void> {
  await page.getByRole("textbox", { name: "Command" }).fill(command);
  await page.getByRole("button", { name: "Run", exact: true }).click();
}

async function horizontalOverflow(page: Page): Promise<number> {
  return page.evaluate(() => document.documentElement.scrollWidth - window.innerWidth);
}

/** Opens the page and waits for the first step, which runs once Linux has started. */
async function booted(page: Page): Promise<void> {
  await page.goto("/");
  await expect(terminal(page)).toContainText("+++ exited with 0 +++");
  await expect(page.getByRole("button", { name: "Run", exact: true })).toBeEnabled();
}

test.describe("once Linux runs", () => {
  test.beforeEach(async ({ page }) => booted(page));

  test("traces hello when the page opens", async ({ page }) => {
    await expect(terminal(page)).toContainText('execve("./hello", ["./hello"]');
    await expect(terminal(page)).toContainText('iov_base="hello"');
    await expect(explanations(page)).toContainText("system calls");
    await expect(page.getByRole("button", { name: /^Watch a program talk to the kernel/ })).toHaveAttribute("aria-current", "step");
    await expect(page.getByRole("status")).toContainText("Linux started");
  });

  test("explains a failed call picked from the summary", async ({ page }) => {
    await page.getByRole("button", { name: /^See a call fail/ }).click();
    await expect(terminal(page)).toContainText("-1 ENOENT (No such file or directory)");
    await expect(explanations(page)).toContainText("2 failed");
    await explanations(page).getByRole("button", { name: /^open/ }).click();
    await expect(explanations(page)).toContainText("There is no file at that path.");
    await expect(terminal(page).locator(".is-selected")).toContainText("missing.txt");
  });

  test("explains any line picked in the terminal", async ({ page }) => {
    await terminal(page).locator(".t-trace", { hasText: "writev(" }).first().click();
    await expect(explanations(page).getByRole("heading", { name: "writev" })).toBeVisible();
    await expect(explanations(page)).toContainText("stdout, the screen");
  });

  test("follows signals", async ({ page }) => {
    await page.getByRole("button", { name: /^Follow signals/ }).click();
    await expect(terminal(page)).toContainText("--- SIGUSR1 {si_signo=SIGUSR1, si_code=SI_USER");
    await expect(terminal(page)).toContainText("signal received");
    await expect(explanations(page)).toContainText("SIGUSR2");
  });

  test("shows the hexadecimal form of the subject", async ({ page }) => {
    await page.getByRole("button", { name: /^The raw form of the subject/ }).click();
    await expect(terminal(page)).toContainText("writev(0x1, 0x");
    await expect(explanations(page)).toContainText("hexadecimal");
  });

  test("compares with the real strace", async ({ page }) => {
    await page.getByRole("button", { name: /^Compare with the real strace/ }).click();
    await expect(explanations(page)).toContainText(/(\d+)\/\1 lines identical/);
  });

  test("shows a crash and the source of a sample", async ({ page }) => {
    await samples(page).getByRole("group", { name: "Commands for crash" }).getByRole("button", { name: /^Trace/ }).click();
    await expect(terminal(page)).toContainText("--- SIGSEGV {si_signo=SIGSEGV, si_code=SEGV_MAPERR, si_addr=NULL} ---");
    await expect(terminal(page)).toContainText("+++ killed by SIGSEGV");
    await expect(explanations(page)).toContainText("Killed by SIGSEGV");
    await samples(page).getByRole("group", { name: "Commands for crash" }).getByRole("button", { name: /^Source/ }).click();
    await expect(terminal(page)).toContainText("volatile int *nowhere = 0;");
  });

  test("attaches to a running program and detaches on Stop", async ({ page }) => {
    await run(page, "./sleeper & ./strace -s -p $!");
    await expect(terminal(page)).toContainText(/strace: Process \d+ attached/);
    await expect(terminal(page)).toContainText('write(1, ".", 1)');
    await page.getByRole("button", { name: "Stop", exact: true }).click();
    await expect(terminal(page)).toContainText(/strace: Process \d+ detached/);
    await expect(page.getByRole("button", { name: "Run", exact: true })).toBeEnabled();
  });

  test("guides an unknown command", async ({ page }) => {
    await run(page, "gcc hello.c");
    await expect(explanations(page)).toContainText("Command not found");
    await explanations(page).getByRole("button", { name: /^Run ?ls$/ }).click();
    await expect(terminal(page)).toContainText("hello_dynamic");
  });

  test("lists the commands with help, and clears", async ({ page }) => {
    await page.getByRole("button", { name: "Help" }).click();
    await expect(explanations(page)).toContainText("compare ./PROGRAM");
    await page.getByRole("button", { name: "Clear" }).click();
    await expect(terminal(page)).not.toContainText("execve");
    await expect(explanations(page)).toContainText("Nothing to explain yet");
  });

  test("completes commands with Tab", async ({ page }) => {
    const input = page.getByRole("textbox", { name: "Command" });
    await input.fill("./strace -s ./sl");
    await input.press("Tab");
    await expect(input).toHaveValue("./strace -s ./sleeper ");
  });

  test("fits the screen without horizontal scrolling", async ({ page }) => {
    expect(await horizontalOverflow(page)).toBeLessThanOrEqual(0);
  });
});

test.describe("on a 360 px wide phone", () => {
  test.use({ viewport: { width: 360, height: 780 } });

  test("never scrolls sideways: long trace lines scroll inside the terminal", async ({ page }) => {
    await booted(page);
    expect(await horizontalOverflow(page)).toBeLessThanOrEqual(0);
    const output = await terminal(page).evaluate((element) => ({ scroll: element.scrollWidth, visible: element.clientWidth }));
    expect(output.scroll).toBeGreaterThan(output.visible);
  });
});

test("runs under the site's Content Security Policy without a violation", async ({ page }) => {
  const violations: string[] = [];
  page.on("console", (message) => {
    if (/Content Security Policy|Refused to/i.test(message.text())) violations.push(message.text());
  });
  await booted(page);
  expect(violations).toEqual([]);
});

test("says what to do when the emulated PC cannot be downloaded", async ({ page }) => {
  await page.route("**/guest/bzImage", (route) => route.abort());
  await page.goto("/");
  await expect(page.getByRole("alert")).toContainText("The emulated PC could not start. Check your connection, then reload the page.");
});

test("the header links to the source code and to LinkedIn, in a new tab", async ({ page }) => {
  await page.goto("/");
  const github = page.getByRole("link", { name: /Source code on GitHub/ });
  const linkedin = page.getByRole("link", { name: /on LinkedIn/ });
  await expect(github).toHaveAttribute("href", "https://github.com/arthurepitech/strace");
  await expect(linkedin).toHaveAttribute("href", "https://www.linkedin.com/in/arthur-dossantos-tech/");
  for (const link of [github, linkedin]) {
    await expect(link).toHaveAttribute("rel", "noopener noreferrer");
    const box = await link.boundingBox();
    expect(box?.width).toBeGreaterThanOrEqual(44);
  }
});

test.describe("the subject's rules", () => {
  test.beforeEach(async ({ page }) => {
    await page.goto("/");
  });

  test("the header links to the subject first, in a new tab", async ({ page }) => {
    const link = subjectLink(page);
    await expect(link).toHaveAccessibleName("The Epitech subject: PDF in Studio-17/Epitech-Subjects on GitHub");
    await expect(link).toHaveAttribute("href", SUBJECT_URL);
    await expect(link).toHaveAttribute("target", "_blank");
    await expect(link).toHaveAttribute("rel", "noopener noreferrer");
    expect((await link.boundingBox())?.height).toBe(44);
  });

  test("shows only the icon of the Subject button on a phone, with its full name kept", async ({ page }, testInfo) => {
    test.skip(testInfo.project.name !== "mobile", "the label hides under 480 px");
    const box = await subjectLink(page).boundingBox();
    expect(box?.width).toBe(44);
    expect(box?.height).toBe(44);
  });

  test("comes first, before the playground, and links to the same subject", async ({ page }) => {
    const sections = await page.locator("main > .section").evaluateAll((elements) => elements.map((element) => element.id));
    expect(sections[0]).toBe("rules");
    expect(sections.indexOf("rules")).toBeLessThan(sections.indexOf("demo"));
    const read = page.getByRole("link", { name: "Read the subject" });
    await expect(read).toHaveAttribute("href", SUBJECT_URL);
    await expect(read).toHaveAttribute("rel", "noopener noreferrer");
  });

  test("lists what the CI check accepts and refuses", async ({ page }) => {
    await expect(page.getByRole("list", { name: "Libraries the check accepts" }).getByRole("listitem")).toHaveText(["libc.so.6", "libelf.so.1", "libm.so.6"]);
    await expect(page.getByRole("list", { name: "Functions the check refuses" }).getByRole("listitem")).toContainText(["execl*", "execv", "system", "popen"]);
    await expect(page.getByRole("list", { name: "ptrace requests the check refuses" }).getByRole("listitem")).toContainText(["PTRACE_SYSCALL", "PTRACE_SYSEMU"]);
  });

  test("never shows a green state unless the recording proves this very build", async ({ page }) => {
    const check = page.locator("#subject-check .check");
    const state = await check.getAttribute("data-state");
    // CI builds the page with the recording of the same run: there it must be verified.
    if (process.env.CI) expect(state).toBe("verified");
    expect(["verified", "failed", "other-commit", "unknown-build", "missing"]).toContain(state);
    if (state === "verified") {
      await expect(check).toHaveClass(/check--ok/);
      await expect(check).toContainText("all authorized by the subject");
      const requests = check.getByRole("list", { name: "ptrace requests" }).getByRole("listitem");
      await expect(requests.filter({ hasText: /^PTRACE_SINGLESTEP/ })).toHaveCount(1);
      await expect(requests.filter({ hasText: /^PTRACE_SYS(CALL|EMU)/ })).toHaveCount(0);
    } else {
      await expect(check).not.toHaveClass(/check--ok/);
      await expect(check.getByRole("link", { name: "See the checks of the latest commits" })).toHaveAttribute("target", "_blank");
    }
  });
});

test.describe("third-party software", () => {
  const headerLinks = (page: Page) =>
    page.getByRole("list", { name: "Elsewhere" }).getByRole("link").evaluateAll((links) => links.map((link) => [link.getAttribute("href"), link.getAttribute("aria-label")]));

  test("the footer links to what the page ships, with the licence texts", async ({ page }) => {
    await page.goto("/");
    await page.getByRole("contentinfo").getByRole("link", { name: "Third-party software" }).click();
    await expect(page).toHaveURL(/third-party\.html$/);
    await expect(page.getByRole("heading", { level: 1 })).toHaveText("Third-party software");
    for (const name of ["Linux", "BusyBox", "musl libc", "SeaBIOS", "@fontsource/jetbrains-mono", "vite", "strace"])
      await expect(page.getByRole("main").getByRole("link", { name, exact: true })).toBeVisible();
    await expect(page.locator("#linux pre")).toContainText("GNU GENERAL PUBLIC LICENSE");
    await expect(page.locator("#seabios pre")).toContainText("GNU LESSER GENERAL PUBLIC LICENSE");
    await expect(page.locator("#fontsource-jetbrains-mono pre")).toContainText("SIL OPEN FONT LICENSE");
  });

  test("offers the corresponding sources of the GPL and LGPL parts", async ({ page }) => {
    await page.goto("/third-party.html");
    const sources = page.getByRole("region", { name: "Corresponding sources" });
    await expect(sources.getByRole("link", { name: "The sources on GitHub" })).toHaveAttribute("href", /^https:\/\/github\.com\/arthurepitech\/strace\/releases/);
    for (const archive of [/^linux-6\.1\.193\.tar\.xz$/, /^busybox-1\.36\.1\.tar\.bz2$/, /^seabios-1\.16\.2\.tar\.gz$/])
      await expect(sources.getByRole("link", { name: archive })).toBeVisible();
  });

  test("renders the header with the home page's fonts, without a script", async ({ page }) => {
    const header = async (path: string) => {
      await page.goto(path);
      await page.evaluate(() => document.fonts.ready);
      return page.locator(".brand__name").evaluate((name) => {
        const style = getComputedStyle(name);
        const loaded = [...document.fonts].filter((face) => face.status === "loaded").map((face) => face.family.replace(/"/g, ""));
        return { family: style.fontFamily, size: style.fontSize, weight: style.fontWeight, width: name.getBoundingClientRect().width, inter: loaded.includes("Inter Variable") };
      });
    };
    const home = await header("/");
    expect(home.inter).toBe(true);
    expect(await header("/third-party.html")).toEqual(home);
    await page.evaluate(() => document.fonts.ready);
    expect(await page.evaluate(() => [...document.fonts].some((face) => face.family.replace(/"/g, "") === "JetBrains Mono" && face.status === "loaded"))).toBe(true);
    await expect(page.locator("script")).toHaveCount(0);
  });

  test("keeps the full header, and the back row under it at the left of the content", async ({ page }) => {
    await page.goto("/");
    const home = await headerLinks(page);
    await page.goto("/third-party.html");
    expect(await headerLinks(page)).toEqual(home);
    const back = page.getByRole("link", { name: "Back to the demo" });
    await expect(page.locator(".page > *").first()).toHaveClass("back-row");
    const [header, button, content] = await Promise.all([page.locator(".topbar").boundingBox(), back.boundingBox(), page.getByRole("main").boundingBox()]);
    expect(button?.x).toBe(content?.x);
    expect(button?.y).toBeGreaterThan((header?.y ?? 0) + (header?.height ?? 0));
    expect(button?.y).toBeLessThan(content?.y ?? 0);
    expect(button?.height).toBe(44);
    await back.click();
    await expect(page.getByRole("heading", { level: 1 })).toHaveText("strace");
  });
});

test.describe("third-party software on small screens", () => {
  for (const width of [360, 320]) {
    test.describe(`${width} px wide`, () => {
      test.use({ viewport: { width, height: 740 } });

      test("shows the header, the back row, and no sideways scrolling", async ({ page }) => {
        await page.goto("/third-party.html");
        for (const name of [/The Epitech subject/, /Source code on GitHub/, /on LinkedIn/]) await expect(page.getByRole("link", { name })).toBeVisible();
        const back = page.getByRole("link", { name: "Back to the demo" });
        await expect(back).toBeVisible();
        const box = await back.boundingBox();
        expect(box?.height).toBe(44);
        // Under 360 px only the icon shows, in a 44 px square; the name stays.
        if (width < 360) expect(box?.width).toBe(44);
        else await expect(back.getByText("Back", { exact: true })).toBeVisible();
        expect(await horizontalOverflow(page)).toBeLessThanOrEqual(0);
      });
    });
  }
});

test("the header stays opaque over the content scrolling under it", async ({ page }) => {
  await page.goto("/");
  await page.locator("#architecture").evaluate((element) => element.scrollIntoView({ behavior: "instant", block: "start" }));
  const background = await page.locator(".topbar").evaluate((bar) => getComputedStyle(bar).backgroundColor);
  const alpha = /rgba\([^)]*,\s*([\d.]+)\)/.exec(background)?.[1] ?? "1";
  expect(Number(alpha)).toBe(1);
  expect(await page.locator(".topbar").evaluate((bar) => getComputedStyle(bar).backdropFilter)).toBe("none");
});
