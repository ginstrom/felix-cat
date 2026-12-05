# Lists every file under the Memory Serves data folders with size and SHA-256,
# appending to \\VBOXSVR\results\review\inventory.txt under a label.
#   powershell -ExecutionPolicy Bypass -File \\VBOXSVR\share\ms13\ms13-inventory.ps1 -Label before-upgrade
param([Parameter(Mandatory)][string]$Label)
$out = '\\VBOXSVR\results\review'
New-Item -ItemType Directory -Force $out | Out-Null
$f = Join-Path $out 'inventory.txt'
"=== $Label  $(Get-Date -Format s)" | Out-File $f -Append -Encoding utf8
foreach ($root in @("$env:ProgramData\MemoryServes", "$env:ProgramData\Memory Serves 3", "$env:LOCALAPPDATA\Memory Serves 3", "$env:LOCALAPPDATA\MemoryServes", "${env:ProgramFiles(x86)}\MemoryServes", "$env:ProgramFiles\MemoryServes")) {
    "-- $root" | Out-File $f -Append -Encoding utf8
    if (-not (Test-Path $root)) { '   (absent)' | Out-File $f -Append -Encoding utf8; continue }
    Get-ChildItem $root -Recurse -File -ErrorAction SilentlyContinue |
        # bundle files are listed without a hash; files in use (the database) are read with sharing
        ForEach-Object {
            $h = '(bundle)'
            if ($_.FullName -notlike '*\_internal\*') {
                try {
                    $fs = [IO.File]::Open($_.FullName, 'Open', 'Read', 'ReadWrite')
                    $h = ([BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash($fs)) -replace '-', '')
                    $fs.Dispose()
                } catch { $h = '(unreadable)' }
            }
            '{0,10}  {1}  {2}' -f $_.Length, $h, $_.FullName.Substring($root.Length)
        } | Out-File $f -Append -Encoding utf8
}
"-- uninstall entries named Memory Serves" | Out-File $f -Append -Encoding utf8
foreach ($k in 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall', 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall') {
    Get-ChildItem $k -ErrorAction SilentlyContinue | ForEach-Object {
        $p = Get-ItemProperty $_.PSPath
        if ($p.DisplayName -like 'Memory Serves*') {
            ('{0}  {1} {2}  {3}' -f $k.Replace('HKLM:\SOFTWARE\',''), $_.PSChildName, $p.DisplayVersion, $p.InstallLocation) | Out-File $f -Append -Encoding utf8
        }
    }
}
"wrote $f"
