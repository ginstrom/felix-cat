. "$PSScriptRoot\FakeSystem.ps1"
$ScriptDir = (Resolve-Path "$PSScriptRoot\..\scripts").Path
. "$ScriptDir\lib\QACommon.ps1"
. "$ScriptDir\lib\QAWait.ps1"

function Use-Sandbox([scriptblock]$Body) {
    $root = New-Sandbox
    try { & $Body ([pscustomobject]@{ Root = $root; Fake = [FakeQASystem]::new($root) }) } finally { Remove-Sandbox $root }
}
function Get-WaitCount($f) { @($f.Calls -like 'Wait*').Count }
function Invoke-Wait($s, [hashtable]$With) {
    $a = @{ System = $s.Fake; TimeoutSec = 1; PollMs = 10; StableMs = 100 }
    foreach ($k in $With.Keys) { $a[$k] = $With[$k] }
    Wait-QACondition @a
}
$Felix = [pscustomobject]@{ Name = 'felix'; Id = 4321; CPU = 1.0 }

Describe 'Wait-QACondition -For Title' {
    It 'returns as soon as a window title contains the text, ignoring case' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @($Felix)
            $s.Fake.Titles = { param($f, $id) if ((Get-WaitCount $f) -ge 3) { 'big.tmx - Felix' } else { 'Memory [New] - Felix' } }
            $r = Invoke-Wait $s @{ For = 'Title'; Text = 'BIG.TMX' }
            $r.Met | Should Be $true
            $r.Detail | Should Be 'big.tmx - Felix'
            Get-WaitCount $s.Fake | Should Be 3
        }
    }
    It 'treats brackets and * as plain text' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @($Felix)
            $s.Fake.Titles = { param($f, $id) 'Memory N - Felix' }
            (Invoke-Wait $s @{ For = 'Title'; Text = '[New]' }).Met | Should Be $false
            $s.Fake.Titles = { param($f, $id) 'Memory [New] - Felix' }
            (Invoke-Wait $s @{ For = 'Title'; Text = '[New]' }).Met | Should Be $true
        }
    }
    It 'reads only the process given' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @($Felix, [pscustomobject]@{ Name = 'felix'; Id = 99; CPU = 1.0 })
            $s.Fake.Titles = { param($f, $id) if ($id -eq 99) { 'done' } }
            (Invoke-Wait $s @{ For = 'Title'; Text = 'done'; ProcessId = 4321 }).Met | Should Be $false
            @($s.Fake.Calls -like 'GetWindowTitles 99').Count | Should Be 0
        }
    }
    It 'reads every process of the name when none is given' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @([pscustomobject]@{ Name = 'WINWORD'; Id = 50; CPU = 1.0 })
            $s.Fake.Titles = { param($f, $id) if ($id -eq 50) { 'Felix - Document1' } }
            (Invoke-Wait $s @{ For = 'Title'; Text = 'Felix'; ProcessName = 'winword' }).Met | Should Be $true
        }
    }
    It 'times out and reports the titles it saw last' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @($Felix)
            $s.Fake.Titles = { param($f, $id) 'Memory [New] - Felix' }
            $r = Invoke-Wait $s @{ For = 'Title'; Text = 'big.tmx' }
            $r.Met | Should Be $false
            $r.Seconds -ge 1 | Should Be $true
            $r.Detail | Should Match 'Memory \[New\] - Felix'
        }
    }
    It 'stops early when an assertion or error box opens, and names it' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @($Felix)
            $s.Fake.Titles = { param($f, $id) 'Memory [New] - Felix'; if ((Get-WaitCount $f) -ge 2) { 'Microsoft Visual C++ Runtime Library' } }
            $r = Invoke-Wait $s @{ For = 'Title'; Text = 'big.tmx' }
            $r.Met | Should Be $false
            $r.Interrupted | Should Be 'Microsoft Visual C++ Runtime Library'
            Get-WaitCount $s.Fake | Should Be 2
        }
    }
    It 'waits for an error box when that is the text asked for' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @($Felix)
            $s.Fake.Titles = { param($f, $id) 'ERROR' }
            (Invoke-Wait $s @{ For = 'Title'; Text = 'ERROR' }).Met | Should Be $true
        }
    }
    It 'refuses blank text, which would match every title' {
        Use-Sandbox { param($s) { Invoke-Wait $s @{ For = 'Title'; Text = ' ' } } | Should Throw 'blank' }
    }
}

