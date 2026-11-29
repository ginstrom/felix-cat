# 03 - Office add-in menu labels: #41 item 1, and the final regression

Index: [index.md](index.md). Source: [release plan, section E](../../release-3.0.2-plan.md). Feature record: [../../features/3.0.2-managers-ui.md](../../features/3.0.2-managers-ui.md). Depends on: none for the edits; the final regression needs 01 and 02 done. Size: S.

## Objective
The PowerPoint (and Word) Felix menu reads `Switch Menu to Japanese`, not `Swith`; the add-in shortcut labels use one spelling, `Alt + X`. Then run the whole workstream's regression.

## Requirements (local copy)
- **#41-1 (F-PPT-001):** PowerPoint Felix menu shows `Swith Menu to Japanese`, and shortcuts written as both `ALT + C` and `Alt + L`. Expected `Switch Menu to Japanese` and one shortcut spelling. The issue says Word and Excel are right; the code says otherwise for Word (see below).
- C5 (index): caption text `Switch Menu to Japanese` with accelerator `S&witch`; shortcut labels `Alt + X`.
- Do **not** change key bindings, tooltips' meaning, or which shortcut a command uses (3.0.1 already fixed the PowerPoint Alt+C / Alt+Z labels; do not revisit them).

## Existing code (inspected at 8b33385)
- `PowerPointAssist/PowerPointAssist/Connect.cpp` (UTF-8 with BOM): `caption = L"S&with Menu to Japanese";` at ~578 and ~1719; ~1566 already reads `S&witch Menu to Japanese`. Hard-coded English shortcut captions use the upper-case form: `Translate to Fu&zzy (ALT + C)` (~421, ~1434, ~1587), `&Delete Translation (ALT + D)`, `&Next Translation (ALT + N)`, `&Previous Translation (ALT + P)`, `Entry &0 (ALT + 0)` ... `Entry &9 (ALT + 9)` in three blocks (~476-556, ~1484-1546, ~1637-1699).
- `PowerPointAssist/PowerPointAssist/AddIn.rc` (Shift-JIS, `#pragma code_page(932)`): English strings use `Alt + L`, `Alt + DARR` etc. (lines ~313-322); the Japanese strings may use `ALT`. Check with `iconv -f cp932 -t utf-8 ... | grep -n "ALT\|Alt"`.
- `WordAssist/WordAssist/AddIn.rc`: `IDS_MENU_GUI` (~449) and `IDS_CLASSIC_MENU_GUI` (~673) are `"S&with Menu to Japanese"`. Word's shortcut labels already use `Alt + X`. Check this file's encoding before editing (`file`, or the first bytes and `#pragma code_page`).
- ExcelAssist has no such string (`IDB_SWITCH_TO_TRANS` etc. say "Switch").
- Tests: `PowerPointAssist/PowerPointAssist/Connect_test.cpp`, `Test_PPT`, `Test_WordAssist` (they do not assert menu captions).

## Contracts (copied from the index)
- C5: the text `Switch Menu to Japanese` (accelerator `S&witch`), and shortcut labels written `Alt + X` (not `ALT + X`).

## Scope and implementation guidance
1. Fix the two `S&with` literals in `Connect.cpp` and the two strings in Word's `AddIn.rc` (byte-safe; keep the file's encoding and line endings; check `git diff --stat` shows only those lines).
2. List every shortcut label spelling in `Connect.cpp` and `PowerPointAssist/AddIn.rc` (English and Japanese). Normalize `ALT + X` to `Alt + X` in the English captions (and in the Japanese `.rc` strings if they use `ALT`) so that one spelling is used. Do not change the key named in any label; if a label's key looks wrong against `common/keyboard_shortcuts_ppt.cpp`, record it as a finding instead of changing it.
3. No unit tests assert these captions. Add no tests. Verify with a grep check: no `Swith` and no `ALT + ` remain in the two add-ins' sources (`grep -rIn "Swith\|ALT + " PowerPointAssist WordAssist --include=*.cpp --include=*.rc --include=*.h`).
4. Build the add-ins so the resource compiler accepts the edited `.rc` files:
   ```
   & "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" PowerPointAssist\PowerPointAssist\PowerPointAssist.vcxproj /p:Configuration=Debug /p:Platform=x64 /m /v:minimal /nologo
   & "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" WordAssist\WordAssist\WordAssist.vcxproj /p:Configuration=Debug /p:Platform=x64 /m /v:minimal /nologo
   ```
   Then build and run `Test_PPT\Test_PPT.vcxproj` and `Test_WordAssist\Test_WordAssist\Test_WordAssist.vcxproj` the same way (Debug|x64; executables under `Test_PPT\x64\Debug\` and `Test_WordAssist\Test_WordAssist\x64\Debug\`, run with `--report_level=short`). Record counts in `log.md`; there is no baseline in this plan, so measure them **before** the edit and compare after. The post-build step runs the tests with `--result_code=no`: read the output.
5. **Final regression for the workstream** (after 01 and 02 are done): build `Felix\Felix.vcxproj` `Testing|Win32`; rebuild both language DLLs and copy to `Felix\Testing\lang\`; run `tools\run-test-suites.ps1` (all suites); compare with the baseline in `log.md`; list the final counts and any suite that differs. Check `git status` is clean after the last commit and `git diff --stat main...HEAD` touches only the files this plan names.

Exclusions: key bindings; the Japanese review-mode captions and other mislabelled PowerPoint items listed in the 3.0.1 design (not part of #41); Excel; manual text.

## Verification
- Greps in item 3 return nothing; both add-ins build Debug|x64; Test_PPT and Test_WordAssist pass with the same counts as before the edit.
- `git diff --text` of the two `.rc` files shows only the intended lines.
- Final regression results recorded in `log.md` (item 5).
- Deferred to QA: open PowerPoint and Word with the add-ins registered; the Felix menu shows `Switch Menu to Japanese` and `Alt + X` labels (English UI, and the Japanese switch still works).

## Completion criteria
- [ ] "Swith" gone from PowerPoint and Word sources; shortcut spelling consistent; no key changed.
- [ ] Add-ins and their test programs build and pass (counts recorded before and after).
- [ ] Final regression recorded in `log.md`; working tree clean.
- [ ] One commit for the edits; index rows updated for 03 (and the workstream's overall status).

## Execution record

- Commit 02b9143. Edited `S&with` to `S&witch` (PowerPoint Connect.cpp x2, Word AddIn.rc x2); `ALT + ` to `Alt + ` in PowerPoint Connect.cpp, PowerPoint AddIn.rc (including one `( ALT + L)` extra space) and Word KeyboardListener.h comments. Byte-exact via LC_ALL=C sed; CRLF counts unchanged; no key changed. Grep check clean. Results are in log.md. Deferred to QA: menu check in real Office.
