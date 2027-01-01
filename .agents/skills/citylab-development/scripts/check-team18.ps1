[CmdletBinding()]
param(
    [string]$Team = "team18",
    [string]$RepositoryRoot = "",
    [switch]$PackPhase2
)

$ErrorActionPreference = "Stop"

function Find-RepositoryRoot {
    param([string]$StartPath)

    $candidate = (Resolve-Path -LiteralPath $StartPath).Path
    while ($true) {
        $toolPath = Join-Path $candidate "tools/citylab.py"
        $teamsPath = Join-Path $candidate "teams"
        if ((Test-Path -LiteralPath $toolPath -PathType Leaf) -and
            (Test-Path -LiteralPath $teamsPath -PathType Container)) {
            return $candidate
        }

        $parent = Split-Path -Parent $candidate
        if ([string]::IsNullOrWhiteSpace($parent) -or $parent -eq $candidate) {
            break
        }
        $candidate = $parent
    }

    throw "Could not find repository root (expected tools/citylab.py and teams/). Run this script from inside the repository or pass -RepositoryRoot."
}

function Invoke-CityLabCommand {
    param(
        [Parameter(Mandatory = $true)][string]$Label,
        [Parameter(Mandatory = $true)][string[]]$Arguments
    )

    Write-Host "`n=== $Label ===" -ForegroundColor Cyan
    Write-Host ("Command: {0} {1}" -f $script:PythonLauncher, ($Arguments -join " ")) -ForegroundColor DarkGray

    $rawOutput = @(& $script:PythonLauncher @Arguments 2>&1)
    $exitCode = $LASTEXITCODE
    $outputText = ($rawOutput | ForEach-Object { $_.ToString() }) -join [Environment]::NewLine

    # Print only useful summary lines. If the CLI wording changes, show the tail
    # rather than silently presenting an empty or misleading summary.
    $summaryLines = @($rawOutput | ForEach-Object { $_.ToString() } | Where-Object {
        $_ -match '(?i)result|\bpass\b|\bfail\b|warning|error|lint|vertex|moving geometry|frame.?time|collider|gate|folder size|average|draw time|package|dist[/\\]'
    })

    if ($summaryLines.Count -gt 0) {
        $summaryLines | ForEach-Object { Write-Host $_ }
    }
    elseif ($rawOutput.Count -gt 0) {
        Write-Host "No recognized summary fields; last output lines:"
        $rawOutput | Select-Object -Last 18 | ForEach-Object { Write-Host $_ }
    }
    else {
        Write-Host "The command produced no text output."
    }

    Write-Host "Exit code: $exitCode"

    [pscustomobject]@{
        Label      = $Label
        ExitCode   = $exitCode
        OutputText = $outputText
    }
}

try {
    if ([string]::IsNullOrWhiteSpace($RepositoryRoot)) {
        $root = Find-RepositoryRoot -StartPath (Get-Location).Path
    }
    else {
        $root = Find-RepositoryRoot -StartPath $RepositoryRoot
    }

    $teamPath = Join-Path $root "teams/$Team"
    if (-not (Test-Path -LiteralPath $teamPath -PathType Container)) {
        throw "Team directory not found: $teamPath"
    }

    # Prefer the Windows Python launcher used by the course instructions.
    $pyCommand = Get-Command "py" -ErrorAction SilentlyContinue
    if ($null -ne $pyCommand) {
        $script:PythonLauncher = $pyCommand.Source
    }
    else {
        $python3Command = Get-Command "python3" -ErrorAction SilentlyContinue
        if ($null -ne $python3Command) {
            $script:PythonLauncher = $python3Command.Source
        }
        else {
            $pythonCommand = Get-Command "python" -ErrorAction SilentlyContinue
            if ($null -eq $pythonCommand) {
                throw "Python launcher not found. Install/configure 'py', 'python3', or 'python'."
            }
            $script:PythonLauncher = $pythonCommand.Source
        }
    }

    Write-Host "CityLab Team Check" -ForegroundColor Green
    Write-Host "Repository: $root"
    Write-Host "Team:       $Team"
    Write-Host "Python:     $script:PythonLauncher"

    Push-Location $root
    try {
        $check = Invoke-CityLabCommand -Label "CityLab check" -Arguments @("tools/citylab.py", "check", $Team)
        $lint = Invoke-CityLabCommand -Label "CityLab lint" -Arguments @("tools/citylab.py", "lint", $Team)

        $checkFailedText = $check.OutputText -match '(?im)^\s*result\s*:\s*FAIL\b' -or
                           $check.OutputText -match '(?im)^\s*\d+\s+failed\b' -and
                           $check.OutputText -notmatch '(?im)^\s*0\s+failed\b'
        $lintErrorText = $lint.OutputText -match '(?i)\b[1-9]\d*\s+lint\s+errors?\b' -or
                         $lint.OutputText -match '(?i)\b[1-9]\d*\s+errors?\b'

        $overallPass = ($check.ExitCode -eq 0) -and (-not $checkFailedText) -and
                       ($lint.ExitCode -eq 0) -and (-not $lintErrorText)

        Write-Host "`n=== Compact result ===" -ForegroundColor Cyan
        if ($overallPass) {
            Write-Host "CHECK/LINT COMMANDS: PASS (review warnings and the detailed output above)." -ForegroundColor Green
        }
        else {
            Write-Host "CHECK/LINT COMMANDS: NEED REVIEW." -ForegroundColor Red
            Write-Host "Check exit code: $($check.ExitCode); lint exit code: $($lint.ExitCode)."
            if ($checkFailedText) { Write-Host "The check output contains a FAIL indication." -ForegroundColor Red }
            if ($lintErrorText) { Write-Host "The lint output appears to contain an error count." -ForegroundColor Red }
        }

        if ($PackPhase2) {
            $pack = Invoke-CityLabCommand -Label "Package Phase 2" -Arguments @("tools/citylab.py", "pack", $Team, "--phase", "2")
            $distPath = Join-Path $root "dist"
            if (Test-Path -LiteralPath $distPath -PathType Container) {
                $recentPackages = @(Get-ChildItem -LiteralPath $distPath -File -Filter "*.zip" |
                    Sort-Object LastWriteTime -Descending | Select-Object -First 5)
                if ($recentPackages.Count -gt 0) {
                    Write-Host "Recent ZIP files in dist/:" -ForegroundColor DarkGray
                    $recentPackages | ForEach-Object {
                        Write-Host ("  {0} ({1:N2} MB; {2})" -f $_.Name, ($_.Length / 1MB), $_.LastWriteTime)
                    }
                }
                else {
                    Write-Host "No ZIP file was found in dist/. Verify the packaging output." -ForegroundColor Yellow
                }
            }
            else {
                Write-Host "dist/ was not found. Verify the packaging output." -ForegroundColor Yellow
            }

            if ($pack.ExitCode -ne 0) { $overallPass = $false }
        }

        if (-not $overallPass) {
            exit 1
        }
    }
    finally {
        Pop-Location
    }
}
catch {
    Write-Error $_
    exit 1
}
