#include <string.h>

#include "pus.h"

void pus_tm_init(struct pus_tm *tm, uint16_t apid, uint16_t seq_count,
                 uint8_t service, uint8_t subtype)
{
    memset(tm, 0, sizeof *tm);
    tm->version = 0;
    tm->type = 0;
    tm->dfh_flag = 1;
    tm->apid = apid & 0x07FFu;
    tm->seq_flags = 3;
    tm->seq_count = seq_count & 0x3FFFu;
    tm->pus_version = PUS_VERSION;
    tm->service = service;
    tm->subtype = subtype;
    tm->dest_id = 0;
    tm->pec = PUS_PEC_STUB;
    tm->length = (uint16_t)(PUS_TM_DFH_OCTETS + PUS_PEC_OCTETS - 1u);
}

void pus_tm_set_source_data(struct pus_tm *tm, const uint8_t *data, size_t len)
{
    if (len > PUS_MAX_TM_SRC_DATA) len = PUS_MAX_TM_SRC_DATA;
    memcpy(tm->source_data, data, len);
    tm->source_data_len = len;
    tm->length = (uint16_t)(PUS_TM_DFH_OCTETS + len + PUS_PEC_OCTETS - 1u);
}

/* Returns the number of octets written, or 0 if `cap` is too small. */
size_t pus_tm_serialize(const struct pus_tm *tm, uint8_t *out, size_t cap)
{
    size_t total = PUS_HEADER_OCTETS + (size_t)tm->length + 1u;
    if (cap < total) return 0;

    uint16_t packet_id = (uint16_t)(((tm->version & 0x07u) << 13) | ((tm->type & 1u) << 12) |
                                    ((tm->dfh_flag & 1u) << 11) | (tm->apid & 0x07FFu));
    uint16_t seq = (uint16_t)(((tm->seq_flags & 0x03u) << 14) | (tm->seq_count & 0x3FFFu));

    out[0] = (uint8_t)(packet_id >> 8);
    out[1] = (uint8_t)packet_id;
    out[2] = (uint8_t)(seq >> 8);
    out[3] = (uint8_t)seq;
    out[4] = (uint8_t)(tm->length >> 8);
    out[5] = (uint8_t)tm->length;
    out[6] = (uint8_t)((tm->pus_version & 0x07u) << 4);
    out[7] = tm->service;
    out[8] = tm->subtype;
    out[9] = tm->dest_id;
    memcpy(out + 10, tm->source_data, tm->source_data_len);
    out[total - 2] = (uint8_t)(tm->pec >> 8);
    out[total - 1] = (uint8_t)tm->pec;
    return total;
}

size_t pus_tm_to_hex(const struct pus_tm *tm, char *out, size_t cap)
{
    uint8_t raw[PUS_MAX_TM_OCTETS];
    size_t n = pus_tm_serialize(tm, raw, sizeof raw);

    return pus_bytes_to_hex(raw, n, out, cap);
}
