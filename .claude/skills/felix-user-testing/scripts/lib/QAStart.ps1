# Start one known Felix build for a QA run. Dot-source QACommon.ps1,
# SafetyChecks.ps1 and then this file; it does nothing by itself.
function Start-QAFelixBuild {
    param([Parameter(Mandatory)]$System, [Parameter(Mandatory)][string]$Exe,
        [Parameter(Mandatory)][ValidatePattern('\A[0-9A-Fa-f]{64}\z')][string]$ExpectHash,
        [string]$File, [switch]$AllowOffice,
        [Parameter(Mandatory)][ValidateRange(1, 600)][int]$TimeoutSec)
    $ErrorActionPreference = 'Stop'
    if (-not (Test-FullPath $Exe) -or -not (Test-SameName ([IO.Path]::GetFileName($Exe)) 'Felix.exe') -or -not [IO.File]::Exists($Exe)) {
        throw "-Exe must be the full path to Felix.exe, and the file must exist: '$Exe'."
    }
    if ($File) {
        $File = Resolve-QAPath $File
        if (-not [IO.File]::Exists($File)) { throw "'$File' doesn't exist." }
    }
    # Every Felix shares the same prefs, templates and log, and an add-in
    # connects to whichever Felix is registered, so start from none.
    $felix = @($System.ListProcesses(@('felix')))
    if ($felix) { throw "Felix is already running ($(($felix | ForEach-Object { "$($_.Id) $($_.Path)".Trim() }) -join '; ')). Close it, or ask the user if it isn't yours." }
    if (-not $AllowOffice) {
        $office = @($System.ListProcesses(@('winword', 'excel', 'powerpnt')))
        if ($office) { throw "An Office host is running ($(($office | ForEach-Object { "$($_.Name) $($_.Id)" }) -join '; ')): its add-in may start or attach to another Felix. Give -AllowOffice if that's intended." }
    }
    $hash = (Get-FileHash -LiteralPath $Exe -Algorithm SHA256).Hash
    if ($hash -ne $ExpectHash.ToUpperInvariant()) { throw "'$Exe' is not the build under test: its SHA-256 is $hash, not $($ExpectHash.ToUpperInvariant())." }

    $p = $System.StartProgram($Exe, $File)
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $titles = @()
    while ($true) {
        if ($System.HasExited($p)) { throw "Felix (process $($p.Id)) exited while starting. Copy %LOCALAPPDATA%\Felix\logs\felix.log before relaunching." }
        $titles = @($System.GetWindowTitles($p.Id))
        if ($titles -or $sw.Elapsed.TotalSeconds -ge $TimeoutSec) { break }
        $System.Wait(250)
    }
    $others = @($System.ListProcesses(@('felix')) | Where-Object { $_.Id -ne $p.Id } | ForEach-Object { "$($_.Id) $($_.Path)".Trim() })
    [pscustomobject]@{
        Ready = [bool]$titles; Id = $p.Id; Exe = $Exe; Sha256 = $hash; Seconds = [math]::Round($sw.Elapsed.TotalSeconds, 1)
        Titles = $titles -join '; '; Others = $others -join '; '
    }
}
