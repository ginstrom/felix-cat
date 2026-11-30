# Helpers shared by the QA scripts. Dot-source it; it does nothing by itself.

# Run a console program and return its exit code.
function Invoke-NativeTool([string]$Exe, [string[]]$Arguments) {
    & $Exe @Arguments 2>$null | Out-Null
    $LASTEXITCODE
}
