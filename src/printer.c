/*
** EPITECH PROJECT, 2024
** strace
** File description:
** The line written for a completed call: name(arguments) = result
*/

#include <inttypes.h>
#include "abi.h"
#include "call.h"
#include "format.h"
#include "decoders.h"
#include "printer.h"

/* strace aligns results on this column when the call is shorter. */
    #define RESULT_COLUMN 40

static void print_name(const call_t *call, buffer_t *line)
{
    if (call->desc != NULL)
        buffer_append(line, call->desc->name);
    else
        buffer_printf(line, "syscall_%#lx", (unsigned long)call->number);
}

/* Kinds that stand for something else than a register. */
static bool is_pseudo_argument(uint8_t kind)
{
    return kind == ARG_SIGRETURN_MASK || kind == ARG_RESTART;
}

size_t raw_argument_count(const call_t *call)
{
    size_t count = 0;

    if (call->desc == NULL)
        return SYSCALL_MAX_ARGS;
    for (size_t i = 0; i < call->desc->nargs; i++)
        count += !is_pseudo_argument(call->desc->args[i]);
    return count;
}

static bool never_returns(const call_t *call)
{
    return !call->returned
        || (call->desc != NULL && call->desc->ret == RET_NONE);
}

static size_t argument_count(const call_t *call)
{
    return call->desc != NULL ? call->desc->nargs : SYSCALL_MAX_ARGS;
}

/* The first argument the kernel fills in: the line stops there before the call. */
static size_t split_index(const call_t *call)
{
    size_t count = argument_count(call);

    for (size_t i = 0; i < count; i++) {
        if (call->shown[i] && decoded_after(call, i))
            return i;
    }
    return count;
}

static void print_arguments(const call_t *call, buffer_t *line, size_t from,
    size_t to)
{
    bool first = true;
    call_t *mutable = (call_t *)call;

    for (size_t i = from; i < to; i++) {
        if (!call->shown[i])
            continue;
        if (!first)
            buffer_append(line, ", ");
        buffer_append(line, buffer_text(&mutable->text[i]));
        first = false;
    }
}

static bool shows_any(const call_t *call, size_t from, size_t to)
{
    for (size_t i = from; i < to; i++) {
        if (call->shown[i])
            return true;
    }
    return false;
}

static const char *restart_message(int error)
{
    switch (error) {
    case 512:
        return "ERESTARTSYS (To be restarted if SA_RESTART is set)";
    case 513:
        return "ERESTARTNOINTR (To be restarted)";
    case 514:
        return "ERESTARTNOHAND (To be restarted if no handler)";
    case 516:
        return "ERESTART_RESTARTBLOCK (Interrupted by signal)";
    default:
        return NULL;
    }
}

static void print_error(const call_t *call, buffer_t *line)
{
    int error = call_errno(call);
    const char *restart = restart_message(error);
    const char *name = errno_name(error);

    if (restart != NULL)
        buffer_printf(line, "? %s", restart);
    else if (name != NULL)
        buffer_printf(line, "-1 %s (%s)", name, errno_message(error));
    else
        buffer_printf(line, "-1 (errno %d)", error);
}

static void print_result(const call_t *call, buffer_t *line)
{
    uint64_t value = call_word(call, (uint64_t)call->result);

    if (never_returns(call)) {
        buffer_append_char(line, '?');
        return;
    }
    if (call_failed(call)) {
        print_error(call, line);
        return;
    }
    if (abi_format_result(line, call))
        return;
    switch (call->desc != NULL ? call->desc->ret : RET_INT) {
    case RET_HEX:
        format_hex(line, value);
        break;
    case RET_OCTAL:
        format_octal(line, value);
        break;
    case RET_FCNTL:
        format_fcntl_result(line, call);
        break;
    default:
        buffer_printf(line, "%ld", call->result);
        break;
    }
}

void print_prefix(const call_t *call, bool detailed, buffer_t *line)
{
    size_t split = split_index(call);

    print_name(call, line);
    buffer_append_char(line, '(');
    if (!detailed) {
        for (size_t i = 0; i < raw_argument_count(call); i++)
            buffer_printf(line, "%s%#" PRIx64, i > 0 ? ", " : "",
                call->args[i]);
        return;
    }
    print_arguments(call, line, 0, split);
    if (split < argument_count(call) && shows_any(call, 0, split))
        buffer_append(line, ", ");
}

void print_rest(const call_t *call, bool detailed, buffer_t *line,
    size_t column)
{
    if (!detailed) {
        buffer_append(line, ") = ");
        if (never_returns(call))
            buffer_append_char(line, '?');
        else
            buffer_printf(line, "%#" PRIx64,
                call_word(call, (uint64_t)call->result));
        return;
    }
    print_arguments(call, line, split_index(call), argument_count(call));
    buffer_append(line, ") ");
    while (column + line->length < RESULT_COLUMN)
        buffer_append_char(line, ' ');
    buffer_append(line, "= ");
    print_result(call, line);
}

void print_call(const call_t *call, bool detailed, buffer_t *line)
{
    buffer_t rest;

    buffer_init(&rest);
    print_prefix(call, detailed, line);
    print_rest(call, detailed, &rest, line->length);
    buffer_append(line, buffer_text(&rest));
    buffer_free(&rest);
}
