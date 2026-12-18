#ifndef PUS_H
#define PUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Limits */
#define PUS_MAX_PACKET_OCTETS 1024u
#define PUS_MAX_LINE_CHARS    4095u
#define PUS_MAX_HEX_OCTETS    (PUS_MAX_LINE_CHARS / 2u + 1u)
#define PUS_HEADER_OCTETS     6u  /* packet header */
#define PUS_TC_DFH_OCTETS     4u  /* TC data field header */
#define PUS_TM_DFH_OCTETS     4u  /* TM data field header */
#define PUS_PEC_OCTETS        2u
#define PUS_MIN_TC_OCTETS     (PUS_HEADER_OCTETS + PUS_TC_DFH_OCTETS + PUS_PEC_OCTETS)
#define PUS_REQUEST_ID_OCTETS 4u
#define PUS_MAX_TM_SRC_DATA   (PUS_REQUEST_ID_OCTETS + 1u)  /* request ID and failure code */
#define PUS_MAX_TM_OCTETS     (PUS_HEADER_OCTETS + PUS_TM_DFH_OCTETS + PUS_MAX_TM_SRC_DATA + PUS_PEC_OCTETS)
#define PUS_MAX_REPLIES       3u
#define PUS_MAX_OUTPUT_CHARS  4096u  /* console text for one TC and its replies */

#define PUS_PEC_STUB          0xDEADu
#define PUS_DEFAULT_APID      0u
#define PUS_VERSION           1u

/* Ack flag bit positions in the TC data field header */
#define PUS_ACK_ACCEPTANCE    0x01u
#define PUS_ACK_COMPLETION    0x08u

/* Failure codes carried in TM(1,2) */
enum pus_err {
    PUS_OK = -1,
    PUS_ERR_ILLEGAL_APID = 0,
    PUS_ERR_LENGTH = 1,
    PUS_ERR_CHECKSUM = 2,
    PUS_ERR_PACKET_TYPE = 3,
    PUS_ERR_SERVICE = 4,
    PUS_ERR_APP_DATA = 5
};

struct pus_tc {
    uint8_t  version;       /* packet version number, must be 0 */
    uint8_t  type;          /* 1 = TC */
    uint8_t  dfh_flag;      /* data field header flag, must be 1 */
    uint16_t apid;
    uint8_t  seq_flags;
    uint16_t seq_count;
    uint16_t length;        /* octets in data field - 1 */
    uint8_t  sec_hdr_flag;  /* must be 0 */
    uint8_t  pus_version;   /* must be 1 */
    uint8_t  ack;           /* 4 ack flag bits */
    uint8_t  service;
    uint8_t  subtype;
    uint8_t  source_id;     /* always 0 */
    size_t   app_data_len;  /* TC(17,1) has no application data, so it is not stored */
    uint16_t pec;
    uint8_t  request_id[PUS_REQUEST_ID_OCTETS];
};

struct pus_tm {
    uint8_t  version;
    uint8_t  type;          /* 0 = TM */
    uint8_t  dfh_flag;
    uint16_t apid;
    uint8_t  seq_flags;
    uint16_t seq_count;
    uint16_t length;
    uint8_t  pus_version;
    uint8_t  service;
    uint8_t  subtype;
    uint8_t  dest_id;
    uint8_t  source_data[PUS_MAX_TM_SRC_DATA];
    size_t   source_data_len;
    uint16_t pec;
};

struct pus_app {
    uint16_t apid;
    uint16_t tm_seq_count;  /* count of the next TM */
};

struct pus_replies {
    struct pus_tm tm[PUS_MAX_REPLIES];
    size_t count;
    /* Set when the TC passed the length, checksum, packet type and APID checks */
    int      tc_received;
    uint8_t  tc_service;
    uint8_t  tc_subtype;
    uint8_t  tc_raw[PUS_MAX_PACKET_OCTETS];
    size_t   tc_raw_len;
};

enum pus_tc_service {
    PUS_SERVICE_TEST = 17
};

enum pus_tc_test_subservice {
    PUS_TEST_PERFORM_CONNECTION_TEST = 1
};

enum pus_tm_service {
    PUS_TM_SERVICE_ACCEPTANCE = 1,
    PUS_TM_SERVICE_TEST = 17
};

enum pus_tm_service_1_subtype {
    PUS_TM_1_1_ACCEPTANCE_SUCCESS = 1,
    PUS_TM_1_2_ACCEPTANCE_FAILURE = 2,
    PUS_TM_1_7_COMPLETION_SUCCESS = 7
};

enum pus_tm_service_17_subtype {
    PUS_TM_17_2_LINK_CONNECTION_REPORT = 2
};


/* Hex input (pus_hex.c) */
int  pus_hex_parse(const char *line, uint8_t *out, size_t cap, size_t *out_len);
int  pus_line_is_blank(const char *line);
size_t pus_bytes_to_hex(const uint8_t *data, size_t len, char *out, size_t cap);

/* Packet error control stub (pus_pec.c) */
uint16_t pus_pec_compute(const uint8_t *data, size_t len);

/* TC handling (pus_tc.c) */
void pus_request_id(const uint8_t *buf, size_t len, uint8_t out[PUS_REQUEST_ID_OCTETS]);
int  pus_tc_parse(const uint8_t *buf, size_t len, struct pus_tc *tc);
bool pus_tc_is_supported(uint8_t service, uint8_t subtype);
int  pus_tc_validate(const struct pus_tc *tc, const uint8_t *buf, size_t len, uint16_t apid);

/* TM handling (pus_tm.c) */
void   pus_tm_init(struct pus_tm *tm, uint16_t apid, uint16_t seq_count,
                   uint8_t service, uint8_t subtype);
void   pus_tm_set_source_data(struct pus_tm *tm, const uint8_t *data, size_t len);
size_t pus_tm_serialize(const struct pus_tm *tm, uint8_t *out, size_t cap);
size_t pus_tm_to_hex(const struct pus_tm *tm, char *out, size_t cap);

/* Application (pus_app.c) */
void pus_app_init(struct pus_app *app, uint16_t apid);
void pus_app_process_line(struct pus_app *app, const char *line, struct pus_replies *replies);
size_t pus_tm_describe(const struct pus_tm *tm, char *out, size_t cap);
size_t pus_format_replies(const struct pus_replies *replies, char *out, size_t cap);

#endif
