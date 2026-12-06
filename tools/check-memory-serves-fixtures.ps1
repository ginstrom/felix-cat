param([string]$Repo = 'ginstrom/memory-serves',
      [string]$LocalRepo,
      [string]$Vendored = "$PSScriptRoot\..\TestData\memory_serves\v1")

# Drift check for the vendored Memory Serves contract (TestData\memory_serves\v1).
#
#   powershell -ExecutionPolicy Bypass -File tools\check-memory-serves-fixtures.ps1 -LocalRepo ..\memory-serves
#   powershell -ExecutionPolicy Bypass -File tools\check-memory-serves-fixtures.ps1 -Repo ginstrom/memory-serves
#
# Reads the tag from PINNED_VERSION.txt, takes fixtures/contract/ and
# fixtures/scoring/vectors.json as they are at that tag in the server repo, and
# compares them (SHA-256 of the bytes) with the vendored copy in both
# directions: a missing, extra or changed file is a difference. Prints each
# difference and exits 1 if there is any; otherwise prints "fixtures match <tag>"
# and exits 0.
#
# Where the server files come from:
#   -LocalRepo <path>  the git repo at <path>, read in place with git ls-tree / git show.
#   otherwise          an empty bare repo in a temp folder (removed afterwards) that
#                      fetches only refs/tags/<tag>, depth 1, from
#                      https://github.com/<Repo>.git. Needs git, and git credentials
#                      if the repo is private.
# Both ways read refs/tags/<tag>, never a bare <tag>, which a branch of the same
# name could make ambiguous.
# Compared: every file under fixtures/contract/ (except .gitkeep), and only
# fixtures/scoring/vectors.json from fixtures/scoring/ (its README.md is
# deliberately not vendored). A stray file under contract/ is drift.
# The files are read from git objects, never from a working tree, so
# core.autocrlf and .gitattributes can't change the bytes compared.
# No side effects on either repo. Runs under Windows PowerShell 5.1 and pwsh.

$ErrorActionPreference = 'Stop'

function Invoke-GitBytes([string[]]$GitArgs) {
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = 'git'
    # Quote each argument for the Win32 command line.
    $psi.Arguments = ($GitArgs | ForEach-Object { '"' + ($_ -replace '"', '\"') + '"' }) -join ' '
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $psi.UseShellExecute = $false
    $psi.CreateNoWindow = $true
    $proc = [System.Diagnostics.Process]::Start($psi)
    $errTask = $proc.StandardError.ReadToEndAsync()
    $ms = New-Object System.IO.MemoryStream
    $proc.StandardOutput.BaseStream.CopyTo($ms)
    $proc.WaitForExit()
    if ($proc.ExitCode -ne 0) {
        throw "git $($GitArgs -join ' ') failed ($($proc.ExitCode)): $($errTask.Result.Trim())"
    }
    , $ms.ToArray()
}

function Get-Sha256([byte[]]$Bytes) {
    $sha = [System.Security.Cryptography.SHA256]::Create()
    try { ([BitConverter]::ToString($sha.ComputeHash($Bytes))) -replace '-', '' } finally { $sha.Dispose() }
}

$Vendored = [IO.Path]::GetFullPath($Vendored)
$pinFile = Join-Path $Vendored 'PINNED_VERSION.txt'
if (-not (Test-Path -LiteralPath $pinFile)) { Write-Host "missing: $pinFile"; exit 1 }
$tag = (Get-Content -LiteralPath $pinFile -Raw).Trim()
if (-not $tag) { Write-Host "empty: $pinFile"; exit 1 }

$tempDir = $null
try {
    if ($LocalRepo) {
        $gitDir = [IO.Path]::GetFullPath($LocalRepo)
    } else {
        $tempDir = Join-Path ([IO.Path]::GetTempPath()) ('ms-fixtures-' + [Guid]::NewGuid().ToString('N'))
        $url = "https://github.com/$Repo.git"
        $null = Invoke-GitBytes @('init', '--quiet', '--bare', $tempDir)
        $null = Invoke-GitBytes @('-C', $tempDir, 'fetch', '--quiet', '--depth', '1', $url, "refs/tags/${tag}:refs/tags/${tag}")
        $gitDir = $tempDir
    }

    # Server side: relative name (under the vendored folder) -> SHA-256.
    $ref = "refs/tags/$tag"
    $server = @{}
    foreach ($root in 'fixtures/contract', 'fixtures/scoring/vectors.json') {
        $listing = [Text.Encoding]::UTF8.GetString((Invoke-GitBytes @('-C', $gitDir, 'ls-tree', '-r', '--name-only', '-z', $ref, '--', $root)))
        foreach ($path in ($listing -split "`0" | Where-Object { $_ })) {
            if ($path -eq 'fixtures/contract/.gitkeep') { continue }
            $rel = $path.Substring('fixtures/'.Length)
            $server[$rel] = Get-Sha256 (Invoke-GitBytes @('-C', $gitDir, 'show', "${ref}:$path"))
        }
    }
    if ($server.Count -eq 0) { Write-Host "no fixtures found at tag $tag"; exit 1 }

    # Vendored side.
    $local = @{}
    foreach ($sub in 'contract', 'scoring') {
        $dir = Join-Path $Vendored $sub
        if (-not (Test-Path -LiteralPath $dir)) { continue }
        foreach ($f in Get-ChildItem -LiteralPath $dir -Recurse -File) {
            if ($f.Name -eq '.gitkeep') { continue }
            $rel = $f.FullName.Substring($Vendored.Length).TrimStart('\', '/') -replace '\\', '/'
            $local[$rel] = Get-Sha256 ([IO.File]::ReadAllBytes($f.FullName))
        }
    }

    $differences = @()
    foreach ($rel in ($server.Keys | Sort-Object)) {
        if (-not $local.ContainsKey($rel)) { $differences += "missing from the copy: $rel" }
        elseif ($local[$rel] -ne $server[$rel]) { $differences += "changed: $rel" }
    }
    foreach ($rel in ($local.Keys | Sort-Object)) {
        if (-not $server.ContainsKey($rel)) { $differences += "extra in the copy (not in $tag): $rel" }
    }

    if ($differences.Count -gt 0) {
        $differences | ForEach-Object { Write-Host $_ }
        Write-Host "fixtures differ from $tag ($($differences.Count) difference(s))"
        exit 1
    }
    Write-Host "fixtures match $tag"
    exit 0
}
finally {
    if ($tempDir -and (Test-Path -LiteralPath $tempDir)) { Remove-Item -LiteralPath $tempDir -Recurse -Force -ErrorAction SilentlyContinue }
}
