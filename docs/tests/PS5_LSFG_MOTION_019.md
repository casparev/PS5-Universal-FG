# Test 019 — readable LSFG motion scene

PS5-UFG LSFG Motion uses PPSA99284 and version 01.000.016.

The owner's v0.15 LIVE photograph shows the dense multicolor texture produced
by the previous input renderer. At that instant it reports 955 original and
955 generated submissions, 59.92 total submissions/s and 1.057 ms mean GPU
time. The photograph shows normal startup validation and successful
submissions. It cannot resolve individual outputs or confirm display flips.

v0.16 presents a textured moving panel against fixed reference lines.
The dense texture remains in the startup shader validation. The live test
samples RGB mean absolute error against the known midpoint on the first
pair and then every 97 pairs, comparing LSFG with the better of the two
repeated originals. The HUD shows the most recent errors on a 0–255 scale
and counts checks where LSFG tied or lost against the baseline. RESULTS
freezes the last submitted generated image.

The 1440p WSL host test used the real LSFG modules and generated ten live
outputs over two sessions with direction reversals. The mean RGB error for
each output was 0.0644–0.1886. The better repeated-original baseline was
0.3772–0.3809. Device timing and output quality remain to be checked on PS5.

## Console check

Open PS5-UFG LSFG Motion in ShadowMountPlus. Press CROSS, run the scene through
several reversals, then press CIRCLE and capture RESULTS with the MAE line
visible. The visible panel should travel horizontally over the fixed grid.
Press CROSS again and verify the submission and quality counters restart.
