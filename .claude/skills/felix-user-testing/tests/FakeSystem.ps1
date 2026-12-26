# Test helpers: the one fake of LiveQASystem (scripts/lib/LiveSystem.ps1), the
# sandbox folders, and the guards that help keep tests away from live state.

. "$PSScriptRoot\..\scripts\lib\SafetyChecks.ps1"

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

# A second line of defense, if a test gets past its fake. In this runspace
# only, calling one of these commands by its plain name fails. This doesn't
# block full paths (C:\...\reg.exe), module-qualified names, .NET calls
# (Process.Start, the Registry classes), COM objects, or anything in another
# process or runspace. The main protection is that tests never load
# LiveSystem.ps1 or run a script that uses it.
function Install-LiveGuards {
    foreach ($name in $GuardedCommands) {
        Set-Item "function:global:$name" ([scriptblock]::Create("throw 'LIVE CALL BLOCKED: $name'"))
    }
}

# An ordered table whose keys ignore letter case but nothing else, like the registry.
function New-FakeKeys($Values) {
    $t = New-Object Collections.Specialized.OrderedDictionary ([StringComparer]::OrdinalIgnoreCase)
    if ($Values) { foreach ($v in $Values.get_Keys()) { $t[$v] = $Values[$v] } }
    , $t
}

# UTF-16 with every character kept, even half of a surrogate pair.
function Write-Utf16([string]$File, [string]$Text) {
    $bytes = New-Object byte[] (2 + 2 * $Text.Length)
    $bytes[0] = 0xFF; $bytes[1] = 0xFE
    [Buffer]::BlockCopy($Text.ToCharArray(), 0, $bytes, 2, 2 * $Text.Length)
    [IO.File]::WriteAllBytes($File, $bytes)
}
function Read-Utf16([string]$File) {
    $bytes = [IO.File]::ReadAllBytes($File)
    $chars = New-Object char[] ([int](($bytes.Length - 2) / 2))
    [Buffer]::BlockCopy($bytes, 2, $chars, 0, 2 * $chars.Length)
    New-Object string (, $chars)
}

