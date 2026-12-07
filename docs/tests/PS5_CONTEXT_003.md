# PS5 context test 003 — v0.5

The owner-reported test 002 completed but the direct-memory address-space query returned zero. No allocation was attempted. This does not establish available VRAM or the cause of the zero result.

The new standalone UniversalContextProbe.elf queries hw.pagesize, hw.physmem, hw.usermem and repeats the direct capacity query twice, with errno recorded. No allocation, mapping, GPU submission, game access or configuration changes are attempted. These sysctl values may be missing, limited or unrelated to the usable graphics budget; errno may not reflect an SCE API error.

Expected UFG_CONTEXT_DONE means the diagnostic finished, not that GPU access succeeded. UFG_NOTIFY_RC=0x00000000 means the notification API reported success; actual TV display must be confirmed by the owner. Native notification is best effort. Test manually with games closed, no autoload. If a timeout occurs, do not automatically retry.

Build: https://github.com/casparev/PS5-Universal-FG/actions/runs/47788510221
Artifact: ps5-context-probe-untested. Console result pending.

The no-game-patch constraint remains unchanged; do not override resource restrictions based on the observed zero capacity. A controlled homebrew graphics renderer remains the next architectural prerequisite, independent of commercial-game access. God of War Ragnarok PPSA08330 6.006.00 remains unverified.
