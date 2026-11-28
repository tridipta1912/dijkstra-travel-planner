$ErrorActionPreference = 'Stop'

$root = $PSScriptRoot
$buildDir = Join-Path $root 'build'
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null

$cxx = 'g++'
$flags = @('-std=c++17', '-O2', '-Wall', "-I$root\include")

$coreSources = @(
    'src\Graph.cpp',
    'src\Dijkstra.cpp',
    'src\CSVReader.cpp',
    'src\TravelPlanner.cpp'
)

$objFiles = @()
foreach ($src in $coreSources) {
    $srcPath = Join-Path $root $src
    $objName = [System.IO.Path]::GetFileNameWithoutExtension($src) + '.o'
    $objPath = Join-Path $buildDir $objName
    Write-Host "Compiling $src..."
    & $cxx @flags -c $srcPath -o $objPath
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    $objFiles += $objPath
}

Write-Host 'Linking planner_cli.exe...'
& $cxx @flags (Join-Path $root 'app\main.cpp') @objFiles -o (Join-Path $buildDir 'planner_cli.exe')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$tests = @(
    'test_graph_upsert',
    'test_dijkstra_oracle',
    'test_cache_invalidation',
    'test_reproducibility'
)

foreach ($t in $tests) {
    Write-Host "Building $t.exe..."
    & $cxx @flags (Join-Path $root "tests\$t.cpp") @objFiles -o (Join-Path $buildDir "$t.exe")
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

Write-Host "`nRunning unit and verification tests..."
foreach ($t in $tests) {
    & (Join-Path $buildDir "$t.exe")
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

Write-Host "`nAll build and test steps succeeded!"
