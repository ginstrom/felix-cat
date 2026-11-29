param([Parameter(Mandatory=$true)][string]$Exe,
      [string]$Filter = "TestPerfLoad",
      [int]$Runs = 3,
      [double]$MaxCpu = 30,
      [string]$Out = "$env:TEMP\felix-perf-timings.csv")

# Runs the TestPerfLoad timing suite (Felix\perf_load_test.cpp) $Runs times in a
# Testing-type Felix.exe and prints the median per case. Before each run it waits
# until total CPU load is under $MaxCpu percent (other builds skew timings) and
# records the load it saw.
#
#   powershell -ExecutionPolicy Bypass -File tools\perf\run-perf.ps1 -Exe Felix\TestingOpt\Felix.exe

$Exe = [IO.Path]::GetFullPath($Exe)
if (Test-Path $Out) { Remove-Item $Out }
$env:FELIX_PERF_OUT = $Out
$env:BOOST_TEST_RUN_FILTERS = $Filter
$loads = @()
for ($r = 1; $r -le $Runs; $r++) {
    for ($wait = 0; $wait -lt 60; $wait++) {
        $cpu = (Get-Counter '\Processor(_Total)\% Processor Time' -SampleInterval 2 -MaxSamples 2).CounterSamples |
            Measure-Object CookedValue -Average | ForEach-Object Average
        if ($cpu -lt $MaxCpu) { break }
        Start-Sleep -Seconds 10
    }
    $loads += [math]::Round($cpu)
    $p = Start-Process -FilePath $Exe -WorkingDirectory (Split-Path $Exe) -PassThru -Wait `
        -RedirectStandardError "$Out.run$r.txt"
    "run $r : exit $($p.ExitCode), CPU before run $([math]::Round($cpu))%"
}
Remove-Item Env:BOOST_TEST_RUN_FILTERS, Env:FELIX_PERF_OUT

Import-Csv $Out -Header Case, Records, Ms | Group-Object Case, Records | ForEach-Object {
    $ms = $_.Group | ForEach-Object { [double]$_.Ms } | Sort-Object
    [pscustomobject]@{
        Case = $_.Group[0].Case; Records = [int]$_.Group[0].Records
        MedianMs = $ms[[math]::Floor(($ms.Count - 1) / 2)]
        AllMs = ($ms -join ' / ')
    }
} | Sort-Object Case, Records | Format-Table -AutoSize
"CPU load before each run (%): $($loads -join ', ')"