# Split a .reg file into entries: a key line, or a value with any hex lines
# that continue it. It's written separately from Read-RegFile, so one mistake
# can't hide in both.
function Split-RegText([string]$Text) {
    $out = New-Object Collections.ArrayList
    $entry = ''
    foreach ($line in $Text.Split("`n") | Select-Object -Skip 1) {
        $entry += $line
        if ($line.TrimEnd("`r").EndsWith("\", "Ordinal")) { $entry += "`n"; continue }
        if ($entry.TrimEnd("`r").Length) { [void]$out.Add($entry.TrimEnd("`r")) }
        $entry = ''
    }
    , $out
}

# Whether any file or runspace in this process has defined the real layer's
# class. A PowerShell class is visible only in its own scope, so '-as [type]'
# can miss one. This looks in every assembly made at run time.
function Test-LiveLayerLoaded {
    foreach ($a in [AppDomain]::CurrentDomain.GetAssemblies()) {
        if ($a.IsDynamic -and $a.GetType('LiveQASystem', $false)) { return $true }
    }
    $false
}

class FakeQASystem {
    [string]$Root                                   # every path must be under this
    [string]$LiveRoot                               # the fake live Felix folder
    # key -> ordered value name -> data, both as raw .reg text. The name is
    # without its quotes; an empty name is the default value. Use New-FakeKeys.
    [Collections.Specialized.OrderedDictionary]$Keys = (New-FakeKeys)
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
        if (-not "$Key\".StartsWith("HKCU\Software\AssistantSuite\", "OrdinalIgnoreCase")) { throw "OUTSIDE SANDBOX: registry key '$Key'." }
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
        return @($this.Keys.Keys | Where-Object { "$_\".StartsWith("$Key\", "OrdinalIgnoreCase") } | Sort-Object)
    }
    hidden [int] DoExport([string]$Key, [string]$File) {
        $names = $this.Tree($Key)
        if (-not $names) { return 1 }
        $text = "Windows Registry Editor Version 5.00`r`n"
        foreach ($k in $names) {
            $text += "`r`n[HKEY_CURRENT_USER" + $k.Substring(4) + "]`r`n"
            foreach ($v in $this.Keys[$k].get_Keys()) {
                $name = if ($v.Length -eq 0) { "@" } else { "`"$v`"" }
                $text += "$name=" + $this.Keys[$k][$v] + "`r`n"
            }
        }
        Write-Utf16 $File ($text + "`r`n")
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
        $cur = ""
        foreach ($entry in (Split-RegText (Read-Utf16 $File))) {
            if ($entry[0] -eq "[") {
                if (-not $entry.StartsWith("[HKEY_CURRENT_USER\", "Ordinal")) { throw "The fake can't import: $entry" }
                $cur = "HKCU" + $entry.Substring(18, $entry.Length - 19)
                $this.CheckKey($cur)
                if (-not $this.Keys.Contains($cur)) { $this.Keys[$cur] = New-FakeKeys }
            } elseif ($entry -cmatch "(?s)\A(?:@|`"((?:[^`"\\]|\\.)*)`")=(.*)\z") {
                $name = "$($Matches[1])"
                $this.Keys[$cur][$name] = $Matches[2]
            } else { throw "The fake can't import: $entry" }
        }
        return 0
    }

    # The interface: the same methods as LiveQASystem.
    [object[]] ListProcesses([string[]]$Names) {
        $n = $this.Start('ListProcesses', $Names)
        $this.Finish($n, 'ListProcesses', $Names)
        return @(Select-ProcessByName (@([pscustomobject]@{ Name = "another"; Id = 1 }) + $this.Processes) $Names)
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
        return @($this.Tree($Key) | Where-Object { $_.Length -gt $Key.Length } | ForEach-Object { ($_.Substring($Key.Length + 1) -split '\\')[0] } | Select-Object -Unique)
    }
    [int] ExportKey([string]$Key, [string]$File) {
        $this.CheckKey($Key); $this.Check($File)
        Assert-ExportableKey $Key $File $this.LiveRoot
        return $this.Reg('ExportKey', @($Key, $File))
    }
    [int] DeleteKey([string]$Key) {
        $this.CheckKey($Key)
        Assert-DeletableKey $Key
        return $this.Reg('DeleteKey', @($Key))
    }
    [int] ImportFile([string]$File) {
        $this.Check($File)
        Assert-ImportableFile $File
        return $this.Reg('ImportFile', @($File))
    }
    [void] CopyTree([string]$From, [string]$To) {
        $this.Check($From); $this.Check($To)
        Assert-NewPath $To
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
    [void] ReplaceFile([string]$New, [string]$Target) {
        $this.Check($New); $this.Check($Target)
        $n = $this.Start('ReplaceFile', @($New, $Target))
        [IO.File]::Replace($New, $Target, [NullString]::Value)
        $this.Finish($n, 'ReplaceFile', @($New, $Target))
    }
    [void] RemoveTree([string]$Path) {
        $this.Check($Path)
        if ([IO.Path]::GetFullPath($Path).TrimEnd('\') -eq $this.Root) { throw "OUTSIDE SANDBOX: refusing to remove the sandbox root." }
        Assert-RemovableFolder $Path $this.LiveRoot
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
        $this.Check($Exe); if ($File) { $this.Check($File) }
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

# Run something with a culture that writes the year, month and day in Hebrew letters.
function Use-HebrewCalendar([scriptblock]$Body) {
    $thread = [Threading.Thread]::CurrentThread
    $old = $thread.CurrentCulture
    try {
        $hebrew = New-Object Globalization.CultureInfo 'he-IL', $false
        $hebrew.DateTimeFormat.Calendar = New-Object Globalization.HebrewCalendar
        $thread.CurrentCulture = $hebrew
        if ([datetime]::Now.ToString('yyyyMMdd') -cmatch '\A[0-9]+\z') { throw 'The test culture is not in use.' }
        & $Body
    } finally { $thread.CurrentCulture = $old }
}

# The fake live profile for the backup and restore tests.
$Suite = 'HKCU\Software\AssistantSuite'
$Mutating = 'DeleteKey', 'ImportFile', 'MoveFolder', 'RemoveTree', 'CopyTree'

function Write-TestFile([string]$Path, [string]$Text) {
    [void][IO.Directory]::CreateDirectory((Split-Path $Path))
    [IO.File]::WriteAllText($Path, $Text)
}

# The fake live profile in state A. The backup is made from it.
function New-Profile {
    $root = New-Sandbox
    $fake = [FakeQASystem]::new($root)
    $live = "$root\appdata\Felix"
    $fake.LiveRoot = $live
    Write-TestFile "$live\prefs\felix_prefs.fprefx" 'prefs A'
    Write-TestFile "$live\prefs\rules.frules" 'rules A'
    Write-TestFile "$live\html\en\start.txt" 'html A'
    Write-TestFile "$live\logs\felix.log" 'log'
    $fake.Keys[$Suite] = (New-FakeKeys)
    $fake.Keys["$Suite\Felix"] = (New-FakeKeys ([ordered]@{ Lang = '"A"' }))
    $fake.Keys["$Suite\Felix\Recent"] = (New-FakeKeys ([ordered]@{ One = '"A"' }))
    $fake.Keys["$Suite\FelixWordInterface\PROPERTIES"] = (New-FakeKeys ([ordered]@{ Raise = 'dword:00000001' }))
    $fake.Keys["$Suite\FelixWordInterface"] = (New-FakeKeys)
    [void][IO.Directory]::CreateDirectory("$root\tmp")
    [pscustomobject]@{ Root = $root; Fake = $fake; Live = $live; Backup = "$root\safe\prefs-backup"; Temp = "$root\tmp" }
}

# State B: what a QA run leaves behind.
function Set-StateB($p) {
    Write-TestFile "$($p.Live)\prefs\felix_prefs.fprefx" 'prefs B'
    Remove-Item -LiteralPath "$($p.Live)\prefs\rules.frules"
    Write-TestFile "$($p.Live)\html\en\added.txt" 'html B'
    $p.Fake.Keys["$Suite\Felix"] = (New-FakeKeys ([ordered]@{ Lang = '"B"'; Extra = '"B"' }))
    $p.Fake.Keys["$Suite\FelixExcelInterface"] = (New-FakeKeys ([ordered]@{ New = '"B"' }))
    $p.Fake.Keys["$Suite\FelixWordInterface\PROPERTIES"] = (New-FakeKeys ([ordered]@{ Raise = 'dword:00000000' }))
    $p.Fake.Calls.Clear()
}

function Get-State($p) {
    $out = @()
    foreach ($sub in 'prefs', 'html') {
        $d = Join-Path $p.Live $sub
        $out += "$sub exists: $([IO.Directory]::Exists($d))"
        if ([IO.Directory]::Exists($d)) {
            foreach ($f in ([IO.Directory]::GetFiles($d, '*', 'AllDirectories') | Sort-Object)) { $out += $f.Substring($p.Live.Length) + '=' + [IO.File]::ReadAllText($f) }
        }
    }
    foreach ($k in ($p.Fake.Keys.Keys | Sort-Object)) {
        $out += $k
        foreach ($v in ($p.Fake.Keys[$k].get_Keys() | Sort-Object)) { $out += "  $v=" + $p.Fake.Keys[$k][$v] }
    }
    $out -join "`n"
}

# Compare states exactly. Pester's Should Be ignores letter case and
# zero-width characters.
function Assert-Same([string]$Actual, [string]$Expected) {
    if (-not [string]::Equals($Actual, $Expected, 'Ordinal')) { throw "The state is wrong.`nExpected:`n$Expected`nBut was:`n$Actual" }
}

function Invoke-Backup($p, $dir = $p.Backup) { New-FelixPrefsBackup -System $p.Fake -LiveRoot $p.Live -BackupDir $dir }

# Ok is false whether the restore throws or reports a failure.
function Invoke-Restore($p, [switch]$Verify) {
    foreach ($path in $p.Live, $p.Backup, $p.Temp) { Assert-SandboxPath $path $p.Root }
    try {
        $r = Restore-FelixPrefsBackup -System $p.Fake -LiveRoot $p.Live -BackupDir $p.Backup -TempRoot $p.Temp -Verify:$Verify
        [pscustomobject]@{ Ok = $r.Ok; Text = ($r.Lines -join "`n") }
    } catch { [pscustomobject]@{ Ok = $false; Text = "$_" } }
}
function Get-Changes($p) { @($p.Fake.Calls | Where-Object { ($_ -split ' ')[0] -in 'DeleteKey', 'ImportFile' -or $_ -match "^(MoveFolder|RemoveTree|CopyTree) .*appdata\\Felix\\" }) }
function Get-SafetyFolders($p) { @(Get-ChildItem -LiteralPath (Split-Path $p.Live) -Directory | Where-Object Name -ne 'Felix') }

# Run one test body with a profile that is always cleaned up.
function Use-Profile([scriptblock]$Body) {
    $p = New-Profile
    try { & $Body $p } finally { Remove-Sandbox $p.Root }
}
function Edit-Manifest($p, [scriptblock]$Edit) {
    $f = "$($p.Backup)\hashes.txt"
    $text = (& $Edit ([IO.File]::ReadAllText($f))) -join ''
    # Keep the file count right, so each case fails for its own reason.
    $n = [regex]::Matches($text, '(?m)^\S+  .+$').Count
    [IO.File]::WriteAllText($f, ($text -replace '(?m)^# end \d+', "# end $n"))
}
# Add a line to either manifest format.
function Add-ManifestLine($p, [string]$Line) {
    Edit-Manifest $p { param($t) if ($t -match '(?m)^# end') { $t -replace '(?m)^# end', "$Line`r`n# end" } else { $t + "$Line`r`n" } }
}
# Rewrite the manifest in the format used before the state lines were added.
function ConvertTo-OldFormat($p) { Edit-Manifest $p { param($t) (($t -split "`r?`n" | Where-Object { $_ -and $_ -notmatch '^#' }) -join "`r`n") + "`r`n" } }
