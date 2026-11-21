# Gold 2.14: 5 January crash investigation

The user log ends at 5 January 2001 morning, after original contract processing
and fifteen twelfth-birthday activations:

`FATAL: jump table at 0x54acca: target 0x13b is not in the table`

This is an explicit runtime exit (70), followed by normal logger cleanup. It is
not evidence of a Windows access violation or proof that the save is corrupt.
The user confirms that game/cm0102.exe was installed by Gold and has not been
modified externally.

The actual 3.9.68 instructions were read at 0x54ac40..0x54ad50. In the date
formatter containing 0x54acca, 0x54acc1 compares the weekday index with 6;
0x54acc4 branches out on an unsigned out-of-range index; 0x54acca dispatches
through [eax*4+0x54adf4]. The seven original targets are:

54ace8, 54acff, 54ad13, 54ad27, 54ad3b, 54ad4f, 54acd1.

0x13b is not a valid target. Possible causes still to distinguish are a changed
base image and an in-memory overwrite of its read-only dispatch data. The local
original and the extracted full-installation base both have SHA-256
0c78e7da6d0bcb4603fa179449bbe6d1b6b5e1c627a22c445d14d489bd9bff86,
and their seven entries match. This does not assert a hash for the user's file.

RECOMP_WATCH_DATE_DISPATCH captures the loaded entries and checks them around
runtime-dispatched native calls. It stops with the changed slot and callback;
it never replaces a target or silently repairs a damaged table. The older
private save copy loaded successfully with this watch enabled and no changed
entries. Its world date is October 2001, so this does not reproduce the new
January game. No personal save/log is committed.

Fatal diagnostics now retain their complete reason for the GUI cleanup hook.
Interactive launches show an error dialog instead of disappearing silently;
RECOMP_NO_BOX keeps unattended checks headless. The existing fatal regression
check verifies the formatted reason reaches the callback and persistent log,
with exit code 70 retained.

The underlying January crash is NOT fixed or reproduced yet. Obtain the new
career's save immediately before 5 January, work on a copy, and watch the first
write. Do not suppress the invalid jump or label this an intake fix merely
because birthday activations precede it.
