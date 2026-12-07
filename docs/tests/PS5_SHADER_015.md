# Test 015 — native shader validation

Development candidate PPSA99281, version 01.000.013. Hardware result pending.
The native app runs the five 16×16 fixtures once before the continuous 1440p benchmark.
The Vulkan 1.2 fixtures require both a 1.2 loader and physical device. R8 requires
extended storage formats. The FP16 case requires shaderFloat16. Unsupported cases
show N/A. SETUP means validation failed before readback, MISMATCH means readback
completed with incorrect values, and PASS means every expected value matched.
A failed GPU wait stops the title for manual close. LSFG remains OFF.

## Private build and transfer, 2026-12-07

The private RADV workflow [47854027207](https://github.com/casparev/PS5-Universal-FG/actions/runs/47854027207)
completed successfully on commit `ff5b3bf`. The owner artifact ID is
`16075223826`, SHA-256 `2a33df42f097a64c879f9e1231720357bd27b117269d31f3648abea41f9e2d26`.
The locally verified app ZIP SHA-256 is `a6a8e32df96e0724aa97f95c7ea5bf98879e02c367223e4eab0396a4075cfcc9`.
BFpilot readback matched the ZIP for all 30 files in the new title directory.
A subsequent stat check found directory modes of 0777. After normalizing modes on
the new title, all nine directories read back as 0755. Shell registration, shader
execution, controller restart and display behavior still await owner evidence.

## Verifica sulla console

Dopo la verifica della build, avvia manualmente il titolo di test. Fotografa READY
con tutti e cinque gli esiti visibili. Premi CROCE per avviare la misura, CERCHIO
per fermarla e fotografa RESULTS. Premi di nuovo CROCE e verifica che i contatori
ripartano. Chiudi dal menu PS. Riporta eventuali N/A, errori o notifiche con il
nome del caso. Le frequenze mostrate contano le presentazioni inviate.
