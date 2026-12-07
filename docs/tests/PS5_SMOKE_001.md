# PS5 smoke test 001

Result: PASS (project owner reported; console not directly accessed by developer).

- Console: PS5 Slim, firmware 13.60, Relapse.
- Client: iPhone, a-Shell, TCP ELF loader port 9021.
- Build: [Actions run 47780268600](https://github.com/casparev/PS5-Universal-FG/actions/runs/47780268600).
- Test: standalone arithmetic and loader smoke test, no game or GPU access.

## Owner-provided transcript

```text
Checksum OK
PAYLOAD INVIATA
UFG_SMOKE_OK rgba8_bytes=24883200 synthetic_ms=0.010000
No GPU or game access; LSFG and firmware compatibility unverified.

Log salvato: ufg_test01.log
```

This confirms the smoke-test execution and return of console output to the phone in the reported environment. The byte count and time are synthetic arithmetic results, not measured GPU allocation or execution time. Vulkan on PS5, game capture, presentation, LSFG and broader firmware compatibility remain unverified. Automatic activation stays disabled.

Next gate: standalone homebrew graphics capability and resource test, independent of the commercial game. Do not treat successful toolchain execution as proof of graphics access.
