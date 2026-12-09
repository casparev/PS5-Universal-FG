# Native capture client lifecycle

Test title `PPSA99302`, v0.34. An owner-controlled, non-graphical process
writes a monotonic timestamp every two seconds for up to 90 samples. It
does not launch a title, open VideoOut, connect to a network service, or
read another title. The PC reads the log with the existing BFpilot collector.

Manually launch the probe, wait for a baseline of at least three log
samples, then manually switch to another title and leave it in front
for at least 20 seconds. Record the switch interval by observing the
other title visibly running. Manually return to the probe if available.
Continued log writes during that interval qualify process scheduling only.
A gap followed by resumption indicates the probe did not keep logging.
If the log ends, use the console's normal app status to distinguish closure
from an unobserved interruption. Exclude runs lacking a foreground baseline.
Close from the PS menu. Native network and decoded-frame access remain
separate gates. No hardware evidence yet.

## Build and transfer

Source `25d7dae` passed the 55 Python tests and six CTest checks. WSL
produced the native executable and both private archives using the pinned
SDK and runtime. App ZIP SHA-256
`03581bb542eaba232aae4d564aa5a7579ff264464a93c27499a8d33b5e66ead3`.
BFpilot verified the readback and modes for all 26 files and six directories
under the new title. The app ZIP and corresponding source are on the PC in
`build/v034-local/package`. Hardware launch and switch interval are pending.

## First console log

BFpilot retrieved `PPSA99302-1796805375-0.log`. Its first observed stable
snapshot had six samples over 10.007 seconds, followed by no additional
writes on successive polls. Snapshot SHA-256
`c7db6339b063e33bb2c039e8b800aa310f522dfc018992583dab01bedf42a195`.
This verifies the logging baseline. The switch interval and whether the
same process resumed remain to be correlated with the manual test.

## Owner-confirmed switch

The owner confirmed that another title was opened after the initial
baseline and that returning to the probe started it from zero. BFpilot
retrieved a second log, `PPSA99302-1796805451-0.log`, beginning at sample
zero. The owner also confirmed that starting the probe after the game
closed the game. This launch route did not support a persistent reader
alongside the game. The two logs alone do not identify the system's
process termination event. An ELF filename alone does not establish a
background lifecycle. The execution context and documented launch model
determine whether such a process can coexist.
