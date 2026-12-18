#include <stdio.h>
#include <string.h>

#include "pus.h"

struct pus_tm_description {
    uint8_t service;
    uint8_t subtype;
    const char *text;
};

static const struct pus_tm_description tm_descriptions[] = {
    { PUS_TM_SERVICE_ACCEPTANCE,
      PUS_TM_1_1_ACCEPTANCE_SUCCESS,
      "Acc Success TM_1_1 emitted" },

    { PUS_TM_SERVICE_ACCEPTANCE,
      PUS_TM_1_7_COMPLETION_SUCCESS,
      "Exe Success TM_1_7 emitted" },

    { PUS_TM_SERVICE_TEST,
      PUS_TM_17_2_LINK_CONNECTION_REPORT,
      "Tm \"Link Connection Report\" TM_17_2 emitted" }
};

void pus_app_init(struct pus_app *app, uint16_t apid)
{
    app->apid = apid;
    app->tm_seq_count = 1;
}

static struct pus_tm *new_tm(struct pus_app *app, struct pus_replies *r,
                             uint8_t service, uint8_t subtype)
{
    struct pus_tm *tm = &r->tm[r->count++];
    pus_tm_init(tm, app->apid, app->tm_seq_count, service, subtype);
    app->tm_seq_count = (uint16_t)((app->tm_seq_count + 1u) & 0x3FFFu);
    return tm;
}

static void add_success(struct pus_app *app, struct pus_replies *r,
                        uint8_t subtype, const uint8_t request_id[PUS_REQUEST_ID_OCTETS])
{
    struct pus_tm *tm = new_tm(app, r, PUS_TM_SERVICE_ACCEPTANCE, subtype);
    pus_tm_set_source_data(tm, request_id, PUS_REQUEST_ID_OCTETS);
}

static void add_failure(struct pus_app *app, struct pus_replies *r,
                        const uint8_t request_id[PUS_REQUEST_ID_OCTETS], int code)
{
    uint8_t data[PUS_MAX_TM_SRC_DATA];

    memcpy(data, request_id, PUS_REQUEST_ID_OCTETS);
    data[PUS_REQUEST_ID_OCTETS] = (uint8_t)code;
    struct pus_tm *tm = new_tm(app, r, PUS_TM_SERVICE_ACCEPTANCE, PUS_TM_1_2_ACCEPTANCE_FAILURE);
    pus_tm_set_source_data(tm, data, sizeof data);
}

/*
 * Handles one input line: hex check, parse, validate and build the TM replies.
 * Blank lines yield no replies.
 */
void pus_app_process_line(struct pus_app *app, const char *line, struct pus_replies *replies)
{
    uint8_t buf[PUS_MAX_HEX_OCTETS];
    uint8_t request_id[PUS_REQUEST_ID_OCTETS] = {0};
    size_t len = 0;
    struct pus_tc tc;
    int err;

    replies->count = 0;
    replies->tc_received = 0;
    replies->tc_raw_len = 0;
    if (pus_line_is_blank(line)) return;

    memset(&tc, 0, sizeof tc);

    if (strlen(line) > PUS_MAX_LINE_CHARS) {
        add_failure(app, replies, request_id, PUS_ERR_LENGTH);
        return;
    }
    if (pus_hex_parse(line, buf, sizeof buf, &len) != 0) {
        add_failure(app, replies, request_id, PUS_ERR_APP_DATA);
        return;
    }

    err = pus_tc_parse(buf, len, &tc);
    pus_request_id(buf, len, request_id);
    if (err == PUS_OK) err = pus_tc_validate(&tc, buf, len, app->apid);

    /* Service and application data errors are only found in a TC that was accepted as a packet */
    if (err == PUS_OK || err == PUS_ERR_SERVICE || err == PUS_ERR_APP_DATA) {
        replies->tc_received = 1;
        replies->tc_service = tc.service;
        replies->tc_subtype = tc.subtype;
        memcpy(replies->tc_raw, buf, len);
        replies->tc_raw_len = len;
    }
    if (err != PUS_OK) {
        add_failure(app, replies, request_id, err);
        return;
    }

    if (tc.ack & PUS_ACK_ACCEPTANCE) add_success(app, replies, PUS_TM_1_1_ACCEPTANCE_SUCCESS, request_id);
    new_tm(app, replies, PUS_TM_SERVICE_TEST, PUS_TM_17_2_LINK_CONNECTION_REPORT);
    if (tc.ack & PUS_ACK_COMPLETION) add_success(app, replies, PUS_TM_1_7_COMPLETION_SUCCESS, request_id);
}

