#include <string.h>

#include "pus.h"

static const struct {
    uint8_t service;
    uint8_t subtype;
} supported_services[] = {
    { PUS_SERVICE_TEST, PUS_TEST_PERFORM_CONNECTION_TEST }
};

static uint16_t be16(const uint8_t *p)
{
    return (uint16_t)((p[0] << 8) | p[1]);
}

/* Request ID = first 4 octets of the TC; missing octets are 0. */
void pus_request_id(const uint8_t *buf, size_t len, uint8_t out[PUS_REQUEST_ID_OCTETS])
{
    memset(out, 0, PUS_REQUEST_ID_OCTETS);
    if (buf == NULL) return;
    for (size_t i = 0; i < PUS_REQUEST_ID_OCTETS && i < len; i++) out[i] = buf[i];
}

/*
 * Checks the packet length and fills the TC struct.
 * Returns PUS_OK or PUS_ERR_LENGTH.
 */
int pus_tc_parse(const uint8_t *buf, size_t len, struct pus_tc *tc)
{
    memset(tc, 0, sizeof *tc);
    pus_request_id(buf, len, tc->request_id);

    if (len < PUS_MIN_TC_OCTETS || len > PUS_MAX_PACKET_OCTETS) return PUS_ERR_LENGTH;

    tc->length = be16(buf + 4);
    if ((size_t)tc->length + 1u != len - PUS_HEADER_OCTETS) return PUS_ERR_LENGTH;

    uint16_t packet_id = be16(buf);
    tc->version   = (uint8_t)(packet_id >> 13);
    tc->type      = (uint8_t)((packet_id >> 12) & 1u);
    tc->dfh_flag  = (uint8_t)((packet_id >> 11) & 1u);
    tc->apid      = packet_id & 0x07FFu;

    uint16_t seq = be16(buf + 2);
    tc->seq_flags = (uint8_t)(seq >> 14);
    tc->seq_count = seq & 0x3FFFu;

    tc->sec_hdr_flag = (uint8_t)(buf[6] >> 7);
    tc->pus_version  = (uint8_t)((buf[6] >> 4) & 0x07u);
    tc->ack          = buf[6] & 0x0Fu;
    tc->service      = buf[7];
    tc->subtype      = buf[8];
    tc->source_id    = buf[9];

    tc->app_data_len = len - PUS_MIN_TC_OCTETS;
    tc->pec = be16(buf + len - PUS_PEC_OCTETS);
    return PUS_OK;
}

bool pus_tc_is_supported(uint8_t service, uint8_t subtype)
{
    for (size_t i = 0; i < sizeof(supported_services) / sizeof(supported_services[0]); i++) {
        if (supported_services[i].service == service &&
            supported_services[i].subtype == subtype) {
            return true;
        }
    }
    return false;
}

/*
 * Validates a parsed TC; `buf`/`len` are the raw octets covered by the PEC.
 * Checks run in this order: checksum, packet type, APID, service, app data.
 * Returns PUS_OK or the failure code.
 */
int pus_tc_validate(const struct pus_tc *tc, const uint8_t *buf, size_t len, uint16_t apid)
{
    if (tc->pec != pus_pec_compute(buf, len - PUS_PEC_OCTETS)) return PUS_ERR_CHECKSUM;

    if (tc->version != 0 || tc->type != 1 || tc->dfh_flag != 1 ||
        tc->sec_hdr_flag != 0 || tc->pus_version != PUS_VERSION) {
        return PUS_ERR_PACKET_TYPE;
    }

    if (tc->apid != apid) return PUS_ERR_ILLEGAL_APID;

    if (!pus_tc_is_supported(tc->service, tc->subtype)) return PUS_ERR_SERVICE;

    if (tc->app_data_len != 0 || tc->source_id != 0) return PUS_ERR_APP_DATA;

    return PUS_OK;
}
