#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pus.h"

static int checks, failures;

#define CHECK(cond) do { \
    checks++; \
    if (!(cond)) { failures++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } \
} while (0)

/* Runs a line through the app (TM seq count forced to `seq`) and joins replies with '|'. */
static void run(uint16_t apid, uint16_t seq, const char *line, char *out, size_t cap)
{
    struct pus_app app;
    struct pus_replies r;
    pus_app_init(&app, apid);
    app.tm_seq_count = seq;
    pus_app_process_line(&app, line, &r);

    out[0] = '\0';
    for (size_t i = 0; i < r.count; i++) {
        char hex[PUS_MAX_TM_OCTETS * 3];
        pus_tm_to_hex(&r.tm[i], hex, sizeof hex);
        if (i) strncat(out, "|", cap - strlen(out) - 1);
        strncat(out, hex, cap - strlen(out) - 1);
    }
}

static int expect(uint16_t apid, uint16_t seq, const char *line, const char *expected)
{
    char out[512];
    run(apid, seq, line, out, sizeof out);
    if (strcmp(out, expected) != 0) {
        printf("  input   : %.80s\n  expected: %s\n  actual  : %s\n", line, expected, out);
        return 0;
    }
    return 1;
}

static void test_examples(void)
{
    CHECK(expect(0, 1, "18 00 C0 01 00 05 19 11 01 00 DE AD",
        "08 00 C0 01 00 09 10 01 01 00 18 00 C0 01 DE AD|"
        "08 00 C0 02 00 05 10 11 02 00 DE AD|"
        "08 00 C0 03 00 09 10 01 07 00 18 00 C0 01 DE AD"));
    CHECK(expect(0, 5, "18 00 C0 01 00 05 18 11 01 00 DE AD",
        "08 00 C0 05 00 05 10 11 02 00 DE AD|"
        "08 00 C0 06 00 09 10 01 07 00 18 00 C0 01 DE AD"));
    CHECK(expect(0, 7, "18 00 C0 01 00 05 11 11 01 00 DE AD",
        "08 00 C0 07 00 09 10 01 01 00 18 00 C0 01 DE AD|"
        "08 00 C0 08 00 05 10 11 02 00 DE AD"));
    CHECK(expect(0, 9, "18 00 C0 01 00 05 16 11 01 00 DE AD",
        "08 00 C0 09 00 05 10 11 02 00 DE AD"));
    CHECK(expect(0, 0x11, "19 00 C0 01 00 05 19 11 01 00 DE AD",
        "08 00 C0 11 00 0A 10 01 02 00 19 00 C0 01 00 DE AD"));
    CHECK(expect(0, 0x10, "18 00 C0 01 00 06 49 11 01 00 DE AD",
        "08 00 C0 10 00 0A 10 01 02 00 18 00 C0 01 01 DE AD"));
    CHECK(expect(0, 0x12, "18 00 C0 01 00 05 19 11 01 00 DE Ab",
        "08 00 C0 12 00 0A 10 01 02 00 18 00 C0 01 02 DE AD"));
    CHECK(expect(0, 0x0D, "18 00 C0 01 00 05 49 11 01 00 DE AD",
        "08 00 C0 0D 00 0A 10 01 02 00 18 00 C0 01 03 DE AD"));
    CHECK(expect(0, 0x13, "18 00 C0 01 00 05 19 10 01 00 DE AD",
        "08 00 C0 13 00 0A 10 01 02 00 18 00 C0 01 04 DE AD"));
    CHECK(expect(0, 0x15, "18 00 C0 01 00 06 19 11 01 00 00 DE AD",
        "08 00 C0 15 00 0A 10 01 02 00 18 00 C0 01 05 DE AD"));
}

