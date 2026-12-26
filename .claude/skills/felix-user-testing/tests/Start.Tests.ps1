. "$PSScriptRoot\FakeSystem.ps1"
$ScriptDir = (Resolve-Path "$PSScriptRoot\..\scripts").Path
. "$ScriptDir\lib\QACommon.ps1"
. "$ScriptDir\lib\QAStart.ps1"

function Use-Sandbox([scriptblock]$Body) {
    $root = New-Sandbox
    try { & $Body ([pscustomobject]@{ Root = $root; Fake = [FakeQASystem]::new($root) }) } finally { Remove-Sandbox $root }
}
function Get-Sha([string]$File) { (Get-FileHash -LiteralPath $File -Algorithm SHA256).Hash }
function Invoke-Start($s, [hashtable]$With = @{}) {
    $exe = "$($s.Root)\Unicode_Debug\Felix.exe"
    if (-not [IO.File]::Exists($exe)) { [void][IO.Directory]::CreateDirectory((Split-Path $exe)); [IO.File]::WriteAllText($exe, 'build') }
    $a = @{ System = $s.Fake; Exe = $exe; ExpectHash = (Get-Sha $exe); TimeoutSec = 1 }
    foreach ($k in $With.Keys) { $a[$k] = $With[$k] }
    Start-QAFelixBuild @a
}
$Started = [pscustomobject]@{ Name = 'felix'; Id = 4321 }

Describe 'Start-QAFelixBuild' {
    It 'starts the build, waits for its first window and reports it' {
        Use-Sandbox { param($s)
            $s.Fake.ProcessesAfterStart = @($Started)
            $s.Fake.Titles = { param($f, $id) if ($id -eq 4321 -and @($f.Calls -like 'Wait*').Count -ge 2) { 'Memory [New] - Felix' } }
            $r = Invoke-Start $s
            $r.Ready | Should Be $true
            $r.Id | Should Be 4321
            $r.Titles | Should Be 'Memory [New] - Felix'
            $r.Sha256 | Should Be (Get-Sha "$($s.Root)\Unicode_Debug\Felix.exe")
            @($s.Fake.Calls -like 'StartProgram*').Count | Should Be 1
        }
    }
    It 'passes a file to open, or none' {
        Use-Sandbox { param($s)
            $s.Fake.Titles = { param($f, $id) 'Felix' }
            $null = Invoke-Start $s
            ($s.Fake.Calls -like 'StartProgram*')[0] | Should Match 'Felix\.exe \|\s*$'
            [IO.File]::WriteAllText("$($s.Root)\a.tmx", 'x')
            $null = Invoke-Start $s @{ File = "$($s.Root)\a.tmx" }
            ($s.Fake.Calls -like 'StartProgram*')[1] | Should Match 'a\.tmx$'
        }
    }
    It 'accepts the hash in either case' {
        Use-Sandbox { param($s)
            $s.Fake.Titles = { param($f, $id) 'Felix' }
            $exe = "$($s.Root)\Unicode_Debug\Felix.exe"; [void][IO.Directory]::CreateDirectory((Split-Path $exe)); [IO.File]::WriteAllText($exe, 'build')
            (Invoke-Start $s @{ ExpectHash = (Get-Sha $exe).ToLowerInvariant() }).Ready | Should Be $true
        }
    }
    It 'refuses another build before starting anything' {
        Use-Sandbox { param($s)
            { Invoke-Start $s @{ ExpectHash = ('0' * 64) } } | Should Throw 'not the build'
            @($s.Fake.Calls -like 'StartProgram*').Count | Should Be 0
        }
    }
    It 'refuses while a Felix runs, and names it' {
        Use-Sandbox { param($s)
            $s.Fake.Processes = @([pscustomobject]@{ Name = 'Felix'; Id = 77; Path = 'C:\Program Files\Felix\Felix.exe' })
            { Invoke-Start $s } | Should Throw 'already running (77 C:\Program Files\Felix\Felix.exe)'
            @($s.Fake.Calls -like 'StartProgram*').Count | Should Be 0
        }
    }
    It 'refuses while an Office host runs, unless allowed' {
        Use-Sandbox { param($s)
            $s.Fake.Titles = { param($f, $id) 'Felix' }
            $s.Fake.Processes = @([pscustomobject]@{ Name = 'WINWORD'; Id = 55 })
            { Invoke-Start $s } | Should Throw 'WINWORD'
            (Invoke-Start $s @{ AllowOffice = $true }).Ready | Should Be $true
        }
    }
    It 'needs the full path to an existing Felix.exe' {
        Use-Sandbox { param($s)
            [IO.File]::WriteAllText("$($s.Root)\other.exe", 'x')
            { Invoke-Start $s @{ Exe = "$($s.Root)\other.exe" } } | Should Throw 'Felix.exe'
            { Invoke-Start $s @{ Exe = "$($s.Root)\missing\Felix.exe" } } | Should Throw 'Felix.exe'
            { Invoke-Start $s @{ Exe = 'Felix.exe' } } | Should Throw 'Felix.exe'
        }
    }
    It 'says so when Felix exits while starting' {
        Use-Sandbox { param($s)
            $s.Fake.Exited = $true
            { Invoke-Start $s } | Should Throw 'exited'
        }
    }
    It 'leaves a slow Felix running and reports no window' {
        Use-Sandbox { param($s)
            $r = Invoke-Start $s
            $r.Ready | Should Be $false
            $r.Id | Should Be 4321
            @($s.Fake.Calls -like 'StopStarted*').Count | Should Be 0
        }
    }
    It 'reports any other Felix that appeared' {
        Use-Sandbox { param($s)
            $s.Fake.ProcessesAfterStart = @($Started, [pscustomobject]@{ Name = 'felix'; Id = 88; Path = 'C:\Program Files\Felix\Felix.exe' })
            $s.Fake.Titles = { param($f, $id) 'Felix' }
            (Invoke-Start $s).Others | Should Be '88 C:\Program Files\Felix\Felix.exe'
        }
    }
}

Describe 'Start-QAFelix.ps1 (read from source, never run)' {
    $text = [IO.File]::ReadAllText("$ScriptDir\Start-QAFelix.ps1")
    It 'exits 124 when no window opens and 2 when another Felix appeared' {
        $text | Should Match 'exit 124'
        $text | Should Match 'exit 2'
    }
}
