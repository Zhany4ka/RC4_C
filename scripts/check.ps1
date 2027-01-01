# Compile and run the C tests, the demo, the CLI and the Python CLI tests.
$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root 'out'
New-Item -ItemType Directory -Force -Path $out | Out-Null
$suffix = if ($env:OS -eq 'Windows_NT') { '.exe' } else { '' }

$compiler = $env:CC
if (-not $compiler) {
    foreach ($candidate in @('zig', 'gcc', 'clang', 'cc')) {
        $command = Get-Command $candidate -ErrorAction SilentlyContinue
        if ($command) {
            $compiler = $command.Source
            break
        }
    }
}
if (-not $compiler) {
    Write-Error 'No C compiler found. Set CC (for example CC=/path/to/zig) and retry.'
    exit 1
}

$compilerArgs = @()
if ([System.IO.Path]::GetFileNameWithoutExtension($compiler) -eq 'zig') {
    $compilerArgs = @('cc')
}

$common = @(
    '-std=c17', '-O2', '-Wall', '-Wextra', '-Wpedantic', '-Werror',
    "-I$(Join-Path $root 'include')"
)

function Compile([string[]]$sources, [string]$output) {
    & $compiler @compilerArgs @common @sources -o $output
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

$testExe = Join-Path $out "rc4-test$suffix"
Compile @((Join-Path $root 'src/rc4.c'), (Join-Path $root 'tests/test_rc4.c')) $testExe
& $testExe
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

$demoExe = Join-Path $out "rc4-demo$suffix"
Compile @((Join-Path $root 'Main.c'), (Join-Path $root 'src/rc4.c')) $demoExe
& $demoExe | Out-Host
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

$roundtripExe = Join-Path $out "example-roundtrip$suffix"
Compile @((Join-Path $root 'src/rc4.c'), (Join-Path $root 'examples/roundtrip.c')) $roundtripExe
& $roundtripExe 'check script' | Out-Host
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

$chunksExe = Join-Path $out "example-chunks$suffix"
Compile @((Join-Path $root 'src/rc4.c'), (Join-Path $root 'examples/chunks.c')) $chunksExe
& $chunksExe | Out-Host
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

$toolExe = Join-Path $out "rc4-tool$suffix"
Compile @((Join-Path $root 'src/rc4.c'), (Join-Path $root 'tools/rc4_cli.c')) $toolExe

$python = Get-Command python -ErrorAction SilentlyContinue
if (-not $python) {
    $python = Get-Command python3 -ErrorAction SilentlyContinue
}
if ($python) {
    $env:RC4_TOOL = $toolExe
    Push-Location $root
    try {
        & $python.Source -m unittest discover -s tests -t .
        if ($LASTEXITCODE -ne 0) {
            exit $LASTEXITCODE
        }
    } finally {
        Pop-Location
    }
} else {
    Write-Warning 'Python was not found; C tests and the demo passed, CLI Python tests skipped.'
}

Write-Host 'All checks passed.'