Describe 'Wait-QACondition -For NoTitle' {
    It 'returns once no title contains the text' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @($Felix)
            $s.Fake.Titles = { param($f, $id) 'Memory - Felix'; if ((Get-WaitCount $f) -lt 4) { 'Find' } }
            $r = Invoke-Wait $s @{ For = 'NoTitle'; Text = 'Find' }
            $r.Met | Should Be $true
            Get-WaitCount $s.Fake | Should Be 4
        }
    }
}

Describe 'Wait-QACondition -For Exit' {
    It 'returns once the process is gone' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @($Felix)
            $s.Fake.Before = { param($f, $n, $op) if ($op -eq 'ListProcesses' -and (Get-WaitCount $f) -ge 3) { $f.Processes = @() } }
            (Invoke-Wait $s @{ For = 'Exit'; ProcessId = 4321 }).Met | Should Be $true
        }
    }
    It 'needs a process ID' {
        Use-Sandbox { param($s) { Invoke-Wait $s @{ For = 'Exit' } } | Should Throw '-ProcessId' }
    }
}

Describe 'Wait-QACondition -For Idle' {
    It 'returns once the CPU time stops changing for -StableMs' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @($Felix)
            $s.Fake.Before = { param($f, $n, $op)
                if ($op -eq 'ListProcesses' -and (Get-WaitCount $f) -lt 5) { $f.Processes = @([pscustomobject]@{ Name = 'felix'; Id = 4321; CPU = 1.0 + (Get-WaitCount $f) }) } }
            $r = Invoke-Wait $s @{ For = 'Idle'; ProcessId = 4321 }
            $r.Met | Should Be $true
            Get-WaitCount $s.Fake | Should BeGreaterThan 5
        }
    }
    It 'times out while the process stays busy' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @($Felix)
            $s.Fake.Before = { param($f, $n, $op)
                if ($op -eq 'ListProcesses') { $f.Processes = @([pscustomobject]@{ Name = 'felix'; Id = 4321; CPU = [double]$n }) } }
            (Invoke-Wait $s @{ For = 'Idle'; ProcessId = 4321 }).Met | Should Be $false
        }
    }
    It 'stops and says so when the process exits' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @()
            $r = Invoke-Wait $s @{ For = 'Idle'; ProcessId = 4321 }
            $r.Met | Should Be $false
            $r.Interrupted | Should Match 'exited'
        }
    }
    It 'uses the only Felix when no process ID is given' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @($Felix)
            (Invoke-Wait $s @{ For = 'Idle' }).Met | Should Be $true
        }
    }
}

Describe 'Wait-QACondition -For File' {
    It 'returns once the file exists and stops changing' {
        Use-Sandbox { param($s)
            $file = "$($s.Root)\out.tmx"
            $s.Fake.Before = { param($f, $n, $op)
                $c = Get-WaitCount $f
                if ($op -eq 'Wait' -and $c -ge 2 -and $c -le 4) { [IO.File]::AppendAllText("$($f.Root)\out.tmx", 'x' * $c) } }
            $r = Invoke-Wait $s @{ For = 'File'; Path = $file }
            $r.Met | Should Be $true
            [IO.File]::ReadAllText($file).Length | Should Be 9
        }
    }
    It 'times out when the file never appears' {
        Use-Sandbox { param($s) (Invoke-Wait $s @{ For = 'File'; Path = "$($s.Root)\none.tmx" }).Met | Should Be $false }
    }
    It 'needs a path' {
        Use-Sandbox { param($s) { Invoke-Wait $s @{ For = 'File' } } | Should Throw '-Path' }
    }
}

Describe 'Wait-QACondition (any condition)' {
    It 'never starts or stops a process' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @($Felix)
            foreach ($for in 'Title', 'NoTitle', 'Exit', 'Idle') { $null = Invoke-Wait $s @{ For = $for; Text = 'x'; ProcessId = 4321 } }
            @($s.Fake.Calls | Where-Object { $_ -match '^(StartProgram|StopStarted)' }).Count | Should Be 0
        }
    }
}

Describe 'Wait-QA.ps1 (read from source, never run)' {
    $text = [IO.File]::ReadAllText("$ScriptDir\Wait-QA.ps1")
    It 'exits 124 on a timeout and 3 when interrupted' {
        $text | Should Match 'exit 124'
        $text | Should Match 'exit 3'
    }
    It 'passes every option through to Wait-QACondition' {
        foreach ($p in 'For', 'Text', 'ProcessId', 'ProcessName', 'Path', 'StableMs', 'TimeoutSec') { $text | Should Match "-$p \`$$p" }
    }
}
