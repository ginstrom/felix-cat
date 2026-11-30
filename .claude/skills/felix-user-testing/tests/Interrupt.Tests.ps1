. "$PSScriptRoot\FakeSystem.ps1"

# Ctrl+C stops the running pipeline. BeginStop does the same to a separate
# runspace. The stop arrives during call $StopAt, after it has taken effect.
$RestoreScript = {
    param($Tests, $Sync, [int]$StopAt)
    . "$Tests\FakeSystem.ps1"
    Install-LiveGuards
    . "$Tests\..\scripts\lib\QACommon.ps1"
    . "$Tests\..\scripts\lib\FelixPrefs.ps1"
    $p = New-Profile
    $Sync.Profile = $p
    $Sync.A = Get-State $p
    $null = Invoke-Backup $p
    Set-StateB $p
    $Sync.B = Get-State $p
    $Sync.StopAt = $StopAt
    $global:StopSync = $Sync
    $p.Fake.After = {
        param($f, $n, $op)
        if ($n -eq $global:StopSync.StopAt) {
            $global:StopSync.Stopped = $true
            $null = $global:StopSync.Shell.BeginStop($null, $null)
            foreach ($i in 1..200) { Start-Sleep -Milliseconds 50 }
            $global:StopSync.TimedOut = $true
        }
    }
    foreach ($path in $p.Live, $p.Backup, $p.Temp) { Assert-SandboxPath $path $p.Root }
    $Sync.Result = Restore-FelixPrefsBackup -System $p.Fake -LiveRoot $p.Live -BackupDir $p.Backup -TempRoot $p.Temp
}

function Invoke-StoppedRestore([int]$StopAt) {
    $sync = [hashtable]::Synchronized(@{})
    $shell = [powershell]::Create()
    $sync.Shell = $shell
    try {
        $null = $shell.AddScript($RestoreScript.ToString()).AddArgument($PSScriptRoot).AddArgument($sync).AddArgument($StopAt)
        $run = $shell.BeginInvoke()
        if (-not $run.AsyncWaitHandle.WaitOne(60000)) { throw "The restore didn't end (stopped at call $StopAt)." }
        try { $null = $shell.EndInvoke($run) } catch { $sync.Error = "$($_.Exception.InnerException.GetType().Name)" }
        $sync.HostText = (@($shell.Streams.Information) | ForEach-Object { "$_" }) -join "`n"
    } finally { $shell.Dispose() }
    $sync
}

Describe 'Restore: Ctrl+C' {
    $all = Invoke-StoppedRestore 0
    try {
        $calls = @($all.Profile.Fake.Calls | ForEach-Object { ($_ -split ' ')[0] })
        It 'works in a separate runspace when nothing stops it' {
            $calls -join ' ' | Should Match 'ListProcesses.*ListProcesses.*DeleteKey'
            $all.Result.Ok | Should Be $true
            Assert-Same (Get-State $all.Profile) $all.A
        }
    } finally { Remove-Sandbox $all.Profile.Root }
    # The change phase starts after the second process check. Its first calls
    # only read, but a stop there still runs the rollback and its checks.
    $changePhase = [array]::IndexOf($calls, 'ListProcesses', [array]::IndexOf($calls, 'ListProcesses') + 1) + 2

    foreach ($n in 1..$calls.Count) {
        It "leaves a checked state when it is stopped at call $n ($($calls[$n - 1]))" {
            $s = Invoke-StoppedRestore $n
            try {
                $s.Stopped | Should Be $true
                $s.TimedOut | Should Be $null
                $s.Result | Should Be $null
                $s.Error | Should Match 'PipelineStopped'
                $now = Get-State $s.Profile
                # @() here: a function returns a single folder as one object, not a list.
                $safety = @(Get-SafetyFolders $s.Profile)
                if ($n -eq $calls.Count) {
                    # The last call only removes the safety folder, after everything was checked.
                    $calls[$n - 1] | Should Be 'RemoveTree'
                    Assert-Same $now $s.A
                } elseif ($n -lt $changePhase) {
                    # Nothing live had changed, so only the prepared copies are removed.
                    Assert-Same $now $s.B
                    $safety.Count | Should Be 0
                } else {
                    Assert-Same $now $s.B
                    $safety.Count | Should Be 1
                    $report = "$($safety[0].FullName)\result.txt"
                    [IO.File]::Exists($report) | Should Be $true
                    $text = [IO.File]::ReadAllText($report)
                    foreach ($part in 'prefs', 'html', 'registry') { $text | Should Match "${part}: put back" }
                    $text | Should Match 'interrupted'
                    # The same report on the screen, through Write-Host.
                    $s.HostText | Should Match 'registry: put back'
                    $s.HostText.Contains($safety[0].FullName) | Should Be $true
                }
            } finally { Remove-Sandbox $s.Profile.Root }
        }
    }
}
