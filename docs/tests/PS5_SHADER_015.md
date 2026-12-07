# Test 015 — native shader validation

PPSA99281, version 01.000.013. All five shader fixtures passed on the owner's PS5.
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
the new title, all nine directories read back as 0755.

## Owner hardware result, 2026-12-07

The owner's photograph of the v0.13 RESULTS screen shows PASS for RGBA8, R8,
RGBA16F, R32F and FP16. Each startup fixture completed GPU execution and its
readback matched the expected values. The resource preflight also shows OK,
with a peak single allocation of 28.75 MiB reported freed.

The separate synthetic benchmark shows 2560×1440 source, generated and swap
images. It submitted 1,252 original and 1,252 generated frames, 2,504 total,
at 29.99 + 29.99 = 59.98 submissions/s. Average submission interval was
16.672 ms in the selected 59.940 Hz mode. GPU dispatch time was 0.243 ms
latest, 0.244 ms mean, 0.248 ms rolling p95 (120 samples) and 0.256 ms
maximum. Both threshold counters (16.67 and 33.33 ms) and the pixel error
count were zero. LSFG was OFF. Scanout FPS, displayed FPS and HDMI were N/A.
The photo confirms the stopped results screen. Counter reset on a second
CROSS press remains unverified.

## Verifica sulla console

Dopo la verifica della build, avvia manualmente il titolo di test. Fotografa READY
con tutti e cinque gli esiti visibili. Premi CROCE per avviare la misura, CERCHIO
per fermarla e fotografa RESULTS. Premi di nuovo CROCE e verifica che i contatori
ripartano. Chiudi dal menu PS. Riporta eventuali N/A, errori o notifiche con il
nome del caso. Le frequenze mostrate contano le presentazioni inviate.
