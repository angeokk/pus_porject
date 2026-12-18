# Requirements, assumptions, failure codes, examples and packet layouts

## 1. Requirements

1.  The application continuously reads TC (telecommand) packets from the console as hex bytes (one per line) until EOF or `quit`
2.  Check if stdin input is in hex form
3.  Parse input to pus_tc struct based on TC packet layout and assumptions
4.  Validate pus_tc based on TC packet layout and assumptions
5.  Create TM (telemetary) struct pus_tm replies for validated and not validated pus_tc. For not validated pus_tc the error code is added also. 
6.  Serialize reply
7.  Reply on console
8.  Stub packet error control (only DE AD pac/crc is accepted)
9.  Create unit test based on examples and edge cases


## 2. Assumptions

1.  **Standard.** ECSS-E-70-41A (PUS-A) with CCSDS space packets, big-endian.
2.  **Console format.** One packet per line, hex tokens separated by whitespace, case-insensitive. Tokens must have an even number of digits, so `1800C001` and `18 00 C0 01` are equal. Blank lines are ignored.
3.  **Length field.** The packet length field specifies the number of octets contained within the packet data field. The number shall be an unsigned integer “C” where:
C=(Number of octets in packet data field)-- 1
NOTE The actual length of the entire telecommand packet,
including the packet header, is 6 octets longer. The largest
telecommand packet length is 65542 octets.
4.  **TC data field header (4 octets).** Octet 0: bit 7 = secondary header flag (must be 0), bits 6–4 = PUS version (must be 1), bits 3–0 = ack flags. Then service type, sub-type and source ID (always 0). The ack bit positions are assumed to be bit 0 = acceptance and bit 3 = completion. Bits 1 and 2 for ack are ignored.
5.  **TM data field header (4 octets).** Octet 0: PUS version in bits 6–4, the rest spare. Then service type, sub-type and destination ID (always 0).
6.  **Source data.** TM(1,1) and TM(1,7): request ID. TM(1,2): request ID, 1-octet failure code. TM(17,2): none.
7.  **Request ID** is the first 4 octets of the TC (packet ID and sequence control). For input too malformed to read, the missing octets are 0 (all zeros for non-hex input).
8.  **PEC.** Stubbed to `DE AD` and covers all octets before it. A TC with another PEC is rejected with code 2.
9.  **APID.** The application has one configured APID. The console application uses `PUS_DEFAULT_APID` (0), while unit tests may configure another APID, such as `0x100`. TMs carry the configured APID, and TCs with another APID are rejected with code 0.
10. **Sequence flags.** All TMs are standalone (`11`). The TM sequence count starts at 1 and wraps from 14-bit value `0x3FFF` to 0. It is independent of TC sequence counts.
11. **TC(17,1)** has no application data. Extra application-data octets or a non-zero source ID are reported as code 5.
12. **Supported TC services/subtypes.** TC(17,1) is the only supported TC pair. Service 1 is TC-unsupported because it is a TM reporting service. Support is declared with named service/subtype values and a service/subtype table rather than a single hard-coded validation expression.
13. **Console input.** Input is read one line at a time with `fgets`. Lines longer than 4095 characters are rejected with code 1. Blank lines are ignored, while `quit` ends the application.
14. **TM reply identities.** TM(1,1) is acceptance success, TM(1,7) is completion success, TM(1,2) is acceptance failure, and TM(17,2) is the link connection report. The normal TM descriptions are looked up by service/subtype; TM(1,2) additionally contains its failure code in source data.

## 3. Failure codes (TM(1,2))

PUS-A leaves the failure code values mission specific, so these are defined here.

0 = illegal APID (PAC error)
1 = incomplete or invalid length packet (fewer than 6 octets, length field ≠ octets received, data field shorter than 6, more than 1024 octets or 4095 characters)
2 = incorrect checksum
3 = illegal packet type (version ≠ 0, type ≠ TC, data field header flag ≠ 1, secondary header flag ≠ 0, PUS version ≠ 1)
4 = illegal packet service or sub-type
5 = illegal or inconsistent application data. (non-hex or odd-digit input; unexpected application data)


## 4. Examples

1.  Correct test functionality (17.1) with ack flags bits 1001
18 00 C0 01 00 05 19 11 01 00 DE AD 
[18 00 C0 01 00 05 19 11 01 00 DE AD] - Tc TC_17_1 received
[08 00 C0 01 00 09 10 01 01 00 18 00 C0 01 DE AD] - Acc Success TM_1_1 emitted
[08 00 C0 02 00 05 10 11 02 00 DE AD] - Tm "Link Connection Report" TM_17_2 emitted
[08 00 C0 03 00 09 10 01 07 00 18 00 C0 01 DE AD] - Exe Success TM_1_7 emitted

