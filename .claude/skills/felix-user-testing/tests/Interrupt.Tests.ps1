. "$PSScriptRoot\FakeSystem.ps1"

# Ctrl+C stops the running pipeline. BeginStop does the same to a separate
# runspace. The stop arrives during call $StopAt, after it has taken effect.
$RestoreScript = {
    param($Tests, $Sync, [int]$StopAt, [bool]$FailSwap)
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
    if ($FailSwap) {
        $p.Fake.Before = { param($f, $n, $op, $items)
            if ($op -eq 'MoveFolder' -and $items[0] -like '*\new\html') { $global:StopSync.SwapCall = $n; throw 'simulated failure' }
        }
    }
    foreach ($path in $p.Live, $p.Backup, $p.Temp) { Assert-SandboxPath $path $p.Root }
    $Sync.Result = Restore-FelixPrefsBackup -System $p.Fake -LiveRoot $p.Live -BackupDir $p.Backup -TempRoot $p.Temp
}

function Invoke-StoppedRestore([int]$StopAt, [bool]$FailSwap) {
    $sync = [hashtable]::Synchronized(@{})
    $shell = [powershell]::Create()
    $sync.Shell = $shell
    try {
        $null = $shell.AddScript($RestoreScript.ToString()).AddArgument($PSScriptRoot).AddArgument($sync).AddArgument($StopAt).AddArgument($FailSwap)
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

# A second stop, during the rollback, can leave it unfinished. That's a
# documented limit, but it must not lose anything or claim too much.
Describe 'Restore: Ctrl+C during a rollback' {
    $all = Invoke-StoppedRestore 0 $true
    try {
        $count = $all.Profile.Fake.Calls.Count
        $first = $all.SwapCall + 1
        $names = @($all.Profile.Fake.Calls | ForEach-Object { ($_ -split ' ')[0] })
        It 'rolls back in a separate runspace when nothing stops it' {
            $all.Result.Ok | Should Be $false
            Assert-Same (Get-State $all.Profile) $all.B
            $count -gt $first | Should Be $true
        }
    } finally { Remove-Sandbox $all.Profile.Root }

    foreach ($n in $first..$count) {
        It "loses nothing and claims nothing false when it is stopped at call $n ($($names[$n - 1]))" {
            $s = Invoke-StoppedRestore $n $true
            try {
                $p = $s.Profile
                $s.Stopped | Should Be $true
                $safety = @(Get-SafetyFolders $p)
                $safety.Count | Should Be 1
                $files = @([IO.Directory]::GetFiles((Split-Path $p.Live), '*', 'AllDirectories') | ForEach-Object { [IO.File]::ReadAllText($_) })
                foreach ($text in 'prefs B', 'html A', 'html B') { if ($files -cnotcontains $text) { throw "'$text' is lost" } }

                $now = Get-State $p
                $keysNow = $now -replace '(?s)\A.*?(?=HKCU)', ''
                $keysB = $s.B -replace '(?s)\A.*?(?=HKCU)', ''
                $keysLive = Test-SameText $keysNow $keysB
                if (-not $keysLive) {
                    $saved = Read-RegFile "$($safety[0].FullName)\before.reg" $Suite
                    $saved["$Suite\Felix"] | Should Match '"Extra"="B"'
                    $saved["$Suite\FelixExcelInterface"] | Should Match '"New"="B"'
                    $saved["$Suite\FelixWordInterface\PROPERTIES"] | Should Match '"Raise"=dword:00000000'
                    $saved["$Suite\Felix\Recent"] | Should Match '"One"="A"'
                }
                $report = "$($safety[0].FullName)\result.txt"
                $said = $s.HostText + "`n" + $(if ($s.Result) { $s.Result.Lines -join "`n" }) + "`n" + $(if ([IO.File]::Exists($report)) { [IO.File]::ReadAllText($report) })
                if ($said -match '(?m)^registry: put back') { $keysLive | Should Be $true }
                foreach ($sub in 'prefs', 'html') {
                    if ($said -match "(?m)^${sub}: put back") {
                        $pattern = "(?m)^(?:$sub exists: .*|\\$sub\\.*)$"
                        $x = @([regex]::Matches($now, $pattern) | ForEach-Object Value) -join "`n"
                        $y = @([regex]::Matches($s.B, $pattern) | ForEach-Object Value) -join "`n"
                        Assert-Same $x $y
                    }
                }
            } finally { Remove-Sandbox $s.Profile.Root }
        }
    }
}
