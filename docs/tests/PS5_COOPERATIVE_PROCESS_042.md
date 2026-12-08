# Test 042 — Cooperative process lifecycle

This process-only diagnostic asks whether the owner-controlled native title can start its packaged helper through standard `posix_spawn`, pass one Unix datagram socket endpoint and observe the helper's normal exit. It uses no GPU, capture service, overlays or broker resources. The owner registers and starts the test title manually. The helper is an internal part of that one test.

## Evidence and gate

The probe writes a fresh `PPSA99300-*.log` under `/data/ufg-lsfg` and flushes each `PROCESS_PROBE` record. Read it through the existing BFpilot collector. The reply wait and the later `waitpid` polling are each bounded to about two seconds. A `spawn_begin` with no `spawn_return` identifies an incomplete launch and leaves the foreground title to the owner for a normal manual close.

- `pass` requires socket creation, successful spawn, the exact reply from the packaged helper and a normal exit reaped by the owner.
- `fail` gives the operation and numeric error. Keep partial records and stop after the first hardware run if launch fails.
- A pass qualifies the process and endpoint prerequisites for a later broker frame-page and presentation test. Access to images from other titles remains open.

Title ID `PPSA99300`, app version `01.000.032`. Hardware result **FAIL** at the process launch gate on the owner's console.

## PC checks

Source revision `2fb7b8de2ec05fc0c7cb945f32f96e08147028bb`. The 50 Python tests passed on WSL. The packaged helper source, built as a host executable, inherited the designated datagram endpoint, sent the exact acknowledgement and exited with status zero. The WSL native stage built both signed containers using the pinned SDK and CRT, rebuilt and verified the runtime digest, inspected both containers, and verified their staged checksums. The native stage uses the existing runtime and container tooling without linking RADV.

The private bundle passed archive integrity, executable-mode and version-bound installer checks. The PC ZIP in `build/v032-local/package` has SHA-256 `740a85212ccb8915079939b7924cd2b1ed8f1a7f2c4b208b5c8e05803d71f06f`. The separately retained corresponding-source archive has SHA-256 `292febdfd15284e45dc2901e10a25fa938c66569ed39b355c994ad6c7fe4441a`.

[GitHub diagnostics](https://github.com/casparev/PS5-Universal-FG/actions/runs/48167027611) passed on the same source revision. BFpilot transferred the new title and verified 28 file readbacks, including both executable modes, and six directory modes. The hardware result requires the owner's manual registration and launch. The PC collector can retrieve the diagnostic log on demand while BFpilot is available.

## PS5 result

BFpilot recovered two launches, `PPSA99300-1796765917-0.log` and `PPSA99300-1796765931-0.log`. Both contain the same 150 bytes, SHA-256 `64c689ed2d4eaa79bae42b3bb504077b6bdd58406101fb85dba28f46bd10b707`. Both reached `begin`, `socketpair` and `file_actions` with error zero, then recorded `spawn_begin`. Neither log contains `spawn_return`, a reply or a reap result.

The owner's photo shows title `PPSA99300`, thread `eboot.bin`, signal 11 (`SIGSEGV`) and an instruction-fetch page fault. Photo SHA-256 `289fddfe4a37db2507ea5fd4b5be93ef7cf2f89c7f787a6f47cf960df45510e4`. The combined evidence localizes the failure to the `posix_spawn` call interval. It does not identify the failing runtime instruction or prove a permission denial, an invalid helper container, or a child that started. Use the same-process broker entry point only for a separately scoped test of cooperating frame publication and presentation. It would leave independent process creation and commercial-title access unverified.
