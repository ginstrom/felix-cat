# Test helpers: the one fake of LiveQASystem (scripts/lib/LiveSystem.ps1), the
# sandbox folders, and the guards that keep every test away from live state.

# The real folder, whatever %LOCALAPPDATA% says. Only compared as text.
$RealFelixRoot = Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'Felix'

$GuardedCommands = 'Get-Process', 'Start-Process', 'Stop-Process', 'Get-CimInstance', 'Get-WmiObject', 'reg', 'reg.exe'

function Assert-SandboxPath([string]$Path, [string]$Root) {
    if (-not [IO.Path]::IsPathRooted($Path)) { throw "OUTSIDE SANDBOX: '$Path' is relative." }
    $full = [IO.Path]::GetFullPath($Path)
    if (($full + '\').StartsWith($RealFelixRoot + '\', 'OrdinalIgnoreCase')) { throw "OUTSIDE SANDBOX: '$full' is in the live Felix folder." }
    if (-not ($full + '\').StartsWith([IO.Path]::GetFullPath($Root) + '\', 'OrdinalIgnoreCase')) { throw "OUTSIDE SANDBOX: '$full' is not under '$Root'." }
}

# A new folder under the system temp folder. Remove it with Remove-Sandbox.
function New-Sandbox {
    foreach ($name in $GuardedCommands) {
        if ("$((Get-Command $name -ErrorAction SilentlyContinue).Definition)" -notmatch 'LIVE CALL BLOCKED') { throw 'Run the tests with Invoke-SkillTests.ps1: the live-call guards are missing.' }
    }
    $temp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd('\')
    $root = Join-Path $temp ('skilltests-' + [guid]::NewGuid().ToString('N'))
    Assert-SandboxPath $root $temp
    [void][IO.Directory]::CreateDirectory($root)
    $root
}
function Remove-Sandbox([string]$Root) {
    $temp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd('\')
    Assert-SandboxPath $Root $temp
    if ((Split-Path $Root -Leaf) -notmatch '^skilltests-[0-9a-f]{32}$') { throw "OUTSIDE SANDBOX: refusing to remove '$Root'." }
    Remove-Item -LiteralPath $Root -Recurse -Force
}

# If a test ever gets past its fake, fail instead of touching the machine.
function Install-LiveGuards {
    foreach ($name in $GuardedCommands) {
        Set-Item "function:global:$name" ([scriptblock]::Create("throw 'LIVE CALL BLOCKED: $name'"))
    }
}

class FakeQASystem {
    [string]$Root                                   # every path must be under this
    [Collections.Specialized.OrderedDictionary]$Keys = [ordered]@{}   # key -> ordered value name -> raw text
    [object[]]$Processes = @()                      # objects with Name, Id, StartTime, Path
    [Collections.Generic.List[string]]$Calls = @()
    [object[]]$ProcessesAfterStart                  # what runs once PowerPoint or a program starts
    [bool]$PowerPointVisible = $false
    [int]$OpenPresentations = 0
    [Collections.ArrayList]$ComObjects = @()        # every COM object handed out
    [Collections.ArrayList]$ComReleased = @()
    [scriptblock]$Titles = { @() }                  # called as (fake, process ID)
    [bool]$Exited = $false
    # Called as (fake, call number, operation, arguments) around each operation.
    # Throw to simulate a failure. For reg operations, 'exit N' as the message
    # simulates that exit code.
    [scriptblock]$Before
    [scriptblock]$After

    FakeQASystem([string]$Root) {
        Assert-SandboxPath $Root ([IO.Path]::GetTempPath().TrimEnd('\'))
        $this.Root = $Root
    }

    hidden [void] Check([string]$Path) { Assert-SandboxPath $Path $this.Root }
    hidden [void] CheckKey([string]$Key) {
        if ($Key -notmatch '^HKCU\\Software\\AssistantSuite(\\|$)') { throw "OUTSIDE SANDBOX: registry key '$Key'." }
    }
    hidden [int] Start([string]$Op, [object[]]$Items) {
        $this.Calls.Add(("$Op " + ($Items -join ' | ')).Trim())
        $n = $this.Calls.Count
        if ($this.Before) { $null = & $this.Before $this $n $Op $Items }
        return $n
    }
    hidden [void] Finish([int]$N, [string]$Op, [object[]]$Items) {
        if ($this.After) { $null = & $this.After $this $N $Op $Items }
    }
    # Run a reg operation, turning a simulated 'exit N' into a return value.
    hidden [int] Reg([string]$Op, [string[]]$Items) {
        try {
            $n = $this.Start($Op, $Items)
            $code = 0
            switch ($Op) {
                'ExportKey' { $code = $this.DoExport($Items[0], $Items[1]) }
                'DeleteKey' { $code = $this.DoDelete($Items[0]) }
                'ImportFile' { $code = $this.DoImport($Items[0]) }
            }
            $this.Finish($n, $Op, $Items)
            return $code
        } catch {
            if ("$($_.Exception.Message)" -match '^exit (\d+)$') { return [int]$Matches[1] }
            throw
        }
    }
    hidden [string[]] Tree([string]$Key) {
        return @($this.Keys.Keys | Where-Object { $_ -eq $Key -or $_ -like "$Key\*" } | Sort-Object)
    }
    hidden [int] DoExport([string]$Key, [string]$File) {
        $names = $this.Tree($Key)
        if (-not $names) { return 1 }
        $text = "Windows Registry Editor Version 5.00`r`n"
        foreach ($k in $names) {
            $text += "`r`n[HKEY_CURRENT_USER" + $k.Substring(4) + "]`r`n"
            foreach ($v in $this.Keys[$k].Keys) { $text += "`"$v`"=" + $this.Keys[$k][$v] + "`r`n" }
        }
        [IO.File]::WriteAllText($File, $text + "`r`n", [Text.Encoding]::Unicode)
        return 0
    }
    hidden [int] DoDelete([string]$Key) {
        $names = $this.Tree($Key)
        if (-not $names) { return 1 }
        foreach ($k in $names) { $this.Keys.Remove($k) }
        return 0
    }
    # Merges, like reg import.
    hidden [int] DoImport([string]$File) {
        if (-not [IO.File]::Exists($File)) { return 1 }
        $cur = ''
        foreach ($line in [IO.File]::ReadAllLines($File)) {
            if ($line -match '^\[HKEY_CURRENT_USER(\\.+)\]$') {
                $cur = 'HKCU' + $Matches[1]
                $this.CheckKey($cur)
                if (-not $this.Keys.Contains($cur)) { $this.Keys[$cur] = [ordered]@{} }
            } elseif ($line -match '^"([^"]*)"=(.*)$') { $this.Keys[$cur][$Matches[1]] = $Matches[2] }
        }
        return 0
    }

    # The interface: the same methods as LiveQASystem.
    [object[]] ListProcesses([string[]]$Names) {
        $n = $this.Start('ListProcesses', $Names)
        $this.Finish($n, 'ListProcesses', $Names)
        return @($this.Processes | Where-Object { $_.Name -in $Names })
    }
    [bool] TestKey([string]$Key) {
        $this.CheckKey($Key)
        $n = $this.Start('TestKey', @($Key))
        $this.Finish($n, 'TestKey', @($Key))
        return @($this.Tree($Key)).Count -gt 0
    }
    [string[]] ListSubKeys([string]$Key) {
        $this.CheckKey($Key)
        $n = $this.Start('ListSubKeys', @($Key))
        $this.Finish($n, 'ListSubKeys', @($Key))
        return @($this.Tree($Key) | Where-Object { $_ -ne $Key } | ForEach-Object { ($_.Substring($Key.Length + 1) -split '\\')[0] } | Select-Object -Unique)
    }
    [int] ExportKey([string]$Key, [string]$File) {
        $this.CheckKey($Key); $this.Check($File)
        return $this.Reg('ExportKey', @($Key, $File))
    }
    [int] DeleteKey([string]$Key) {
        $this.CheckKey($Key)
        return $this.Reg('DeleteKey', @($Key))
    }
    [int] ImportFile([string]$File) {
        $this.Check($File)
        return $this.Reg('ImportFile', @($File))
    }
    [void] CopyTree([string]$From, [string]$To) {
        $this.Check($From); $this.Check($To)
        $n = $this.Start('CopyTree', @($From, $To))
        Copy-Item -LiteralPath $From -Destination $To -Recurse -Force -ErrorAction Stop
        $this.Finish($n, 'CopyTree', @($From, $To))
    }
    [void] MoveFolder([string]$From, [string]$To) {
        $this.Check($From); $this.Check($To)
        $n = $this.Start('MoveFolder', @($From, $To))
        [IO.Directory]::Move($From, $To)
        $this.Finish($n, 'MoveFolder', @($From, $To))
    }
    [void] RemoveTree([string]$Path) {
        $this.Check($Path)
        if ([IO.Path]::GetFullPath($Path).TrimEnd('\') -eq $this.Root) { throw "OUTSIDE SANDBOX: refusing to remove the sandbox root." }
        $n = $this.Start('RemoveTree', @($Path))
        Remove-Item -LiteralPath $Path -Recurse -Force -ErrorAction Stop
        $this.Finish($n, 'RemoveTree', @($Path))
    }
    [object] CreatePowerPoint() {
        $n = $this.Start('CreatePowerPoint', @())
        if ($null -ne $this.ProcessesAfterStart) { $this.Processes = $this.ProcessesAfterStart }
        $app = New-FakeCom $this 'Application'
        $this.Finish($n, 'CreatePowerPoint', @())
        return $app
    }
    [void] ReleaseCom([object]$Object) {
        $n = $this.Start('ReleaseCom', @($Object.Kind))
        [void]$this.ComReleased.Add($Object)
        $this.Finish($n, 'ReleaseCom', @($Object.Kind))
    }
    [object] StartProgram([string]$Exe, [string]$File) {
        $this.Check($Exe); $this.Check($File)
        $n = $this.Start('StartProgram', @($Exe, $File))
        if ($null -ne $this.ProcessesAfterStart) { $this.Processes = $this.ProcessesAfterStart }
        $this.Finish($n, 'StartProgram', @($Exe, $File))
        return [pscustomobject]@{ Name = 'felix'; Id = 4321 }
    }
    [bool] HasExited([object]$Process) { return $this.Exited }
    [void] StopStarted([object]$Process) {
        if ($Process.Id -ne 4321) { throw "OUTSIDE SANDBOX: asked to stop process $($Process.Id)." }
        $n = $this.Start('StopStarted', @($Process.Id))
        $this.Exited = $true
        $this.Finish($n, 'StopStarted', @($Process.Id))
    }
    [string[]] GetWindowTitles([int]$ProcessId) {
        $n = $this.Start('GetWindowTitles', @($ProcessId))
        return @(& $this.Titles $this $ProcessId)
    }
    [void] Wait([int]$Milliseconds) {
        $n = $this.Start('Wait', @($Milliseconds))
        Start-Sleep -Milliseconds 20
        $this.Finish($n, 'Wait', @($Milliseconds))
        if (@($this.Calls -like 'Wait*').Count -gt 500) { throw 'The test waited too long.' }
    }
}

# A fake PowerPoint object. Like real COM, each property or call that returns
# an object hands out a new one, and each must be released.
function New-FakeCom([object]$System, [string]$Kind) {
    $children = @{
        Application = 'Presentations'; Presentation = 'SlideMaster', 'Slides'; SlideMaster = 'CustomLayouts'
        Slide = 'Shapes'; Shape = 'TextFrame'; TextFrame = 'TextRange'; TextRange = 'Font'
    }
    $methods = @{
        Application = @{ Quit = '' }; Presentations = @{ Add = 'Presentation' }; Presentation = @{ SaveAs = ''; Close = '' }
        CustomLayouts = @{ Item = 'Layout' }; Slides = @{ AddSlide = 'Slide' }
        Shapes = @{ AddTextbox = 'Shape'; Range = 'ShapeRange' }; ShapeRange = @{ Group = 'Group' }
    }
    $o = New-Object psobject -Property @{ System = $System; Kind = $Kind; Name = "n$($System.ComObjects.Count)"; Text = ''; Size = 0; Saved = 0; Visible = [int]$System.PowerPointVisible; Count = $System.OpenPresentations }
    foreach ($c in $children[$Kind]) { $o | Add-Member ScriptProperty $c ([scriptblock]::Create("New-FakeCom `$this.System '$c'")) }
    if ($methods[$Kind]) {
        foreach ($m in $methods[$Kind].Keys) {
            $result = $methods[$Kind][$m]
            $save = if ($m -eq 'SaveAs') { "Assert-SandboxPath `$args[0] `$this.System.Root; [IO.File]::WriteAllText(`$args[0], 'deck');" }
            $o | Add-Member ScriptMethod $m ([scriptblock]::Create("`$n = `$this.System.Start('$Kind.$m', `$args); $save `$this.System.Finish(`$n, '$Kind.$m', `$args); if ('$result') { New-FakeCom `$this.System '$result' }"))
        }
    }
    [void]$System.ComObjects.Add($o)
    $o
}
