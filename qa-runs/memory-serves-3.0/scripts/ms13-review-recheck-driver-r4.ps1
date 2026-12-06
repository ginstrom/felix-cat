param([Parameter(Mandatory)][string]$Phase, [string]$Arg = '')
$ErrorActionPreference = 'Continue'
$S = '\\VBOXSVR\share\ms13'; $R = '\\VBOXSVR\results\review'
function Log($m) { $l = "[{0}] {1}" -f (Get-Date -Format s), $m; $l; $l | Out-File "$R\$Phase.log" -Append -Encoding utf8 }
function Run-Inst($exe, $tag, $extra = '/SILENT /SUPPRESSMSGBOXES') { Log "installing $exe $extra"; $p = Start-Process $exe -ArgumentList "$extra /LOG=`"$R\$tag.log`"" -Wait -PassThru; Log "installer exit $($p.ExitCode)" }
function Unin { foreach ($k in 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall','HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall') { $items = Get-ChildItem $k -ErrorAction SilentlyContinue; foreach ($i in $items) { $p = Get-ItemProperty $i.PSPath; if ($p.DisplayName -like 'Memory Serves*') { Log ("{0} | {1} | {2} | {3}" -f $k, $i.PSChildName, $p.DisplayVersion, $p.InstallLocation) } } } }

Add-Type -TypeDefinition @"
using System; using System.Runtime.InteropServices;
public class Tok {
  [DllImport("advapi32.dll", SetLastError=true)] static extern bool OpenProcessToken(IntPtr h, uint a, out IntPtr t);
  [DllImport("advapi32.dll", SetLastError=true)] static extern bool GetTokenInformation(IntPtr t, int c, out int v, int l, out int rl);
  [DllImport("kernel32.dll")] static extern IntPtr OpenProcess(uint a, bool i, int pid);
  [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr h);
  public static string Elev(int pid) { IntPtr h = OpenProcess(0x1000, false, pid); if (h == IntPtr.Zero) return "noaccess"; IntPtr t; if (!OpenProcessToken(h, 8, out t)) { CloseHandle(h); return "notoken"; } int v; int rl; bool ok = GetTokenInformation(t, 20, out v, 4, out rl); CloseHandle(t); CloseHandle(h); return ok ? (v != 0 ? "elevated" : "non-elevated") : "err"; }
}
"@
function PsList($tag) { $any = $false; Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.Name -like 'memoryserves*' } | ForEach-Object { $any = $true; Log ("{0}: {1} pid {2} {3}" -f $tag, $_.Name, $_.Id, [Tok]::Elev($_.Id)) }; if (-not $any) { Log "${tag}: no memoryserves process" } }
function Sha($f) { $fs=[IO.File]::Open($f,'Open','Read','ReadWrite'); $b = New-Object IO.MemoryStream; $fs.CopyTo($b); $fs.Dispose(); $h=[BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash($b.ToArray())) -replace '-',''; $h.ToLower() }
$LA = "$env:LOCALAPPDATA\MemoryServes"; $PD = "$env:ProgramData\Memory Serves 3"; $PDOLD = "$env:ProgramData\MemoryServes"; $LA3 = "$env:LOCALAPPDATA\Memory Serves 3"; $APP = 'C:\Program Files (x86)\MemoryServes'
switch ($Phase) {
'ps' { PsList 'ps' }
'inv' { & "$S\ms13-inventory2.ps1" -Label $Arg | Out-Null; Log "inventory $Arg" }
'tk' { & taskkill.exe /im memoryserves.exe | ForEach-Object { Log "taskkill: $_" }; Start-Sleep 6; PsList 'after taskkill' }
'logtail' { $l = Get-Content "$PD\logs\memoryserves.log" | Where-Object { $_ -notmatch 'cherrypy.access' }; foreach ($x in ($l | Select-Object -Last $(if ($Arg) { [int]$Arg } else { 12 }))) { Log "  $x" } }
'wmclose' { Add-Type -Name W -Namespace N -MemberDefinition '[DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr FindWindowW(string c,string t); [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr h,uint m,IntPtr w,IntPtr l);'; $h = [N.W]::FindWindowW('MemoryServesTray','MemoryServesTray'); Log "tray hwnd $h"; [void][N.W]::PostMessageW($h,0x10,[IntPtr]::Zero,[IntPtr]::Zero); Start-Sleep 6; PsList 'after WM_CLOSE' }
'wins' { Add-Type -TypeDefinition @'
using System; using System.Text; using System.Collections.Generic; using System.Runtime.InteropServices;
public class Wn {
  delegate bool EP(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumWindows(EP cb, IntPtr l);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  public static List<string> ForPid(uint want) {
    var r = new List<string>();
    EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p); if (p == want) { var c = new StringBuilder(256); var t = new StringBuilder(256); GetClassNameW(h, c, 256); GetWindowTextW(h, t, 256); r.Add(h.ToString() + " class=" + c + " title=" + t + " visible=" + IsWindowVisible(h)); } return true; }, IntPtr.Zero);
    return r;
  }
}
'@
$pn = $Arg; if (-not $pn) { $pn = 'memoryserves' }; foreach ($pr in (Get-Process $pn -ErrorAction SilentlyContinue)) { foreach ($w in [Wn]::ForPid($pr.Id)) { Log "$pn pid $($pr.Id) window $w" } } }
'enabletray' { $u = 'http://localhost:8765'; function Tok($h) { [regex]::Match($h, 'name="csrf_token" value="([^"]*)"').Groups[1].Value }; $g = Invoke-WebRequest "$u/users/login/" -SessionVariable sv -UseBasicParsing; $t = Tok $g.Content; Log "login token len $($t.Length)"; $null = Invoke-WebRequest "$u/users/submitlogin" -Method Post -Body @{ name = 'admin'; password = 'admin-pass'; next = '/'; csrf_token = $t } -WebSession $sv -UseBasicParsing; $h = (Invoke-WebRequest "$u/preferences" -WebSession $sv -UseBasicParsing).Content; $t = Tok $h; Log "prefs token len $($t.Length)"; $f = @{ csrf_token = $t }; foreach ($n in 'case','width','hira','systray') { $on = [regex]::IsMatch($h, 'name="' + $n + '"[^>]*checked'); Log "pref $n checked=$on"; if ($on) { $f[$n] = 'on' } }; $f['systray'] = 'on'; $r = Invoke-WebRequest "$u/editprefs" -Method Post -Body $f -WebSession $sv -UseBasicParsing; Log "editprefs status $($r.StatusCode)"; $h2 = (Invoke-WebRequest "$u/preferences" -WebSession $sv -UseBasicParsing).Content; Log ("systray now checked=" + [regex]::IsMatch($h2, 'name="systray"[^>]*checked')) }
'clean' { foreach ($d in $LA, $PD) { if (Test-Path $d) { Remove-Item $d -Recurse -Force -ErrorAction SilentlyContinue }; Log "$d exists after clean: $(Test-Path $d)" } }
'mkcustom' { $d = 'C:\CustomMS'; New-Item -ItemType Directory -Force "$d\media", "$d\templates" | Out-Null; 'my css' | Out-File "$d\media\mine.css" -Encoding ascii; 'my template' | Out-File "$d\templates\mine.html" -Encoding ascii; 'keep me' | Out-File "$d\notes.txt" -Encoding ascii; Log 'custom folder made' }
'lscustom' { foreach ($f in (Get-ChildItem 'C:\CustomMS' -Recurse -File | Where-Object { $_.FullName -notmatch '_internal' })) { Log "  $($f.FullName) $($f.Length)" }; Log "internal files: $((Get-ChildItem 'C:\CustomMS\_internal' -Recurse -File -ErrorAction SilentlyContinue | Measure-Object).Count)" }
'unincustom' { $p = Start-Process 'C:\CustomMS\unins000.exe' -ArgumentList $Arg -Wait -PassThru; Log "uninstaller exit $($p.ExitCode)"; Start-Sleep 4; PsList 'after uninstall' }
'seedms' {
    $Base = 'http://localhost:8765'; $AU = 'ms13admin'; $AP = 'Ms13-test-pass-1'
    function Api($method, $path, $body = $null, $token = $null) {
        $hd = @{}; if ($token) { $hd.Authorization = "Bearer $token" }
        $a = @{ Uri = "$Base/api/v1$path"; Method = $method; Headers = $hd; UseBasicParsing = $true }
        if ($body -ne $null) { $a.Body = ([System.Text.Encoding]::UTF8.GetBytes(($body | ConvertTo-Json -Compress))); $a.ContentType = 'application/json; charset=utf-8' }
        try { $resp = Invoke-WebRequest @a; return [pscustomobject]@{ Status = [int]$resp.StatusCode; Json = ($resp.Content | ConvertFrom-Json -ErrorAction SilentlyContinue); Raw = $resp.Content } }
        catch { $rs = $_.Exception.Response; $txt = ''; if ($rs) { $txt = (New-Object IO.StreamReader($rs.GetResponseStream())).ReadToEnd() }
            return [pscustomobject]@{ Status = [int]$rs.StatusCode; Json = $null; Raw = $txt } }
    }
    $sess = $null
    $g = Invoke-WebRequest "$Base/users/welcome" -UseBasicParsing -SessionVariable sess
    $tok = [regex]::Match($g.Content, 'name="csrf_token" value="([^"]*)"').Groups[1].Value
    try { $p = Invoke-WebRequest "$Base/users/submitwelcome" -Method Post -WebSession $sess -UseBasicParsing -Body @{ csrf_token = $tok; name = $AU; password = $AP; confirm = $AP }; Log "submitwelcome status $($p.StatusCode)" } catch { Log "submitwelcome: $($_.Exception.Message)" }
    $tk = (Api POST '/login' @{ username = $AU; password = $AP }).Json.token; Log "token present: $([bool]$tk)"
    $m = Api POST '/memories' @{ name = 'MS13 EN-ES'; memtype = 'm'; source_language = 'English'; target_language = 'Spanish'; creator = $AU } $tk
    Log "create memory: $($m.Status)"; $mid = $m.Json.id
    foreach ($pair in @(@('This line was registered in the log', 'Esta linea fue registrada en el registro'), @('Open the registered document', 'Abra el documento registrado'), @('Check the first line', 'Revise la primera linea'))) {
        $a = Api POST "/memories/$mid/records" @{ source = $pair[0]; trans = $pair[1] } $tk; Log "add record: $($a.Status)"
    }
    Log "memory id $mid"
}
'fxprefs' {
    Get-Process Felix -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 2
    $pf = "$env:LOCALAPPDATA\Felix\prefs\felix_prefs.fprefx"
    $t = [IO.File]::ReadAllText($pf)
    Log "prefs length $($t.Length); history/mem lines: $(([regex]::Matches($t, '8765[^<]*')).Count)"
    foreach ($m in [regex]::Matches($t, '[^>]*8765[^<]*')) { Log "  $($m.Value)" }
    $t = $t.Replace('<load_prev_mem_on_startup>false</load_prev_mem_on_startup>','<load_prev_mem_on_startup>true</load_prev_mem_on_startup>')
    [IO.File]::WriteAllText($pf, $t, (New-Object Text.UTF8Encoding($false)))
    Select-String -Path $pf -Pattern 'load_prev_mem' | ForEach-Object { Log $_.Line.Trim() }
}
'accesstail' {
    $l = Get-Content "$PD\logs\memoryserves.log" | Where-Object { $_ -match 'cherrypy.access' -and $_ -match '/api/v1' }
    foreach ($x in ($l | Select-Object -Last $(if ($Arg) { [int]$Arg } else { 15 }))) { Log ("  " + ($x -replace '^(\S+ \S+) INFO cherrypy.access.\d+ ', '$1 ' -replace ' "" "Mozilla.*$', '' -replace ' "" "[^"]*"$', '')) }
}
'getfx' { Copy-Item "$env:LOCALAPPDATA\Felix\logs\felix.log" "$R\$Arg-felix.log" -Force; Copy-Item "$env:LOCALAPPDATA\Felix\prefs\felix_prefs.fprefx" "$R\$Arg-prefs.fprefx" -Force; Get-Content "$R\$Arg-felix.log" -Tail 30 | ForEach-Object { Log $_ }; Get-Process Felix -ErrorAction SilentlyContinue | ForEach-Object { Log "Felix running $($_.Id)" } }
'manual' {
    $md = "$APP\_internal\manual"
    foreach ($f in (Get-ChildItem $md -Recurse -File -Filter *.html -ErrorAction SilentlyContinue)) { Log "manual page: $($f.FullName.Substring($md.Length)) $($f.Length)" }
}
'fw' { & netsh.exe advfirewall firewall show rule name="Memory Serves" | ForEach-Object { Log $_ } }
'pagetext' {
    $f = Get-ChildItem "$APP\_internal\manual" -Recurse -File -Filter $Arg | Select-Object -First 1
    $h = [IO.File]::ReadAllText($f.FullName)
    $h = [regex]::Replace($h, '(?s)<(script|style).*?</\1>', ''); $h = [regex]::Replace($h, '<[^>]+>', ' '); $h = [System.Net.WebUtility]::HtmlDecode($h); $h = [regex]::Replace($h, '\s+', ' ')
    [IO.File]::WriteAllText("$R\pagetext-$Arg.txt", $h, (New-Object Text.UTF8Encoding($false))); Log "$($f.FullName) text length $($h.Length)"
}
'findfile' { foreach ($f in (Get-ChildItem 'C:\Program Files' -Recurse -File -Filter $Arg -ErrorAction SilentlyContinue)) { Log "found $($f.FullName) $($f.Length)" }; foreach ($f in (Get-ChildItem 'C:\Program Files (x86)' -Recurse -File -Filter $Arg -ErrorAction SilentlyContinue)) { Log "found $($f.FullName) $($f.Length)" } }
'startcli' { Start-Process "$APP\memoryserves-cli.exe" -ArgumentList 'serve --no-browser' -WindowStyle Hidden; Start-Sleep 12; PsList 'startcli' }
'hashvm' { foreach ($n in 'MemoryServes-Setup-3.0.0-review.exe','Felix_Setup_3.0.2-ms13build-fb2.exe','MemoryServes_Setup_2.1.3.exe') { Log ("{0} {1}" -f $n, (Sha "$S\$n")) } }
'prep21' {
    Run-Inst "$S\MemoryServes_Setup_2.1.3.exe" 'v-install-213'
    New-Item -ItemType Directory -Force "$LA\data" | Out-Null
    Copy-Item "$S\fixtures\v2-pickle\data.pk" "$LA\data\data.pk" -Force; Copy-Item "$S\fixtures\v2-pickle\prefs.pickle" "$LA\data\prefs.pickle" -Force
    $c = Get-Content "$LA\settings.cfg"; Log "default settings.cfg: $($c -join ' | ')"
    $c = $c -replace 'max_matches=\d+', 'max_matches=25'; Set-Content "$LA\settings.cfg" $c -Encoding ascii
    Get-Content "$LA\settings.cfg" | ForEach-Object { Log "settings.cfg now: $_" }
}
'dirs' { foreach ($d in $PD, $PDOLD, $LA, $LA3) { Log ("{0} exists: {1}" -f $d, (Test-Path $d)) }; Get-ChildItem $LA3 -Recurse -File -ErrorAction SilentlyContinue | ForEach-Object { Log ("LA3 {0} {1}" -f $_.FullName.Substring($LA3.Length), $_.Length) } }
'prefsfix' { Get-Process memoryserves* -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 3; Copy-Item "$S\fixtures\v2-realfolder\prefs.pickle" "$LA\data\prefs.pickle" -Force; Log ("prefs.pickle sha " + (Sha "$LA\data\prefs.pickle")); Start-Process "$APP\memoryserves.exe"; Start-Sleep 15; PsList 'restarted 2.1.3' }
'hostchk' {
    $cn = $env:COMPUTERNAME; Log "computer name $cn; dns suffix '$([Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().DomainName)'"
    foreach ($h in "localhost:8765","127.0.0.1:8765","10.0.2.15:8765","${cn}:8765","$($cn.ToLower()):8765","$cn.local:8765","rebind.example","rebind.example:8765","[::1]:8765") {
        $o = & curl.exe -s -m 8 -o - -w " [HTTP %{http_code}]" -H "Host: $h" "http://127.0.0.1:8765/api/v1/info" 2>&1; Log ("Host: {0} -> {1}" -f $h, ($o -replace '\s+',' '))
    }
    foreach ($u in "http://localhost:8765/api/v1/info","http://10.0.2.15:8765/api/v1/info","http://${cn}:8765/api/v1/info") { $o = & curl.exe -s -m 8 -w " [HTTP %{http_code}]" $u 2>&1; Log ("GET {0} -> {1}" -f $u, ($o -replace '\s+',' ')) }
}
'netprof' { Get-NetConnectionProfile | ForEach-Object { Log "profile $($_.Name) category $($_.NetworkCategory)" }; if ($Arg) { Get-NetConnectionProfile | Set-NetConnectionProfile -NetworkCategory $Arg; Get-NetConnectionProfile | ForEach-Object { Log "profile now $($_.Name) category $($_.NetworkCategory)" } } }
'permset' {
    $u = 'http://localhost:8765'
    function Tok($x) { [regex]::Match($x, 'name="csrf_token" value="([^"]*)"').Groups[1].Value }
    $g = Invoke-WebRequest "$u/users/login/" -SessionVariable sv -UseBasicParsing; $t = Tok $g.Content
    $null = Invoke-WebRequest "$u/users/submitlogin" -Method Post -Body @{ name = 'admin'; password = 'admin-pass'; next = '/'; csrf_token = $t } -WebSession $sv -UseBasicParsing
    $h = (Invoke-WebRequest "$u/users/permissions/" -WebSession $sv -UseBasicParsing).Content; $t = Tok $h
    $f = @{ csrf_token = $t }; $names = [regex]::Matches($h, 'name="([a-z]+\.[a-z_]+)"\s*(checked)?')
    foreach ($m in $names) { if ($m.Groups[2].Success) { $f[$m.Groups[1].Value] = 'on' } }
    Log ("checked now: " + (($f.Keys | Where-Object { $_ -ne 'csrf_token' } | Sort-Object) -join ' '))
    if ($Arg -eq 'on') { $f['anon.site_admin'] = 'on' } elseif ($Arg -eq 'off') { $f.Remove('anon.site_admin') }
    if ($Arg) { $r2 = Invoke-WebRequest "$u/users/submitpermissions/" -Method Post -Body $f -WebSession $sv -UseBasicParsing; Log "submitpermissions status $($r2.StatusCode)" }
    $anon = (Invoke-WebRequest "$u/" -UseBasicParsing).Content
    Log ("home page (anonymous): banner id present=" + ($anon -match 'anon-admin-warning') + "; import-note text present=" + ($anon -match 'gave anonymous'))
    $anon | Out-File "$R\home-after-perm-$Arg.html" -Encoding utf8
    $adm = (Invoke-WebRequest "$u/admin/" -WebSession $sv -UseBasicParsing).Content; Log ("admin page: banner present=" + ($adm -match 'anon-admin-warning'))
    $pp = (Invoke-WebRequest "$u/users/permissions/" -WebSession $sv -UseBasicParsing).Content; Log ("permissions page: banner present=" + ($pp -match 'anon-admin-warning') + "; anon.site_admin checked=" + [regex]::IsMatch($pp, 'name="anon.site_admin"\s*checked'))
}
'tokrev' {
    $u = 'http://localhost:8765'
    function Tok($x) { [regex]::Match($x, 'name="csrf_token" value="([^"]*)"').Groups[1].Value }
    function Api($cred, $tok) { $tf = "$env:TEMP\tk.json"; if ($cred) { [IO.File]::WriteAllText($tf, $cred) ; $o = & curl.exe -s -w " HTTP=%{http_code}" -X POST -H "Content-Type: application/json" --data-binary "@$tf" "$u/api/v1/login" } else { $o = & curl.exe -s -w " HTTP=%{http_code}" -H "Authorization: Bearer $tok" "$u/api/v1/info" }; return $o }
    $o = Api '{"username":"taro","password":"taro-pass"}' $null; Log "login taro: $o"
    $tok = [regex]::Match($o, '"token":\s*"([^"]+)"').Groups[1].Value; Log "token len $($tok.Length)"
    Log ("old token before change: " + (Api $null $tok))
    $g = Invoke-WebRequest "$u/users/login/" -SessionVariable sv -UseBasicParsing; $t = Tok $g.Content
    $null = Invoke-WebRequest "$u/users/submitlogin" -Method Post -Body @{ name = 'admin'; password = 'admin-pass'; next = '/'; csrf_token = $t } -WebSession $sv -UseBasicParsing
    $h = (Invoke-WebRequest "$u/users/edit/2" -WebSession $sv -UseBasicParsing).Content; $t = Tok $h
    $rsp = Invoke-WebRequest "$u/users/submitedit" -Method Post -Body @{ csrf_token = $t; userid = '2'; name = 'taro'; password = 'taro-new-pass'; confirm = 'taro-new-pass' } -WebSession $sv -UseBasicParsing; Log "submitedit status $($rsp.StatusCode)"
    Log ("old token after password change: " + (Api $null $tok))
    Log ("old password login: " + (Api '{"username":"taro","password":"taro-pass"}' $null))
    $o2 = Api '{"username":"taro","password":"taro-new-pass"}' $null; Log "new password login: $o2"
    $tok2 = [regex]::Match($o2, '"token":\s*"([^"]+)"').Groups[1].Value; Log ("new token works: " + (Api $null $tok2))
}
'tokrev2' {
    $u = 'http://localhost:8765'
    function Tok($x) { [regex]::Match($x, 'name="csrf_token" value="([^"]*)"').Groups[1].Value }
    function Login($pw) { $tf = "$env:TEMP\tk.json"; [IO.File]::WriteAllText($tf, '{"username":"taro","password":"' + $pw + '"}'); $o = & curl.exe -s -X POST -H "Content-Type: application/json" --data-binary "@$tf" "$u/api/v1/login"; return [regex]::Match($o, '"token":\s*"([^"]+)"').Groups[1].Value }
    function Get2($path, $tok) { return (& curl.exe -s -o NUL -w "HTTP=%{http_code}" -H "Authorization: Bearer $tok" "$u$path") }
    $tk = Login 'taro-new-pass'; Log "token A len $($tk.Length)"
    foreach ($pa in '/api/v1/info', '/api/v1/memories') { Log ("$pa with garbage token: " + (Get2 $pa 'garbage')); Log ("$pa with token A before change: " + (Get2 $pa $tk)) }
    $g = Invoke-WebRequest "$u/users/login/" -SessionVariable sv -UseBasicParsing; $t = Tok $g.Content
    $null = Invoke-WebRequest "$u/users/submitlogin" -Method Post -Body @{ name = 'admin'; password = 'admin-pass'; next = '/'; csrf_token = $t } -WebSession $sv -UseBasicParsing
    $h = (Invoke-WebRequest "$u/users/edit/2" -WebSession $sv -UseBasicParsing).Content; $t = Tok $h
    $rsp = Invoke-WebRequest "$u/users/submitedit" -Method Post -Body @{ csrf_token = $t; userid = '2'; name = 'taro'; password = 'taro-pass'; confirm = 'taro-pass' } -WebSession $sv -UseBasicParsing; Log "submitedit status $($rsp.StatusCode)"
    foreach ($pa in '/api/v1/info', '/api/v1/memories') { Log ("$pa with token A after change: " + (Get2 $pa $tk)) }
    $tk2 = Login 'taro-pass'; Log ("token B (new login) len $($tk2.Length); /memories: " + (Get2 '/api/v1/memories' $tk2))
}
'rb21' {
    $aside = "$env:TEMP\settings.cfg.aside"; Copy-Item "$LA\settings.cfg" $aside -Force; Log ("copied aside: " + ((Get-Content $aside) -join ' | '))
    Run-Inst "$S\MemoryServes_Setup_2.1.3.exe" 'v6-reinstall-213'
    Log ("after reinstall settings.cfg: " + ((Get-Content "$LA\settings.cfg") -join ' | '))
    Copy-Item $aside "$LA\settings.cfg" -Force
    Log ("after copy back settings.cfg: " + ((Get-Content "$LA\settings.cfg") -join ' | ') + " sha " + (Sha "$LA\settings.cfg"))
    foreach ($f in 'data\data.pk','data\data.db','data\prefs.pickle') { if (Test-Path "$LA\$f") { Log ("$f sha " + (Sha "$LA\$f")) } else { Log "$f ABSENT" } }
    Log ("ProgramData\MemoryServes exists: " + (Test-Path $PDOLD))
}
'kill' { Get-Process memoryserves* -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 2; PsList 'after kill' }
'inst' { $a = $Arg -split '\|'; Run-Inst "$S\$($a[0])" $a[1] $a[2]; Start-Sleep 5; PsList 'after install'; Unin }
'startns' { if (-not $Arg) { $Arg = "$APP\memoryserves.exe" }; Start-Process explorer.exe -ArgumentList "`"$Arg`""; Start-Sleep 20; PsList 'startns' }
'startel' { if (-not $Arg) { $Arg = "$APP\memoryserves.exe" }; Start-Process $Arg; Start-Sleep 20; PsList 'startel' }
'unin' { $u = "$APP\unins000.exe"; $p = Start-Process $u -ArgumentList $Arg -Wait -PassThru; Log "uninstaller exit $($p.ExitCode)"; Start-Sleep 4; PsList 'after uninstall'; Unin
    Log "app folder exists: $(Test-Path $APP)"; if (Test-Path $APP) { Get-ChildItem $APP -Recurse -File | ForEach-Object { Log ("  left {0} {1}" -f $_.FullName, $_.Length) } } }
'hashes' {
    foreach ($f in 'settings.cfg','data\data.pk','data\prefs.pickle','data\data.db') { if (Test-Path "$LA\$f") { Log ("sha256 {0} {1}" -f $f, (Sha "$LA\$f")) } else { Log "missing $LA\$f" } }
    if (Test-Path "$LA\settings.cfg") { Get-Content "$LA\settings.cfg" | ForEach-Object { Log "settings.cfg: $_" } }
    Log ("2x-backup exists: " + (Test-Path "$PD\settings.cfg.2x-backup")); Log ("LA media exists: " + (Test-Path "$LA\media") + " modules: " + (Test-Path "$LA\modules") + " templates: " + (Test-Path "$LA\templates"))
    Get-ChildItem $PD -Recurse -File -ErrorAction SilentlyContinue | ForEach-Object { Log ("PD {0} {1}" -f $_.FullName.Substring($PD.Length), $_.Length) }
    Log ("ProgramData\MemoryServes exists: " + (Test-Path $PD))
    Log ("firewall: " + ((netsh advfirewall firewall show rule name="Memory Serves" | Out-String) -replace '\s+',' '))
    Get-ChildItem "$PD\logs" -ErrorAction SilentlyContinue | ForEach-Object { Log "== $($_.Name)"; Get-Content $_.FullName -Tail 25 | ForEach-Object { Log ("  " + $_) } }
}
}
"PHASE $Phase DONE" | Out-File "$R\$Phase.done"
