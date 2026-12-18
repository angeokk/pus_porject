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
| `include/pus.h` | `struct pus_tc`, `struct pus_tm`, failure codes, API |
| `src/pus_hex.c` | hex check and parsing of a console line |
| `src/pus_tc.c` | TC parse (length check) and validation |
| `src/pus_tm.c` | TM construction and serialization |
| `src/pus_pec.c` | PEC stub (always `DE AD`) |
| `src/pus_app.c` | per-line processing: hex → parse → validate → TM replies; console text |
| `src/main.c` | console loop |
| `tests/test_pus.c` | unit tests |

## Decisions where the requirements are open

- Check order: line > 4095 chars (1), hex (5), length (1), PEC (2), packet type (3), APID (0), service/sub-type (4), application data (5).
- Non-hex and odd-digit lines, and lines over 4095 characters, are reported with an all-zero request ID.
- A TM(1,2) is emitted for every rejected line regardless of the ack flags; its source data is the request ID and the failure code only, with no failure data.
- A non-zero source ID is reported as code 5.
- Output follows the examples: `[hex] - text` per line. The TC line (`Tc TC_s_ss received`) is only printed for a TC that passed the length, checksum, packet type and APID checks, as in examples 1-4, 9 and 10.
- TM sequence count is 14 bits and wraps from 0x3FFF to 0.
