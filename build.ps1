# Build a local Windows x64 SDK. No game, mod installation or deployment.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Push-Location -LiteralPath $PSScriptRoot
try {
    $cmake = Get-Command cmake.exe -ErrorAction SilentlyContinue
    if ($null -eq $cmake) {
        $locator = Join-Path (Get-Item 'Env:ProgramFiles(x86)').Value 'Microsoft Visual Studio\Installer\vswhere.exe'
        $tools = & $locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        $cmake = Get-Item -LiteralPath (Join-Path $tools 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe')
        $cmakePath = $cmake.FullName
    } else {
        $cmakePath = $cmake.Source
    }
    $ctest = Join-Path (Split-Path -Parent $cmakePath) 'ctest.exe'
    $project = Get-Content -LiteralPath CMakeLists.txt -Raw
    if ($project -notmatch 'project\(EVO_XSM VERSION (\d+\.\d+\.\d+) ') { throw 'Cannot determine version' }
    $name = "EVO-XSM-$($Matches[1])-win-x64"
    $dest = "dist/public"
    & $cmakePath -S . -B out -A x64
    if ($LASTEXITCODE) { throw 'Configure failed' }
    & $cmakePath --build out --config Release --parallel
    if ($LASTEXITCODE) { throw 'Build failed' }
    & $ctest --test-dir out -C Release --output-on-failure --no-tests=error
    if ($LASTEXITCODE) { throw 'Tests failed' }
    & $cmakePath --install out --config Release --prefix "$dest/$name"
    if ($LASTEXITCODE) { throw 'Installation failed' }
    Push-Location -LiteralPath $dest
    try {
        $files = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'out\install_manifest.txt') | ForEach-Object {
            $path = Resolve-Path -LiteralPath $_ -Relative
            if (!$path.StartsWith(".\$name\")) { throw 'Unexpected package path' }
            $path.Substring(2)
        }
        & $cmakePath -E tar cf "$name.zip" --format=zip -- $files
        if ($LASTEXITCODE) { throw 'Packaging failed' }
        Get-FileHash -LiteralPath "$name.zip"
    } finally {
        Pop-Location
    }
} finally {
    Pop-Location
}
