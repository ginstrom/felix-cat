# Felix QA evidence and fixtures

Keep one folder per case under the run's `evidence` folder. Store a cropped PNG, a redacted log copy, and synthetic test input when available. Inspect the crop for user names, recent files and unrelated windows before sharing. Keep the user's original templates only in the session's backup ([procedure](environment.md#preference-backup-and-restore)), and any earlier logs in a private folder outside the repository and `%TEMP%`.

For a screenshot, bring the test window fully on screen, identify a crop that contains only the test surface, and run [Capture-QACrop.ps1](../scripts/Capture-QACrop.ps1) with its measured screen bounds (it creates the output folder). PowerShell screen capture availability depends on the interactive desktop session.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .claude/skills/felix-user-testing/scripts/Capture-QACrop.ps1 -OutputPath evidence/MEM-002/attempt-01.png -Left 300 -Top 200 -Width 600 -Height 420
```

To create a memory, start with an empty Felix memory. Add `The blue lantern is on.` → `La lanterne bleue est allumée.` and `Inspect the copper handle.` → `Inspectez la poignée en cuivre.`; save as a new `.ftm`. For Japanese coverage use `青いランタンを点灯してください。` → `Turn on the blue lantern.`.

For a glossary use **Felix Glossaries → Add Entry** in the standalone glossary window with `service door` → `porte de service`, then save as a new `.fgloss`. Check each run's expected menu wording against the active UI. Use separate copies for write/delete cases.

For an N-record memory, run [New-QAMemory.ps1](../scripts/New-QAMemory.ps1) with `-Count N -OutputPath <new-file.tmx>`. It generates one English/Japanese translation unit per record. Import the file through the memory dialog and verify the displayed count. For malformed-input and format checks, start from `TestData/broken.tmx` and `TestData/ExportTest1A.tmx`.

Before import, PowerShell can read the TMX with `[xml]$tmx = Get-Content -Raw -Encoding utf8 $path`. Check `$tmx.tmx.body.tu.Count` and the first and last translation units. An XML check verifies the fixture. Record Felix's import and count from the UI separately.

## Fixture shape

Generate fixtures in the shape Felix writes. Felix never writes empty nodes, so a hand-made `.ftm` with an empty `<context><![CDATA[]]></context>` raises a `data_converter.cpp` 295 assertion per record in the Debug build. [New-QAMemory.ps1](../scripts/New-QAMemory.ps1) writes TMX with non-empty `seg` text only and is safe to import. For a native `.ftm` or `.fgloss`, create the file through Felix (add records, save) or copy one Felix saved, and don't write empty CDATA or other empty fields by hand. The Glossary window doesn't accept TMX. For a large memory, import the generated TMX and save from Felix. Keep the generator scripts with the session's scratch fixtures.

## Retaking captures

If another window overlaps a capture, retake it with the test window fully visible and replace the file; don't just delete it. A result needs its evidence link. Check each crop for unrelated windows, user names and recent files before linking it.