static void test_input_format(void)
{
    const char *ok = "08 00 C0 01 00 05 10 11 02 00 DE AD";
    CHECK(expect(0, 1, "1800C001000516110100DEAD", ok));
    CHECK(expect(0, 1, "  18\t00 c0 01 00 05 16 11 01 00 de ad  ", ok));
    CHECK(expect(0, 1, "1800 C001 0005 1611 0100 DEAD", ok));

    char out[64];
    run(0, 1, "", out, sizeof out);
    CHECK(out[0] == '\0');
    run(0, 1, "   \t ", out, sizeof out);
    CHECK(out[0] == '\0');

    /* non-hex and odd digit input: code 5, all-zero request ID */
    CHECK(expect(0, 1, "hello", "08 00 C0 01 00 0A 10 01 02 00 00 00 00 00 05 DE AD"));
    CHECK(expect(0, 1, "0x18 00", "08 00 C0 01 00 0A 10 01 02 00 00 00 00 00 05 DE AD"));
    CHECK(expect(0, 1, "18 00 C0 01 00 05 19 11 01 00 DE A",
        "08 00 C0 01 00 0A 10 01 02 00 00 00 00 00 05 DE AD"));
    CHECK(expect(0, 1, "18 0 0C0 01", "08 00 C0 01 00 0A 10 01 02 00 00 00 00 00 05 DE AD"));
}

static void test_length_edge_cases(void)
{
    /* missing request ID octets are zero */
    CHECK(expect(0, 1, "18", "08 00 C0 01 00 0A 10 01 02 00 18 00 00 00 01 DE AD"));
    CHECK(expect(0, 1, "18 00 C0 01 00 05 19 11 01",
        "08 00 C0 01 00 0A 10 01 02 00 18 00 C0 01 01 DE AD"));
    /* data field shorter than 6 octets, though consistent */
    CHECK(expect(0, 1, "18 00 C0 01 00 04 19 11 01 DE AD",
        "08 00 C0 01 00 0A 10 01 02 00 18 00 C0 01 01 DE AD"));
    /* length field larger than the data received */
    CHECK(expect(0, 1, "18 00 C0 01 00 06 19 11 01 00 DE AD",
        "08 00 C0 01 00 0A 10 01 02 00 18 00 C0 01 01 DE AD"));

    /* 1024 octets is accepted by the length check, but carries illegal app data */
    static char big[PUS_MAX_PACKET_OCTETS * 3 + 64];
    size_t n = 0;
    n += (size_t)sprintf(big + n, "18 00 C0 01 03 F9 19 11 01 00");
    for (size_t i = 0; i < PUS_MAX_PACKET_OCTETS - 12; i++) n += (size_t)sprintf(big + n, " 00");
    sprintf(big + n, " DE AD");
    CHECK(expect(0, 1, big, "08 00 C0 01 00 0A 10 01 02 00 18 00 C0 01 05 DE AD"));

    /* 1025 octets is too long */
    big[0] = '\0';
    n = 0;
    n += (size_t)sprintf(big + n, "18 00 C0 01 03 FA 19 11 01 00");
    for (size_t i = 0; i < PUS_MAX_PACKET_OCTETS - 11; i++) n += (size_t)sprintf(big + n, " 00");
    sprintf(big + n, " DE AD");
    CHECK(expect(0, 1, big, "08 00 C0 01 00 0A 10 01 02 00 18 00 C0 01 01 DE AD"));

    /* more than 4095 characters */
    static char longline[PUS_MAX_LINE_CHARS + 2];
    memset(longline, '0', PUS_MAX_LINE_CHARS + 1);
    longline[PUS_MAX_LINE_CHARS + 1] = '\0';
    CHECK(expect(0, 1, longline, "08 00 C0 01 00 0A 10 01 02 00 00 00 00 00 01 DE AD"));
}

