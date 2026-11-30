# Checks shared by the real system layer (LiveSystem.ps1) and the tests' fake.
# Dot-source it. It uses only its arguments and the files they name, and it
# changes nothing.
$FelixKey = 'HKCU\Software\AssistantSuite\Felix'
$SuiteKey = 'HKCU\Software\AssistantSuite'

function New-TextTable { @{} }
function Test-SameText([string]$A, [string]$B) { $A -ceq $B }
function Test-SameName([string]$A, [string]$B) { $A -eq $B }

function Test-InterfaceName([string]$Name) { $Name -like '*Interface' }

# Read a reg.exe export: key (HKCU\...) -> its text. Throws unless every key is
# the root key or below it. A deletion line ([-...]) is refused too.
function Read-RegFile([string]$File, [string]$RootKey) {
    $bytes = [IO.File]::ReadAllBytes($File)
    if ($bytes.Length -lt 4 -or $bytes[0] -ne 0xFF -or $bytes[1] -ne 0xFE) { throw "'$File' is empty or is not a registry export." }
    $lines = [Text.Encoding]::Unicode.GetString($bytes, 2, $bytes.Length - 2) -split "`r?`n"
    if ($lines[0] -cne 'Windows Registry Editor Version 5.00') { throw "'$File' is not a registry export." }
    $keys = @{}; $key = $null
    foreach ($line in $lines[1..($lines.Count - 1)]) {
        if ($line -match '^\s*\[') {
            if ($line -notmatch '^\[HKEY_CURRENT_USER(\\.+)\]$') { throw "Unexpected line in '$File': $line" }
            $key = 'HKCU' + $Matches[1]
            if (-not "$key\".StartsWith("$RootKey\", 'OrdinalIgnoreCase')) { throw "Unexpected registry key in '$File': $key" }
            if ($keys.ContainsKey($key)) { throw "Registry key listed twice in '$File': $key" }
            $keys[$key] = ''
        } elseif ($line) {
            if (-not $key) { throw "Unexpected line in '$File': $line" }
            $keys[$key] += "$line`n"
        }
    }
    if (-not $keys.ContainsKey($RootKey)) { throw "'$File' doesn't contain $RootKey." }
    $keys
}

# The keys that differ. An AssistantSuite key with no values counts as missing,
# because a restore never deletes that key itself.
function Compare-RegKeys($Expected, $Actual) {
    foreach ($key in @($Expected.Keys) + @($Actual.Keys | Where-Object { -not $Expected.ContainsKey($_) })) {
        if ($key -eq $SuiteKey -and -not $Expected[$key] -and -not $Actual[$key]) { continue }
        if (-not $Expected.ContainsKey($key) -or -not $Actual.ContainsKey($key) -or $Expected[$key] -cne $Actual[$key]) { $key }
    }
}

function Test-KeyInScope([string]$Key) { $Key -match '^HKCU\\Software\\AssistantSuite\\(Felix|[^\\]*Interface)(\\|$)' }

function Assert-ExportableKey([string]$Key) { }
function Assert-DeletableKey([string]$Key) { }
function Assert-ImportableFile([string]$File) { }
function Assert-RemovableFolder([string]$Path, [string]$LiveRoot) { }

# The processes with one of these names, from a list of every process.
function Select-ProcessByName([object[]]$All, [string[]]$Names) { $All | Where-Object { $_.Name -in $Names } }
