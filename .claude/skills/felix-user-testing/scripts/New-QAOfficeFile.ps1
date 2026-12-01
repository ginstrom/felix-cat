<#
.SYNOPSIS
  Write a synthetic .docx or .xlsx fixture without starting Office.
.DESCRIPTION
  Builds the minimal Open XML package with System.IO.Compression, so no Office
  process (and no Felix add-in) starts. The type follows the -Path extension.

  .docx: one paragraph per line. Inline markup: [b]..[/b], [i]..[/i], [u]..[/u],
  [br] for a hard line break; a real tab character becomes a Word tab.
  .xlsx: one row per line, cells separated by tabs (an empty field leaves the
  cell empty). A line '#sheet <name>' starts a new sheet. Numeric fields are
  written as numbers, everything else as inline strings.

  Give lines with -Lines when calling in-process (& .\New-QAOfficeFile.ps1),
  or with -LinesFile (UTF-8, one line per paragraph or row) from
  powershell -File, which can't pass a string array. Open the result with
  WINWORD.EXE "<path>" or EXCEL.EXE "<path>", never Start-Process <file>.
  For .pptx use New-QAPptDeck.ps1 (it drives PowerPoint by COM).
.EXAMPLE
  & .\New-QAOfficeFile.ps1 -Path $fx\w5.docx -Lines @('  Open the [b]blue[/b] door.', "Close it.`tNow.[br]Next line?")
  & .\New-QAOfficeFile.ps1 -Path $fx\x8.xlsx -Lines @('#sheet Terms', "`tsource`ttarget`tcontext", "x`tmotor`tmoteur`tctx")
#>
param(
    [Parameter(Mandatory)][string]$Path,
    [string[]]$Lines,
    [string]$LinesFile
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
. "$PSScriptRoot\lib\QACommon.ps1"
if ($LinesFile) { $Lines = Get-Content -Encoding utf8 -LiteralPath $LinesFile }
if (-not $Lines) { throw 'Give -Lines or -LinesFile.' }
$Path = Resolve-QAPath $Path
if (Test-Path -LiteralPath $Path) { throw "$Path exists; use a new name (keep an untouched copy of every fixture)." }
function ConvertTo-QAXml([string]$s) { [Security.SecurityElement]::Escape($s) }
$rels = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="{0}"/></Relationships>'

$parts = [ordered]@{}
switch ([IO.Path]::GetExtension($Path).ToLowerInvariant()) {
    '.docx' {
        $parts['[Content_Types].xml'] = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Override PartName="/word/document.xml" ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/></Types>'
        $parts['_rels/.rels'] = $rels -f 'word/document.xml'
        $body = foreach ($line in $Lines) {
            $b = $false; $i = $false; $u = $false; $runs = ''
            foreach ($tok in [regex]::Split($line, '(\[/?[biu]\]|\[br\]|\t)')) {
                switch -CaseSensitive ($tok) {
                    '' { }
                    '[b]' { $b = $true } '[/b]' { $b = $false }
                    '[i]' { $i = $true } '[/i]' { $i = $false }
                    '[u]' { $u = $true } '[/u]' { $u = $false }
                    '[br]' { $runs += '<w:r><w:br/></w:r>' }
                    "`t" { $runs += '<w:r><w:tab/></w:r>' }
                    default {
                        $rpr = ($(if ($b) { '<w:b/>' }) + $(if ($i) { '<w:i/>' }) + $(if ($u) { '<w:u w:val="single"/>' }))
                        if ($rpr) { $rpr = "<w:rPr>$rpr</w:rPr>" }
                        $runs += "<w:r>$rpr<w:t xml:space=`"preserve`">$(ConvertTo-QAXml $tok)</w:t></w:r>"
                    }
                }
            }
            "<w:p>$runs</w:p>"
        }
        $parts['word/document.xml'] = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?><w:document xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main"><w:body>' + ($body -join '') + '</w:body></w:document>'
    }
    '.xlsx' {
        $sheets = [ordered]@{}; $cur = 'Sheet1'
        foreach ($line in $Lines) {
            if ($line -match '^#sheet\s+(.+)$') { $cur = $Matches[1].Trim(); $sheets[$cur] = @(); continue }
            if (-not $sheets.Contains($cur)) { $sheets[$cur] = @() }
            $sheets[$cur] += , $line
        }
        $ct = ''; $wb = ''; $wbr = ''; $n = 0
        foreach ($name in $sheets.get_Keys()) {
            $n++; $rowsXml = ''; $r = 0
            foreach ($row in $sheets[$name]) {
                $r++; $c = 0; $cells = ''
                foreach ($v in ($row -split "`t")) {
                    $c++
                    if ($v -eq '') { continue }
                    $col = ''; $k = $c; while ($k -gt 0) { $m = ($k - 1) % 26; $col = [char](65 + $m) + $col; $k = [int][Math]::Floor(($k - 1) / 26) }
                    if ($v -match '^-?\d+(\.\d+)?$') { $cells += "<c r=`"$col$r`"><v>$v</v></c>" }
                    else { $cells += "<c r=`"$col$r`" t=`"inlineStr`"><is><t xml:space=`"preserve`">$(ConvertTo-QAXml $v)</t></is></c>" }
                }
                $rowsXml += "<row r=`"$r`">$cells</row>"
            }
            $parts["xl/worksheets/sheet$n.xml"] = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?><worksheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main"><sheetData>' + $rowsXml + '</sheetData></worksheet>'
            $ct += "<Override PartName=`"/xl/worksheets/sheet$n.xml`" ContentType=`"application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml`"/>"
            $wb += "<sheet name=`"$(ConvertTo-QAXml $name)`" sheetId=`"$n`" r:id=`"rId$n`"/>"
            $wbr += "<Relationship Id=`"rId$n`" Type=`"http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet`" Target=`"worksheets/sheet$n.xml`"/>"
        }
        $parts['[Content_Types].xml'] = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Override PartName="/xl/workbook.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml"/>' + $ct + '</Types>'
        $parts['_rels/.rels'] = $rels -f 'xl/workbook.xml'
        $parts['xl/workbook.xml'] = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?><workbook xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main" xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships"><sheets>' + $wb + '</sheets></workbook>'
        $parts['xl/_rels/workbook.xml.rels'] = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">' + $wbr + '</Relationships>'
    }
    default { throw 'Path must end in .docx or .xlsx.' }
}

$zip = [IO.Compression.ZipFile]::Open($Path, 'Create')
try {
    foreach ($name in $parts.Keys) {
        $w = New-Object IO.StreamWriter(($zip.CreateEntry($name)).Open(), (New-Object Text.UTF8Encoding($false)))
        try { $w.Write($parts[$name]) } finally { $w.Dispose() }
    }
} finally { $zip.Dispose() }
"Wrote $Path ($($Lines.Count) lines)"
