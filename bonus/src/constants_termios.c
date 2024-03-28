/*
** EPITECH PROJECT, 2024
** strace
** File description:
** Names of the terminal settings (struct termios) (bonus)
*/

#include "constants.h"
#include "xlat.h"

    #define CBAUD_MASK 010017
    #define CIBAUD_MASK 002003600000
    #define IBSHIFT 16
    #define CSIZE_MASK 060

typedef struct delay_s {
    uint32_t mask;
    const char *names[4];
    unsigned shift;
} delay_t;

static const xlat_t input_flags[] = {
    {01, "IGNBRK"}, {02, "BRKINT"}, {04, "IGNPAR"}, {010, "PARMRK"},
    {020, "INPCK"}, {040, "ISTRIP"}, {0100, "INLCR"}, {0200, "IGNCR"},
    {0400, "ICRNL"}, {01000, "IUCLC"}, {02000, "IXON"}, {04000, "IXANY"},
    {010000, "IXOFF"}, {020000, "IMAXBEL"}, {040000, "IUTF8"}, XLAT_END
};

static const xlat_t output_flags[] = {
    {01, "OPOST"}, {02, "OLCUC"}, {04, "ONLCR"}, {010, "OCRNL"},
    {020, "ONOCR"}, {040, "ONLRET"}, {0100, "OFILL"}, {0200, "OFDEL"},
    XLAT_END
};

static const xlat_t control_flags[] = {
    {0100, "CSTOPB"}, {0200, "CREAD"}, {0400, "PARENB"}, {01000, "PARODD"},
    {02000, "HUPCL"}, {04000, "CLOCAL"}, {010000000000, "CMSPAR"},
    {020000000000, "CRTSCTS"}, XLAT_END
};

static const xlat_t local_flags[] = {
    {01, "ISIG"}, {02, "ICANON"}, {04, "XCASE"}, {010, "ECHO"},
    {020, "ECHOE"}, {040, "ECHOK"}, {0100, "ECHONL"}, {0200, "NOFLSH"},
    {0100000, "IEXTEN"}, {01000, "ECHOCTL"}, {02000, "ECHOPRT"},
    {04000, "ECHOKE"}, {010000, "FLUSHO"}, {040000, "PENDIN"},
    {0400, "TOSTOP"}, {0200000, "EXTPROC"}, XLAT_END
};

static const xlat_t speeds[] = {
    {0, "B0"}, {1, "B50"}, {2, "B75"}, {3, "B110"}, {4, "B134"}, {5, "B150"},
    {6, "B200"}, {7, "B300"}, {010, "B600"}, {011, "B1200"}, {012, "B1800"},
    {013, "B2400"}, {014, "B4800"}, {015, "B9600"}, {016, "B19200"},
    {017, "B38400"}, {010000, "BOTHER"}, {010001, "B57600"},
    {010002, "B115200"}, {010003, "B230400"}, {010004, "B460800"},
    {010005, "B500000"}, {010006, "B576000"}, {010007, "B921600"},
    {010010, "B1000000"}, {010011, "B1152000"}, {010012, "B1500000"},
    {010013, "B2000000"}, {010014, "B2500000"}, {010015, "B3000000"},
    {010016, "B3500000"}, {010017, "B4000000"}, XLAT_END
};

static const xlat_t sizes[] = {
    {0, "CS5"}, {020, "CS6"}, {040, "CS7"}, {060, "CS8"}, XLAT_END
};

/* Output delays are fields, not flags: NL0 is printed for a zero field. */
static const delay_t delays[] = {
    {0400, {"NL0", "NL1", NULL, NULL}, 8},
    {03000, {"CR0", "CR1", "CR2", "CR3"}, 9},
    {014000, {"TAB0", "TAB1", "TAB2", "TAB3"}, 11},
    {020000, {"BS0", "BS1", NULL, NULL}, 13},
    {040000, {"VT0", "VT1", NULL, NULL}, 14},
    {0100000, {"FF0", "FF1", NULL, NULL}, 15},
};

static void format_output_flags(buffer_t *out, uint32_t flags)
{
    for (size_t i = 0; i < sizeof(delays) / sizeof(delays[0]); i++) {
        buffer_append(out, delays[i].names[(flags & delays[i].mask)
            >> delays[i].shift]);
        buffer_append_char(out, '|');
        flags &= ~delays[i].mask;
    }
    format_flags(out, output_flags, flags, "O???");
}

static void format_control_flags(buffer_t *out, uint32_t flags)
{
    format_enum(out, speeds, flags & CBAUD_MASK, "B???");
    buffer_append_char(out, '|');
    if (flags & CIBAUD_MASK) {
        format_enum(out, speeds, (flags & CIBAUD_MASK) >> IBSHIFT, "B???");
        buffer_printf(out, "<<IBSHIFT|");
    }
    format_enum(out, sizes, flags & CSIZE_MASK, "CS?");
    buffer_append_char(out, '|');
    format_flags(out, control_flags,
        flags & ~(uint32_t)(CBAUD_MASK | CIBAUD_MASK | CSIZE_MASK), "C???");
}

void format_termios_flags(buffer_t *out, const uint32_t flags[4])
{
    buffer_append(out, "c_iflag=");
    format_flags(out, input_flags, flags[0], "I???");
    buffer_append(out, ", c_oflag=");
    format_output_flags(out, flags[1]);
    buffer_append(out, ", c_cflag=");
    format_control_flags(out, flags[2]);
    buffer_append(out, ", c_lflag=");
    format_flags(out, local_flags, flags[3], "L???");
}
