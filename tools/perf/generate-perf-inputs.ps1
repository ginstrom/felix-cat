param([Parameter(Mandatory=$true)][string]$OutDir,
      [int[]]$MemorySizes = @(100, 1000, 10000),
      [int[]]$GlossarySizes = @(500, 10000))

# Generates the synthetic inputs from issue #28:
#   mem_<N>.ftm   - Felix memories (UTF-8 XML) with N unique, near-identical records
#                   ("item 00001 sample text" -> "translation 00001 sample text")
#   gloss_<N>.txt - tab-separated glossaries (term <TAB> translation), UTF-8 with BOM
#
#   powershell -ExecutionPolicy Bypass -File tools\perf\generate-perf-inputs.ps1 -OutDir C:\temp\felix-perf

$OutDir = [IO.Path]::GetFullPath($OutDir)
New-Item -ItemType Directory -Force $OutDir | Out-Null
$utf8 = New-Object System.Text.UTF8Encoding($true)

foreach ($n in $MemorySizes) {
    $sb = New-Object System.Text.StringBuilder
    [void]$sb.Append("<?xml version=`"1.0`" encoding=`"UTF-8`"?>`n<!DOCTYPE memory >`n<!-- Created by Felix v 3.0 -->`n<memory>`n<head>`n")
    [void]$sb.Append("<creator>perf</creator>`n<created_on>2026/11/01 12:00:00</created_on>`n<creation_tool>Felix</creation_tool>`n")
    [void]$sb.Append("<creation_tool_version>3.0</creation_tool_version>`n<num_records>$n</num_records>`n<locked>false</locked>`n<is_memory>true</is_memory>`n</head>`n<records>`n")
    for ($i = 1; $i -le $n; $i++) {
        $k = $i.ToString('00000')
        [void]$sb.Append("<record><source><![CDATA[item $k sample text]]></source>`n")
        [void]$sb.Append("<trans><![CDATA[translation $k sample text]]></trans>`n")
        [void]$sb.Append("<date_created>2026/11/01 12:00:00</date_created>`n<last_modified>2026/11/01 12:00:00</last_modified>`n")
        [void]$sb.Append("<reliability>0</reliability>`n<validated>false</validated>`n<ref_count>0</ref_count>`n")
        [void]$sb.Append("<creator>perf</creator>`n<modified_by>perf</modified_by>`n<id>$i</id>`n</record>`n")
    }
    [void]$sb.Append("</records>`n</memory>`n")
    [IO.File]::WriteAllText((Join-Path $OutDir "mem_$n.ftm"), $sb.ToString(), $utf8)
}

foreach ($n in $GlossarySizes) {
    $sb = New-Object System.Text.StringBuilder
    for ($i = 1; $i -le $n; $i++) {
        $k = $i.ToString('00000')
        [void]$sb.Append("term $k sample`ttranslation $k sample`r`n")
    }
    [IO.File]::WriteAllText((Join-Path $OutDir "gloss_$n.txt"), $sb.ToString(), $utf8)
}

Get-ChildItem $OutDir | Select-Object Name, Length
