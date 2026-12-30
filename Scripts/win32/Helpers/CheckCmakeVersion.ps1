# Outputs True if the cmake found in PATH is at least the given version, False otherwise.
# Usage: .\CheckCmakeVersion.ps1 4.2.0

param(
    [Parameter(Mandatory = $true)]
    [version]$MinimumVersion
)

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    exit 1
}

$output = cmake --version | Out-String

if ($output -notmatch 'cmake version (\d+\.\d+\.\d+)') {
    exit 1
}

if ([version]$Matches[1] -ge $MinimumVersion) { exit 0 } else { exit 1 }
