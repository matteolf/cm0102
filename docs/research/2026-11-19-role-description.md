# Gold 2.12: preserve native role descriptions after exclusions

Regression: the 2.10 custom string enumerated every familiarity >=10 as MS/MC/
MD/AS/AC/AD. This replaced the original full, localized profile text and exposed
roles the native description groups or omits. On the supplied career's Robben,
M, AM and F are all 20, but the native getter displays AM/F, not M/AM/F.

Read with Capstone from SHA-validated 3.9.68:
- 0x53ef62 sets the initial display threshold to 15; empty descriptions fall
  towards 10 (0x53f7aa onward).
- 0x53f2cd..0x53f5a1 selects the midfield family: DM first; otherwise AM when
  M and AM qualify; otherwise M. This is display grouping, not loss of M ability.
- 0x53efaa..0x53efeb uses mode 1 for abbreviated names. Subsequent branches
  handle full forms. 0x89d01f..0x89d031 demonstrates the unchanged four-argument
  cdecl getter: data, buffer, size, mode. The profile chooses its own full mode.

Edited descriptions now use the original native formatter on a scratch copy
of the player data. Preserve the caller's mode and native language strings.
Group surviving roles with equal allowed lanes, retain the native midfield
family rule, and let the original getter produce role names and side grammar.
The scratch AM projection carries M as a native naming dependency, not as an
extra displayed/added role. No raw player field, attribute, exclusion or saved
assignment is rewritten. Keep the original CPU/return; no-entry calls delegate
unchanged. Separate descriptions only when roles have different allowed sides.
A precise exclusion inside the central trio gets a readable central-lane note.
Wingback is not invented as a standalone native profile label.

Two targeted ASan/UBSan tests: role_editor and updates_screen. The role test
covers Robben's natural M/AM/F grouping, Italian/English strings, preserving
short mode, output bounds and unchanged native bytes, plus earlier exclusion,
restore, identity and save-tail checks. Native runtime smoke on Robben:
original short AM/F RLC -> edited short AM LC / F RLC; the actual profile
shows full Attacking Midfielder (Left/Centre) / Forward (Right/Left/Centre).
No M appears. Test career/screenshots remain private and are not distributed.
