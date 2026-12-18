# UML

```mermaid
classDiagram
    direction LR

    class main {
        fgets loop
        quit / EOF
    }
    class pus_app {
        +pus_app_init()
        +pus_app_process_line()
        +pus_format_replies()
    }
    class pus_tc {
        +pus_request_id()
        +pus_tc_parse()
        +pus_tc_validate()
    }
    class pus_tm {
        +pus_tm_init()
        +pus_tm_set_source_data()
        +pus_tm_to_hex()
    }
    class pus_hex {
        +pus_hex_parse()
        +pus_bytes_to_hex()
        +pus_line_is_blank()
    }
    class pus_pec {
        +pus_pec_compute()
    }

    class pus_tc_struct["struct pus_tc"] {
        header fields
        ack, service, subtype
        app_data_len
        pec
    }
    class pus_tm_struct["struct pus_tm"] {
        header fields
        service, subtype
        source_data
        pec
    }

    main --> pus_app
    pus_app --> pus_hex
    pus_app --> pus_tc
    pus_app --> pus_tm
    pus_tc --> pus_pec
    pus_tm --> pus_hex
    pus_tc ..> pus_tc_struct : parses into
    pus_tm ..> pus_tm_struct : constructs
```
