# PUS-A TC/TM console application

Reads PUS-A telecommand packets (hex, one per line) from stdin and writes the received TC and the TM replies to stdout as `[hex] - text`, as specified in [requirements.md](requirements.md). Stops at EOF or `quit`.

## Build, test, run

```
make          # build/pus_app
make test     # build/test_pus (examples from requirements.md plus edge cases)
echo "18 00 C0 01 00 05 19 11 01 00 DE AD" | build/pus_app
```

## Layout

| File | Purpose |
|------|---------|
| `include/pus.h` | Packet structures, limits, failure codes, service/TM enums, and public API |
| `src/pus_hex.c` | Hex-line parsing and byte-to-hex conversion |
| `src/pus_tc.c` | TC parsing, supported `(service, subtype)` lookup, and validation |
| `src/pus_tm.c` | TM construction and serialization |
| `src/pus_pec.c` | PEC stub (always `DE AD`) |
| `src/pus_app.c` | Per-line processing, ACK replies, failure TMs, and console descriptions |
| `src/main.c` | `fgets` console loop, line trimming, and EOF/`quit` handling |
| `tests/test_pus.c` | Example packets, edge cases, text output, and unit checks |

## Implementation decisions

- Console APID is `PUS_DEFAULT_APID` (0). Unit tests may initialize the application with a different APID, such as `0x100`.
- Validation order is line length, hex input, packet length, PEC, packet type, APID, supported TC service/subtype, then application data/source ID.
- Only TC(17,1) is supported. `pus_tc_is_supported` searches a private `(service, subtype)` table in `pus_tc.c`.
- Non-hex and odd-digit lines, and lines longer than 4095 characters, use an all-zero request ID for failure TM(1,2).
- TM(1,2) is emitted for every rejected line regardless of ACK flags. Its source data contains the request ID and the 1-octet failure code only.
- TM(1,1), TM(1,7), and TM(17,2) use named enums. TM(1,2) is formatted separately because it includes a failure code.
- Normal TM descriptions are stored in a private service/subtype table in `pus_app.c`.
- Output follows the examples: `[hex] - text` per line. The TC line is printed after length, PEC, packet type, APID, and service validation reaches a service/application-data result.
- TM sequence count is 14 bits and wraps from `0x3FFF` to `0`. It is independent of TC sequence counts.
