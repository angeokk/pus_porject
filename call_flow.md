# Cross-module function call flow

```mermaid
sequenceDiagram
    participant main
    participant app as pus_app
    participant hex as pus_hex
    participant tc as pus_tc
    participant pec as pus_pec
    participant tm as pus_tm

    main->>app: pus_app_init
    main->>app: pus_app_process_line
    app->>hex: pus_line_is_blank
    app->>hex: pus_hex_parse
    app->>tc: pus_tc_parse
    app->>tc: pus_request_id
    app->>tc: pus_tc_validate
    tc->>pec: pus_pec_compute
    app->>tm: pus_tm_init
    app->>tm: pus_tm_set_source_data

    main->>app: pus_format_replies
    app->>hex: pus_bytes_to_hex
    app->>tm: pus_tm_to_hex
    tm->>hex: pus_bytes_to_hex
```

## Function roles

- `main.c`
  - `pus_app_init`: initializes the application APID and TM sequence count.
  - `pus_app_process_line`: processes one console line from hex parsing through reply creation.
  - `pus_format_replies`: builds the console text for the TC and TM replies.

- `pus_app.c`
  - Coordinates the `main -> app -> hex/tc/tm` flow.
  - Creates success and failure TMs from the validation result.

- `pus_hex.c`
  - `pus_line_is_blank`: recognizes whitespace-only input.
  - `pus_hex_parse`: converts separated hex text into bytes.
  - `pus_bytes_to_hex`: converts packet bytes back into console hex text.

- `pus_tc.c`
  - `pus_request_id`: copies the first four TC octets as the request ID.
  - `pus_tc_parse`: fills `struct pus_tc` with packet fields.
  - `pus_tc_validate`: checks PEC, packet type, APID, supported service/subtype, and application data.

- `pus_pec.c`
  - `pus_pec_compute`: performs the project's PEC stub calculation.

- `pus_tm.c`
  - `pus_tm_init`: initializes TM header fields and the PEC stub.
  - `pus_tm_set_source_data`: sets the TM source data and updates the TM length.
  - `pus_tm_to_hex`: serializes a TM and converts it to hex text.

Private functions such as `trim_eol`, `drain_line`, `new_tm`, `add_success`, `add_failure`, `failure_text`, and `pus_tm_describe` are omitted because they are used only inside their own modules.
