# Test 015 — native shader validation

Development candidate PPSA99281, version 01.000.013. Hardware result pending.
The native app runs the five 16×16 fixtures once before the continuous 1440p benchmark.
The Vulkan 1.2 fixtures require both a 1.2 loader and physical device. R8 requires
extended storage formats. The FP16 case requires shaderFloat16. Unsupported cases
show N/A. SETUP means validation failed before readback, MISMATCH means readback
completed with incorrect values, and PASS means every expected value matched.
A failed GPU wait stops the title for manual close. LSFG remains OFF.

## Verifica sulla console

Dopo la verifica della build, avvia manualmente il titolo di test. Fotografa READY
con tutti e cinque gli esiti visibili. Premi CROCE per avviare la misura, CERCHIO
per fermarla e fotografa RESULTS. Premi di nuovo CROCE e verifica che i contatori
ripartano. Chiudi dal menu PS. Riporta eventuali N/A, errori o notifiche con il
nome del caso. Le frequenze mostrate contano le presentazioni inviate.
