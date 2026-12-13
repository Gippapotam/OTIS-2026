param(
    [Parameter(Mandatory = $true)][string]$BuildDirectory,
    [int]$TestExitCode,
    [int]$CoverageExitCode
)

$ErrorActionPreference = 'Stop'
$summaryExit = 0
$testReport = Join-Path $BuildDirectory 'test-results.xml'
$coverageReport = Join-Path $BuildDirectory 'coverage.xml'

Write-Host ''
Write-Host '=== Tests and coverage summary ==='

try {
    if ($env:OTIS_TEST_REPORT_READY -ne '1') {
        throw 'A fresh test report is unavailable.'
    }
    $testXml = [xml](Get-Content -LiteralPath $testReport -Raw)
    $cases = $testXml.SelectNodes('//testcase')
    if ($cases.Count -eq 0) {
        throw 'No test cases were recorded.'
    }
    $failed = $testXml.SelectNodes('//testcase[failure or error]').Count
    $skipped = $testXml.SelectNodes('//testcase[not(failure or error) and (skipped or @status="notrun" or @status="disabled")]').Count
    $passed = $cases.Count - $failed - $skipped
    Write-Host ('Tests: {0} total, {1} passed, {2} failed, {3} skipped (CTest exit {4})' -f
        $cases.Count, $passed, $failed, $skipped, $TestExitCode)
    Write-Host "Test report: $testReport"
} catch {
    Write-Host ('Tests: summary unavailable (CTest exit {0}). {1}' -f $TestExitCode, $_.Exception.Message)
    $summaryExit = 1
}

try {
    if ($env:OTIS_COVERAGE_REPORT_READY -ne '1') {
        throw 'A fresh coverage report is unavailable.'
    }
    $coverageXml = [xml](Get-Content -LiteralPath $coverageReport -Raw)
    $coverage = $coverageXml.DocumentElement
    $total = [int]$coverage.GetAttribute('lines-valid')
    $covered = [int]$coverage.GetAttribute('lines-covered')
    $files = $coverage.SelectNodes('packages/package/classes/class') | Group-Object { $_.GetAttribute('filename') }
    if ($total -le 0 -or $covered -lt 0 -or $covered -gt $total -or -not $files) {
        throw 'No valid source line counts were reported.'
    }

    Write-Host ('Line coverage: {0}/{1} ({2:P2}), {3} uncovered, {4} source files' -f
        $covered, $total, ($covered / $total), ($total - $covered), @($files).Count)
    Write-Host 'Scope: laboratory sources included in ii03010_task_02_tests.exe.'
    foreach ($file in ($files | Sort-Object Name)) {
        $lines = @($file.Group | ForEach-Object { $_.SelectNodes('lines/line') })
        if ($lines.Count -eq 0) {
            continue
        }
        $missed = @($lines | Where-Object { [int]$_.GetAttribute('hits') -eq 0 })
        $hit = $lines.Count - $missed.Count
        Write-Host ('  {0}: {1}/{2} ({3:P2}), {4} uncovered' -f
            (Split-Path -Leaf $file.Name), $hit, $lines.Count, ($hit / $lines.Count), $missed.Count)
        if ($missed.Count -gt 0) {
            $numbers = $missed | ForEach-Object { [int]$_.GetAttribute('number') } | Sort-Object -Unique
            Write-Host ('    Uncovered line numbers: {0}' -f ($numbers -join ', '))
        }
    }
    Write-Host "Coverage report: $coverageReport"
    if ($CoverageExitCode -ne 0) {
        Write-Host "Coverage command exit: $CoverageExitCode"
    }
} catch {
    Write-Host ('Coverage: summary unavailable (coverage stage exit {0}). {1}' -f
        $CoverageExitCode, $_.Exception.Message)
    $summaryExit = 1
}

exit $summaryExit