static void test_validation(void)
{
    const char *f3 = "08 00 C0 01 00 0A 10 01 02 00 18 00 C0 01 03 DE AD";

    CHECK(expect(0, 1, "38 00 C0 01 00 05 19 11 01 00 DE AD",
        "08 00 C0 01 00 0A 10 01 02 00 38 00 C0 01 03 DE AD"));  /* version 1 */
    CHECK(expect(0, 1, "08 00 C0 01 00 05 19 11 01 00 DE AD",
        "08 00 C0 01 00 0A 10 01 02 00 08 00 C0 01 03 DE AD"));      /* TM, not TC */
    CHECK(expect(0, 1, "10 00 C0 01 00 05 19 11 01 00 DE AD",
        "08 00 C0 01 00 0A 10 01 02 00 10 00 C0 01 03 DE AD"));      /* DFH flag 0 */
    CHECK(expect(0, 1, "18 00 C0 01 00 05 99 11 01 00 DE AD", f3));  /* secondary header flag */
    CHECK(expect(0, 1, "18 00 C0 01 00 05 29 11 01 00 DE AD", f3));  /* PUS version 2 */
    CHECK(expect(0, 1, "18 00 C0 01 00 05 09 11 01 00 DE AD", f3));  /* PUS version 0 */

    /* service 1 as TC and other sub-types are unknown */
    CHECK(expect(0, 1, "18 00 C0 01 00 05 19 01 01 00 DE AD",
        "08 00 C0 01 00 0A 10 01 02 00 18 00 C0 01 04 DE AD"));
    CHECK(expect(0, 1, "18 00 C0 01 00 05 19 11 02 00 DE AD",
        "08 00 C0 01 00 0A 10 01 02 00 18 00 C0 01 04 DE AD"));

    /* source ID must be 0 */
    CHECK(expect(0, 1, "18 00 C0 01 00 05 19 11 01 01 DE AD",
        "08 00 C0 01 00 0A 10 01 02 00 18 00 C0 01 05 DE AD"));

    /* checksum is checked before packet type and APID */
    CHECK(expect(0, 1, "19 00 C0 01 00 05 49 11 01 00 00 00",
        "08 00 C0 01 00 0A 10 01 02 00 19 00 C0 01 02 DE AD"));
}

static void test_apid_and_sequence(void)
{
    /* APID 0x100 is accepted when configured, and carried by the TMs */
    CHECK(expect(0x100, 1, "19 00 C0 01 00 05 16 11 01 00 DE AD",
        "09 00 C0 01 00 05 10 11 02 00 DE AD"));
    CHECK(expect(0x100, 1, "18 00 C0 01 00 05 16 11 01 00 DE AD",
        "09 00 C0 01 00 0A 10 01 02 00 18 00 C0 01 00 DE AD"));

    /* the sequence count continues over several TCs, independent of the TC count */
    struct pus_app app;
    struct pus_replies r;
    pus_app_init(&app, 0);
    pus_app_process_line(&app, "18 00 C0 01 00 05 19 11 01 00 DE AD", &r);
    CHECK(r.count == 3 && r.tm[0].seq_count == 1 && r.tm[2].seq_count == 3);
    pus_app_process_line(&app, "18 00 C0 63 00 05 19 11 01 00 DE AD", &r);
    CHECK(r.count == 3 && r.tm[0].seq_count == 4 && r.tm[2].seq_count == 6);
    pus_app_process_line(&app, "garbage", &r);
    CHECK(r.count == 1 && r.tm[0].seq_count == 7 && r.tm[0].seq_flags == 3);

    /* 14 bit wrap */
    app.tm_seq_count = 0x3FFF;
    pus_app_process_line(&app, "18 00 C0 01 00 05 16 11 01 00 DE AD", &r);
    CHECK(r.tm[0].seq_count == 0x3FFF && app.tm_seq_count == 0);
}

