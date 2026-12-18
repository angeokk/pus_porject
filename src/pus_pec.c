#include "pus.h"

/* Stub: the packet error control is always DE AD, whatever the data. */
uint16_t pus_pec_compute(const uint8_t *data, size_t len)
{
    (void)data;
    (void)len;
    return PUS_PEC_STUB;
}
