param(
    [Parameter(Mandatory)][string]$OutputPath,
    [ValidateRange(1, 100000)][int]$Count = 1000
)

$ErrorActionPreference = 'Stop'
$file = New-Item -ItemType File -Path $OutputPath
$settings = [System.Xml.XmlWriterSettings]::new()
$settings.Indent = $true
$writer = [System.Xml.XmlWriter]::Create($file.FullName, $settings)
try {
    $writer.WriteStartDocument()
    $writer.WriteStartElement('tmx')
    $writer.WriteAttributeString('version', '1.4')
    $writer.WriteStartElement('header')
    $writer.WriteAttributeString('creationtool', 'Felix QA')
    $writer.WriteAttributeString('creationtoolversion', '1')
    $writer.WriteAttributeString('segtype', 'sentence')
    $writer.WriteAttributeString('o-tmf', 'Felix QA')
    $writer.WriteAttributeString('adminlang', 'en')
    $writer.WriteAttributeString('srclang', 'en')
    $writer.WriteAttributeString('datatype', 'plaintext')
    $writer.WriteEndElement()
    $writer.WriteStartElement('body')
    $targetPrefix = -join ([char[]](0x8A66, 0x9A13, 0x30EC, 0x30B3, 0x30FC, 0x30C9))
    foreach ($record in 1..$Count) {
        $number = '{0:D6}' -f $record
        $writer.WriteStartElement('tu')
        foreach ($segment in @(
            @{ Language = 'en'; Text = "QA record $number" },
            @{ Language = 'ja'; Text = "$targetPrefix $number" }
        )) {
            $writer.WriteStartElement('tuv')
            $writer.WriteAttributeString('xml', 'lang', $null, $segment.Language)
            $writer.WriteElementString('seg', $segment.Text)
            $writer.WriteEndElement()
        }
        $writer.WriteEndElement()
    }
    $writer.WriteEndElement()
    $writer.WriteEndElement()
    $writer.WriteEndDocument()
} finally {
    $writer.Dispose()
}