static void test_text_output(void)
{
    struct pus_app app;
    struct pus_replies r;
    char text[PUS_MAX_OUTPUT_CHARS];

    pus_app_init(&app, 0);
    pus_app_process_line(&app, "18 00 C0 01 00 05 19 11 01 00 DE AD", &r);
    pus_format_replies(&r, text, sizeof text);
    CHECK(strcmp(text,
        "[18 00 C0 01 00 05 19 11 01 00 DE AD] - Tc TC_17_1 received\n"
        "[08 00 C0 01 00 09 10 01 01 00 18 00 C0 01 DE AD] - Acc Success TM_1_1 emitted\n"
        "[08 00 C0 02 00 05 10 11 02 00 DE AD] - Tm \"Link Connection Report\" TM_17_2 emitted\n"
        "[08 00 C0 03 00 09 10 01 07 00 18 00 C0 01 DE AD] - Exe Success TM_1_7 emitted\n") == 0);

    /* the TC is reported as received only when it got past the packet checks */
    pus_app_init(&app, 0);
    pus_app_process_line(&app, "18 00 C0 01 00 05 19 10 01 00 DE AD", &r);
    pus_format_replies(&r, text, sizeof text);
    CHECK(strcmp(text,
        "[18 00 C0 01 00 05 19 10 01 00 DE AD] - Tc TC_16_1 received\n"
        "[08 00 C0 01 00 0A 10 01 02 00 18 00 C0 01 04 DE AD] - "
        "Acc Failure TM_1_2 emitted (code 4: illegal packet service or sub-type)\n") == 0);

    pus_app_init(&app, 0);
    pus_app_process_line(&app, "18 00 C0 01 00 06 19 11 01 00 00 DE AD", &r);
    pus_format_replies(&r, text, sizeof text);
    CHECK(strstr(text, "Tc TC_17_1 received\n") != NULL);
    CHECK(strstr(text, "(code 5: illegal or inconsistent application data)\n") != NULL);

    const char *rejected[] = {
        "19 00 C0 01 00 05 19 11 01 00 DE AD",  /* code 0 */
        "18 00 C0 01 00 06 49 11 01 00 DE AD",  /* code 1 */
        "18 00 C0 01 00 05 19 11 01 00 DE Ab",  /* code 2 */
        "18 00 C0 01 00 05 49 11 01 00 DE AD",  /* code 3 */
        "zz",                                   /* code 5 */
    };
    for (size_t i = 0; i < sizeof rejected / sizeof rejected[0]; i++) {
        pus_app_init(&app, 0);
        pus_app_process_line(&app, rejected[i], &r);
        pus_format_replies(&r, text, sizeof text);
        CHECK(strstr(text, "received") == NULL);
        CHECK(strstr(text, "Acc Failure TM_1_2 emitted (code ") != NULL);
    }

    pus_app_process_line(&app, "", &r);
    CHECK(pus_format_replies(&r, text, sizeof text) == 0);
}

static void test_units(void)
{
    uint8_t buf[8];
    size_t n = 0;
    CHECK(pus_hex_parse("0a Ff", buf, sizeof buf, &n) == 0 && n == 2 && buf[0] == 0x0A && buf[1] == 0xFF);
    CHECK(pus_hex_parse("0a Ff 00 00 00", buf, 4, &n) != 0);

    struct pus_tc tc;
    const uint8_t raw[] = {0x18, 0x00, 0xC0, 0x01, 0x00, 0x05, 0x19, 0x11, 0x01, 0x00, 0xDE, 0xAD};
    CHECK(pus_tc_parse(raw, sizeof raw, &tc) == PUS_OK);
    CHECK(tc.version == 0 && tc.type == 1 && tc.dfh_flag == 1 && tc.apid == 0);
    CHECK(tc.seq_flags == 3 && tc.seq_count == 1 && tc.length == 5);
    CHECK(tc.sec_hdr_flag == 0 && tc.pus_version == 1 && tc.ack == 9);
    CHECK(tc.service == 17 && tc.subtype == 1 && tc.source_id == 0 && tc.pec == 0xDEAD);
    CHECK(pus_tc_validate(&tc, raw, sizeof raw, 0) == PUS_OK);

    struct pus_tm tm;
    uint8_t out[PUS_MAX_TM_OCTETS];
    pus_tm_init(&tm, 0, 1, 17, 2);
    CHECK(pus_tm_serialize(&tm, out, sizeof out) == 12);
    CHECK(pus_tm_serialize(&tm, out, 11) == 0);
}

int main(void)
{
    test_examples();
    test_input_format();
    test_length_edge_cases();
    test_validation();
    test_apid_and_sequence();
    test_text_output();
    test_units();

    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