2.  Correct test functionality (17.1) with ack flags bits 1000
18 00 C0 01 00 05 18 11 01 00 DE AD 
[18 00 C0 01 00 05 18 11 01 00 DE AD] - Tc TC_17_1 received
[08 00 C0 05 00 05 10 11 02 00 DE AD] - Tm "Link Connection Report" TM_17_2 emitted
[08 00 C0 06 00 09 10 01 07 00 18 00 C0 01 DE AD] - Exe Success TM_1_7 emitted

3.  Correct test functionality (17.1) with ack flags bits 0001
18 00 C0 01 00 05 11 11 01 00 DE AD 
[18 00 C0 01 00 05 11 11 01 00 DE AD] - Tc TC_17_1 received
[08 00 C0 07 00 09 10 01 01 00 18 00 C0 01 DE AD] - Acc Success TM_1_1 emitted
[08 00 C0 08 00 05 10 11 02 00 DE AD] - Tm "Link Connection Report" TM_17_2 emitted

4.  Correct test functionality (17.1) with ack flags bits 0000
18 00 C0 01 00 05 16 11 01 00 DE AD 
[18 00 C0 01 00 05 16 11 01 00 DE AD] - Tc TC_17_1 received
[08 00 C0 09 00 05 10 11 02 00 DE AD] - Tm "Link Connection Report" TM_17_2 emitted

5.  Illegal APID
19 00 C0 01 00 05 19 11 01 00 DE AD 
[08 00 C0 11 00 0A 10 01 02 00 19 00 C0 01 00 DE AD] - Acc Failure TM_1_2 emitted (code 0: illegal APID)

6.  Incomplete or invalid length packet
18 00 C0 01 00 06 49 11 01 00 DE AD 
[08 00 C0 10 00 0A 10 01 02 00 18 00 C0 01 01 DE AD] - Acc Failure TM_1_2 emitted (code 1: incomplete or invalid length packet)

7.  Incorrect checksum
18 00 C0 01 00 05 19 11 01 00 DE AB 
[08 00 C0 12 00 0A 10 01 02 00 18 00 C0 01 02 DE AD] - Acc Failure TM_1_2 emitted (code 2: incorrect checksum)

8.  Illegal packet type
18 00 C0 01 00 05 49 11 01 00 DE AD 
[08 00 C0 0D 00 0A 10 01 02 00 18 00 C0 01 03 DE AD] - Acc Failure TM_1_2 emitted (code 3: illegal packet type)

9.  Illegal packet service or sub-type
18 00 C0 01 00 05 19 10 01 00 DE AD 
[18 00 C0 01 00 05 19 10 01 00 DE AD] - Tc TC_16_1 received
[08 00 C0 13 00 0A 10 01 02 00 18 00 C0 01 04 DE AD] - Acc Failure TM_1_2 emitted (code 4: illegal packet service or sub-type)

10. Illegal or inconsistent application data
18 00 C0 01 00 06 19 11 01 00 00 DE AD 
[18 00 C0 01 00 06 19 11 01 00 00 DE AD] - Tc TC_17_1 received
[08 00 C0 15 00 0A 10 01 02 00 18 00 C0 01 05 DE AD] - Acc Failure TM_1_2 emitted (code 5: illegal or inconsistent application data)


## 5. Packet layouts

### TC (PUS-A)

```
octet 0       1       2       3       4       5       6       7       8       9      10       12
      +-------+-------+-------+-------+-------+-------+-------+-------+-------+-------+-------+
      | Packet ID     | Seq control   | Length        | flags | svc   | sub   | src   | PEC   |
      | 3|1|1|11 bits | 2|14 bits     | octets-1      | ver/  | type  | type  | ID    |       |
      |               |               |               | ack   |       |       |       |       |
      +-------+-------+-------+-------+-------+-------+-------+-------+-------+-------+-------+
                                                       \_____ data field header _____/
```

Example `18 00 C0 01 00 05 19 11 01 00 DE AD`: version 0, type 1, DFH flag 1, APID 0, flags 11, count 1, length 5, ack 1001, PUS version 1, (17,1), source 0, PEC DE AD.

### TM (PUS-A)

```
octet 0       1       2       3       4       5       6       7       8       9      10       10/14/15 12/16/17
      +-------+-------+-------+-------+-------+-------+-------+-------+-------+-------+-------+-------+
      | Packet ID     | Seq control   | Length        | src   | svc   | sub   | dest  | src   | PEC   |
      | 3|1|1|11 bits | 2|14 bits     | octets-1      | PUS   | type  | type  | ID    | data  |       |
      |               |               |               | ver   |       |       |       |       |       |
      +-------+-------+-------+-------+-------+-------+-------+-------+-------+-------+-------+-------+
                                                       \_____ data field header _____/
```
Source data is 4 octets for TM(1,1) and TM(1,7), 5 octets for TM(1,2), and 0 octets for TM(17,2).

Example `08 00 C0 01 00 09 10 01 01 00 18 00 C0 01 DE AD`: version 0, type 0, DFH flag 1, APID 0, flags 11, count 1, length 9, PUS version 1, (1,1), dest id 0, src data 18 00 C0 01, PEC DE AD.