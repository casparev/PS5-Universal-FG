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
