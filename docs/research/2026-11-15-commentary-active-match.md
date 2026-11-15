# Keep commentary speed on the active match

Follow-up to preview 4: the user still saw speed resets on match start and after returning from tactics. Saving a preference and overriding only the zero-argument getter did not cover the active commentary object's lifetime or native preparation's explicit-human reads.

Original executable inspected with objdump before changing the implementation:

- Getter 0x5fcff0 accepts either a human pointer or zero. Zero resolves the current channel's human through `[0xb77c7a]` / `[0xb74c26+slot*0x300]`. Native match preparation calls this getter with an explicit pointer (0x6b459f..0x6b46b1, previously inventoried), whereas the match view reads it with zero at 0x719c49. The wrapper now applies the preference to both forms for the current local human; explicitly different humans retain the native result.
- Commentary constructor 0x6d5bf0 stores the default 125 at 0x6d5c21. The view builder stores the getter result into its current commentary object at 0x719c4e. Both checked stores now resolve the persistent preference, leaving all guest registers unchanged.
- Step 0x6b55c0 takes a human game record as its first argument. At 0x6b55f5 it reads that record's context at +0x57, and at 0x6b5669 reads the current commentary object at context+0x8f7a. The wrapper now resolves that chain for each invocation instead of using a cached object from the last view build. A zero argument remains the original background-match path.
- Line renderer 0x6d7b00 takes the actual commentary object in ECX (0x6d7b14 copies it to ESI). Delay reads that object's speed at 0x6d8bc7. The wrapper restores the chosen speed on that object before rendering, including standalone/nested line calls.
- The extra-pause test at 0x6b5686 compares speed with 20; JNE at 0x6b568d selects the slower pause. A checked translation now treats 10 as 20 for this comparison only. This replaces the old wrappers' temporary 10→20→10 field mutations and removes the cached-object/in-step state. The actual stored speed stays 10 throughout Fastest rendering.

Only an explicit speed menu selection (existing checked store at 0x71a3d5) updates the preference. Automatic setup, new objects and repeated native defaults cannot change it. The new diagnostic messages record a changed selection and when an active object needed its speed restored. With `commentary_speed=native`, original defaults remain in effect.

Validation:

- The real wrappers and settings module are tested with original-function doubles across all six speeds. Tests replace/reset the current commentary object for match start, tactics return, halftime and next match, exercise nested and standalone rendering, and ensure the stale object is untouched. Explicit current-human reads return the preference; different-human reads retain their own value. The zero-argument background path and native-default mode remain available.
- `tests/match/test_commentary_hooks.py` translates the four actual instructions at 0x6d5c21, 0x719c4e, 0x6b5686 and 0x71a3d5 using the real FunctionWriter, then links those fragments with the real runtime/preferences test. It checks all 256 input bytes for the extra-pause comparison, preserves registers/memory, and verifies construction, rebuilding and explicit selection for each speed. Both regression runs pass under AddressSanitizer and UBSan.
- A full interactive Windows match is not replayed in this environment. The tests cover the missing consumer paths rather than only persistence of the settings getter.
