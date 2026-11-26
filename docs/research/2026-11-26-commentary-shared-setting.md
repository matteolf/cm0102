# Gold 2.5 — shared commentary speed

The existing `commentary_speed` setting is now exposed under Gold Edition
Options → Game. Gold's +/- controls and the match speed popup use the same key,
with the same atomic settings writer. There is no second lock/preference to
get out of sync. The native/default choice remains available; selecting a
speed in the match replaces that choice and is visible in Gold immediately.

Original PE inspected before changing hooks:

- `0x71a3d5` writes AL to the active commentary object at +0x2db0. The following
  original instructions read that byte and synchronize the human record through
  `0x5fd100` at `0x71a41d`. The checked store now writes the shared selection
  after saving an explicit user choice, preserving every guest register.
- `0x6d8bc7` reads that byte into AL; `0x6d8bd5..0x6d8be7` multiplies the event's
  line delay by that percentage and divides by 100. A reset between renderer
  entry and this read previously escaped the entry wrapper. The checked read
  now restores and consumes the shared preference at this final consumer.
- The checked extra-pause comparison at `0x6b5686` also consumes the shared
  preference, retaining the native fast-pause treatment of speeds 10 and 20.
- Constructor/rebuild and active-object wrappers introduced previously remain.
  Returning from tactics, halftime, replacing the commentary object and starting
  another match all read the same persisted value.

Values: 10 Fastest, 20 Very Fast, 55 Fast, 90 Medium, 125 Slow, 150 Very Slow.
These are delay percentages, so a smaller number means faster commentary.

Five targeted ASan/UBSan tests: settings reader/persistence, actual runtime
consumers, native instruction translation (all 256 reset bytes for six speeds,
AL/register semantics and bidirectional menu writes), options geometry and the
release-notes screen. No full interactive Windows match is claimed.
