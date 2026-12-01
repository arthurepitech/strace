#!/bin/sh
# Golden traces of the program without libc (the same on every x86-64 Linux:
# no library, fixed addresses), the command line, and the -p attach mode.
# Usage: run_golden.sh STRACE [GOLDEN_DIR], tests/golden by default (the
# bonus build has its own, with the names of the constants).
set -u
strace=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
root=$(cd "$(dirname "$0")" && pwd)
golden=$(cd "${2:-$root/golden}" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"; [ -n "${sleeper:-}" ] && kill "$sleeper" 2>/dev/null' EXIT
passed=0
failed=0

check() {
    if [ "$1" = ok ]; then passed=$((passed + 1)); else failed=$((failed + 1)); echo "FAIL $2"; fi
}

# name|arguments, compared with golden/<name>.err, .out and .code
while IFS='|' read -r name arguments; do
    case "$name" in ''|'#'*) continue ;; esac
    # The program name in messages is shown as ./strace, whatever the path used.
    # shellcheck disable=SC2086
    (cd "$root/fixtures/bin" && env -i "$strace" $arguments > "$work/raw.out" 2> "$work/err" < /dev/null)
    code=$?
    sed "s|$strace|./strace|g" "$work/raw.out" > "$work/out"
    sed -E "s|$strace|./strace|g" "$work/err" | sed -E 's/^getpid\(\)( +)= (0x)?[0-9a-f]+$/getpid()\1= PID/; s/^(execve\(.*\], )0x[0-9a-f]+ /\1ENVP /; s/^(execve\()0x[0-9a-f]+, 0x[0-9a-f]+, 0x[0-9a-f]+\)/\1PATH, ARGV, ENVP)/' \
        > "$work/err.masked"
    if cmp -s "$work/err.masked" "$golden/$name.err" && cmp -s "$work/out" "$golden/$name.out" \
        && [ "$code" -eq "$(cat "$golden/$name.code")" ]; then
        check ok "$name"
    else
        check fail "$name (exit $code)"
        diff "$golden/$name.err" "$work/err.masked" | head -10
    fi
done < "$golden/cases.txt"

# -p: attach to a running program, follow it to its end.
"$root/fixtures/bin/sleeper_static" > /dev/null &
sleeper=$!
sleep 1
"$strace" -s -p "$sleeper" > /dev/null 2> "$work/attach"
code=$?
if [ "$code" -eq 0 ] && head -1 "$work/attach" | grep -q "^$strace: Process $sleeper attached$" \
    && grep -q '^write(1, ".", 1) *= 1$' "$work/attach" \
    && grep -Eq '^clock_nanosleep\((CLOCK_REALTIME|0), 0, \{tv_sec=0, tv_nsec=200000000\}, NULL\) = 0$' "$work/attach" \
    && tail -1 "$work/attach" | grep -q '^+++ exited with 0 +++$'; then
    check ok attach
else
    check fail "attach (exit $code)"
    head -5 "$work/attach"
fi
sleeper=

# -p then Ctrl-C: strace detaches and the program goes on.
"$root/fixtures/bin/sleeper_static" > /dev/null &
sleeper=$!
sleep 1
"$strace" -p "$sleeper" > /dev/null 2> "$work/detach" &
tracer=$!
sleep 2
kill -INT "$tracer"
wait "$tracer"
code=$?
if [ "$code" -eq 0 ] && kill -0 "$sleeper" 2>/dev/null \
    && tail -1 "$work/detach" | grep -q "^$strace: Process $sleeper detached$"; then
    check ok detach
else
    check fail "detach (exit $code)"
    tail -3 "$work/detach"
fi
wait "$sleeper" 2>/dev/null
sleeper=

echo "golden: $passed passed, $failed failed"
[ "$failed" -eq 0 ]
