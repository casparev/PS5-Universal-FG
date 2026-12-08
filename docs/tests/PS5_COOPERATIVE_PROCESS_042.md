# Test 042 — Cooperative process lifecycle

This process-only diagnostic asks whether the owner-controlled native title can start its packaged helper through standard `posix_spawn`, pass one Unix datagram socket endpoint and observe the helper's normal exit. It uses no GPU, capture service, overlays or broker resources. The owner registers and starts the test title manually. The helper is an internal part of that one test.

## Evidence and gate

The probe writes a fresh `PPSA99300-*.log` under `/data/ufg-lsfg` and flushes each `PROCESS_PROBE` record. Read it through the existing BFpilot collector. The reply wait and the later `waitpid` polling are each bounded to about two seconds. A `spawn_begin` with no `spawn_return` identifies an incomplete launch and leaves the foreground title to the owner for a normal manual close.

- `pass` requires socket creation, successful spawn, the exact reply from the packaged helper and a normal exit reaped by the owner.
- `fail` gives the operation and numeric error. Keep partial records and stop after the first hardware run if launch fails.
- A pass qualifies the process and endpoint prerequisites for a later broker frame-page and presentation test. Access to images from other titles remains open.

Title ID `PPSA99300`, app version `01.000.032`. Hardware result pending.