static const char *failure_text(unsigned code)
{
    switch (code) {
    case PUS_ERR_ILLEGAL_APID:  return "illegal APID";
    case PUS_ERR_LENGTH:        return "incomplete or invalid length packet";
    case PUS_ERR_CHECKSUM:      return "incorrect checksum";
    case PUS_ERR_PACKET_TYPE:   return "illegal packet type";
    case PUS_ERR_SERVICE:       return "illegal packet service or sub-type";
    case PUS_ERR_APP_DATA:      return "illegal or inconsistent application data";
    default:                    return "unknown failure";
    }
}

/* Text for a TM, e.g. `Acc Success TM_1_1 emitted`. Returns the length written. */
size_t pus_tm_describe(const struct pus_tm *tm, char *out, size_t cap)
{
    if (tm->service == PUS_TM_SERVICE_ACCEPTANCE &&
        tm->subtype == PUS_TM_1_2_ACCEPTANCE_FAILURE) {
        unsigned code = tm->source_data_len > PUS_REQUEST_ID_OCTETS ? tm->source_data[PUS_REQUEST_ID_OCTETS] : 0;

        int written = snprintf(out, cap,
                               "Acc Failure TM_1_2 emitted (code %u: %s)",
                               code, failure_text(code));
        return written < 0 ? 0 : (size_t)written;
    }

    for (size_t i = 0; i < sizeof(tm_descriptions) / sizeof(tm_descriptions[0]); i++) {
        if (tm_descriptions[i].service == tm->service &&
            tm_descriptions[i].subtype == tm->subtype) {
            int written = snprintf(out, cap, "%s", tm_descriptions[i].text);
            return written < 0 ? 0 : (size_t)written;
        }
    }

    int written = snprintf(out, cap, "TM_%u_%u emitted", (unsigned)tm->service, (unsigned)tm->subtype);
    return written < 0 ? 0 : (size_t)written;
}

/*
 * Console text for one processed line: the received TC (if any) followed by each TM,
 * as `[hex] - description`, one per line. Returns the length written.
 */
size_t pus_format_replies(const struct pus_replies *replies, char *out, size_t cap)
{
    char hex[PUS_MAX_PACKET_OCTETS * 3];
    char text[96];
    size_t used = 0;

    if (cap == 0) return 0;
    out[0] = '\0';

    if (replies->tc_received && pus_bytes_to_hex(replies->tc_raw, replies->tc_raw_len, hex, sizeof hex)) {
        int n = snprintf(out + used, cap - used, "[%s] - Tc TC_%u_%u received\n", hex,
                         (unsigned)replies->tc_service, (unsigned)replies->tc_subtype);
        if (n > 0) used += (size_t)n < cap - used ? (size_t)n : cap - used - 1;
    }
    for (size_t i = 0; i < replies->count; i++) {
        if (!pus_tm_to_hex(&replies->tm[i], hex, sizeof hex)) continue;
        pus_tm_describe(&replies->tm[i], text, sizeof text);
        int n = snprintf(out + used, cap - used, "[%s] - %s\n", hex, text);
        if (n > 0) used += (size_t)n < cap - used ? (size_t)n : cap - used - 1;
    }
    return used;
}
