Console loading diagnostics

Every runtime stderr line has a local wall-clock timestamp with milliseconds and monotonic elapsed seconds from the first diagnostic line. Multiline messages get a prefix on each line; fragmented messages retain a single prefix. Ordinary file/stdout writes keep their original contents. Output is flushed immediately. The logger is enabled only on the game target, so existing standalone test harnesses do not gain new link dependencies.

The existing progress-box hook 0x5e76f0 (display.c) now logs by default. Every changed label produces BEGIN, then END with section duration on the next label or completion. Same-label updates produce at most one heartbeat per second, plus completion. Repeated step-zero repaints do not reset the timer. RECOMP_PROGRESS_LOG=off (or 0) disables UI progress logging for comparisons. This observes the game's progress callbacks, not every individual CPU instruction or file byte.

COMPLETE NEW GAME measures the entire create_game wrapper, including historical intake and youth synchronization after original initialization. Existing detailed phases remain nested. Startup phase/history durations now use the same monotonic host clock as total elapsed time; wall-clock adjustments do not alter durations. Progress UI durations use SDL's monotonic clock.

Native tests cover prefixing, fragmented/multiline/long messages, ordinary file writes, monotonic clock ordering, phase transitions, repaint timer stability, heartbeat limiting and final section closure. Full interactive Windows behavior still needs a complete installed game.
