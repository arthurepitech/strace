/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Signal names, and the walk through a signal set
*/

#include <stdio.h>
#include <string.h>
#include "format.h"

    #define RT_SIGNAL_MIN 32
    #define RT_SIGNAL_MAX 64

static const char *const names[] = {
    NULL, "SIGHUP", "SIGINT", "SIGQUIT", "SIGILL", "SIGTRAP", "SIGABRT",
    "SIGBUS", "SIGFPE", "SIGKILL", "SIGUSR1", "SIGSEGV", "SIGUSR2",
    "SIGPIPE", "SIGALRM", "SIGTERM", "SIGSTKFLT", "SIGCHLD", "SIGCONT",
    "SIGSTOP", "SIGTSTP", "SIGTTIN", "SIGTTOU", "SIGURG", "SIGXCPU",
    "SIGXFSZ", "SIGVTALRM", "SIGPROF", "SIGWINCH", "SIGIO", "SIGPWR",
    "SIGSYS", "SIGRTMIN",
};

/* Real time signals past SIGRTMIN are SIGRT_1 to SIGRT_32, as in strace. */
const char *signal_name(int number)
{
    static char realtime[sizeof("SIGRT_") + 3];

    if (number > 0 && (size_t)number < sizeof(names) / sizeof(names[0]))
        return names[number];
    if (number > RT_SIGNAL_MIN && number <= RT_SIGNAL_MAX) {
        snprintf(realtime, sizeof(realtime), "SIGRT_%d",
            number - RT_SIGNAL_MIN);
        return realtime;
    }
    return NULL;
}

/* The name strace shows in the lines of its own: --- SIGSEGV ---. */
void format_signal_name(buffer_t *out, int number)
{
    const char *name = signal_name(number);

    if (name != NULL)
        buffer_append(out, name);
    else
        buffer_printf(out, "%d", number);
}

static bool mask_has(const uint8_t *mask, size_t bytes, size_t bit,
    bool inverted)
{
    bool set = bit / 8 < bytes && (mask[bit / 8] >> (bit % 8)) & 1;

    return set != inverted;
}

/*
** A set prints its members in brackets: [INT TERM]. When at least two
** thirds of the bits are set, strace prints the complement: ~[KILL].
*/
void format_signal_set(buffer_t *out, const uint8_t *mask, size_t bytes,
    signal_printer_t print)
{
    size_t bits = ((bytes + 3) / 4) * 32;
    size_t count = 0;
    bool inverted = false;
    char separator = '[';

    for (size_t bit = 0; bit < bits; bit++)
        count += mask_has(mask, bytes, bit, false);
    inverted = count >= bits * 2 / 3;
    if (inverted)
        buffer_append_char(out, '~');
    for (size_t bit = 0; bit < bits; bit++) {
        if (!mask_has(mask, bytes, bit, inverted))
            continue;
        buffer_append_char(out, separator);
        separator = ' ';
        print(out, (int)bit + 1);
    }
    if (separator == '[')
        buffer_append_char(out, '[');
    buffer_append_char(out, ']');
}
