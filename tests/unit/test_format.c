/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Quoting, numbers, signal and errno names
*/

#include <criterion/criterion.h>
#include <signal.h>
#include <string.h>
#include "format.h"

static buffer_t out;

static void setup(void)
{
    buffer_init(&out);
}

static void teardown(void)
{
    buffer_free(&out);
}

static const char *quoted(const char *bytes, size_t size, bool hex)
{
    buffer_clear(&out);
    quote_bytes(&out, (const uint8_t *)bytes, size, hex);
    return buffer_text(&out);
}

TestSuite(format, .init = setup, .fini = teardown);

Test(format, quote_escapes)
{
    cr_assert_str_eq(quoted("a\"b\\c\n\t\r\v\f", 10, false),
        "\"a\\\"b\\\\c\\n\\t\\r\\v\\f\"");
    cr_assert_str_eq(quoted("", 0, false), "\"\"");
}

Test(format, quote_octal_takes_three_digits_before_a_digit)
{
    cr_assert_str_eq(quoted("\0" "1", 2, false), "\"\\0001\"");
    cr_assert_str_eq(quoted("\0" "a", 2, false), "\"\\0a\"");
    cr_assert_str_eq(quoted("\177ELF\2\1", 6, false), "\"\\177ELF\\2\\1\"");
    cr_assert_str_eq(quoted("\x1b[", 2, false), "\"\\33[\"");
    cr_assert_str_eq(quoted("\xc3\xa9", 2, false), "\"\\303\\251\"");
    cr_assert_str_eq(quoted("\x08" "8", 2, false), "\"\\108\"");
}

Test(format, quote_forced_hex)
{
    cr_assert_str_eq(quoted("\x01\xab", 2, true), "\"\\x01\\xab\"");
}

Test(format, numbers)
{
    format_octal(&out, 0644);
    buffer_append(&out, " ");
    format_octal(&out, 0);
    buffer_append(&out, " ");
    format_pointer(&out, 0);
    buffer_append(&out, " ");
    format_pointer(&out, 0x7ffd1234);
    buffer_append(&out, " ");
    format_hex(&out, 0);
    buffer_append(&out, " ");
    format_hex(&out, 0x1002);
    cr_assert_str_eq(buffer_text(&out), "0644 000 NULL 0x7ffd1234 0 0x1002");
}

Test(format, signal_names)
{
    cr_assert_str_eq(signal_name(SIGKILL), "SIGKILL");
    cr_assert_str_eq(signal_name(SIGSYS), "SIGSYS");
    cr_assert_str_eq(signal_name(32), "SIGRTMIN");
    cr_assert_str_eq(signal_name(33), "SIGRT_1");
    cr_assert_str_eq(signal_name(64), "SIGRT_32");
    cr_assert_null(signal_name(0));
    cr_assert_null(signal_name(65));
    format_signal_name(&out, SIGUSR1);
    buffer_append(&out, " ");
    format_signal_name(&out, 99);
    cr_assert_str_eq(buffer_text(&out), "SIGUSR1 99");
}

Test(format, errno_names)
{
    cr_assert_str_eq(errno_name(2), "ENOENT");
    cr_assert_str_eq(errno_message(2), "No such file or directory");
    cr_assert_str_eq(errno_name(11), "EAGAIN");
    cr_assert_str_eq(errno_name(95), "EOPNOTSUPP");
    cr_assert_null(errno_name(0));
    cr_assert_null(errno_name(100000));
}

Test(format, an_empty_buffer_is_an_empty_text)
{
    buffer_t empty;

    buffer_init(&empty);
    cr_assert_str_eq(buffer_text(&empty), "");
    buffer_printf(&empty, "%s", "");
    cr_assert_eq(empty.length, 0);
    buffer_free(&empty);
    buffer_clear(&empty);
    cr_assert_eq(empty.length, 0);
}

Test(format, buffer_growth_and_padding)
{
    for (int i = 0; i < 1000; i++)
        buffer_append_char(&out, 'x');
    cr_assert_eq(out.length, 1000);
    buffer_clear(&out);
    buffer_append(&out, "close(3) ");
    buffer_pad_to(&out, 40);
    buffer_printf(&out, "= %d", 0);
    cr_assert_str_eq(buffer_text(&out),
        "close(3)                                = 0");
}
