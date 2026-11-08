# Read-ahead for database loading

The Windows file layer previously forwarded each physical ReadFile request directly to host_read. Even when the game's CRT reads small blocks repeatedly, each request therefore crosses into the host file API.

Read-only .dat and .lng disk handles now have lazy, bounded 64 KiB read-ahead. Small requests consume the existing buffer before reading another block. Large requests use the direct path, and allocation failure falls back to it. Writable handles, saves and virtual database overlays keep their prior paths. Each open handle owns its buffer; close frees it, and reopening sees current file content rather than a persistent snapshot.

SetFilePointer subtracts the unread bytes for relative seeks, because the host descriptor has advanced beyond the logical Windows cursor. Successful seeks invalidate the buffered span. Failed seeks preserve it, including moves beyond the 32-bit file limit; the host descriptor is restored in that case. Extreme negative relative offsets are checked before subtraction.

Validation extends tests/intake/test_memory_files.c against the real files.c and POSIX host layer: sequential and partial reads, EOF and beyond EOF, absolute/relative/end seeks, a failed negative seek followed by a read, independent handles, mixed buffered/bulk reads, close/reopen after disk modification, and existing virtual overlay lifecycle tests. The test passes with AddressSanitizer and UndefinedBehaviorSanitizer (leak detection disabled for unrelated legacy fixture handles).

A focused host_read counter uses the linker --wrap=host_read switch and TEST_COUNT_READS. For 50 sequential 4 KiB requests over 196,611 bytes, the buffered .dat path makes 6 host reads versus 51 for the otherwise identical unbuffered .txt path, including EOF probes. This demonstrates fewer host calls, not a measured full-game Windows loading-time improvement. Full-database Windows timing remains to be checked on the user's installation.
