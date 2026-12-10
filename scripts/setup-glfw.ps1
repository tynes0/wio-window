# Installs pinned official GLFW 3.4 Windows x64 MinGW static distribution.
# Run only for the MinGW/GNU Wio backend. MSVC needs its matching .lib instead.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$temp = Join-Path ([System.IO.Path]::GetTempPath()) ('wiowindow-glfw-' + [guid]::NewGuid())
New-Item -ItemType Directory -Path $temp | Out-Null
try {
    $zip = Join-Path $temp 'glfw.zip'
    Invoke-WebRequest -Uri 'https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.bin.WIN64.zip' -OutFile $zip
    Expand-Archive -LiteralPath $zip -DestinationPath $temp
    $package = Join-Path $temp 'glfw-3.4.bin.WIN64'
    $include = Join-Path $package 'include/GLFW'
    $lib = Join-Path $package 'lib-mingw-w64/libglfw3.a'
    if (!(Test-Path -LiteralPath $include) -or !(Test-Path -LiteralPath $lib)) {
        throw 'The archive does not contain the expected MinGW x64 GLFW files.'
    }
    New-Item -ItemType Directory -Force -Path (Join-Path $root 'native/include/GLFW'), (Join-Path $root 'native/lib') | Out-Null
    Copy-Item -Path (Join-Path $include '*') -Destination (Join-Path $root 'native/include/GLFW') -Force
    Copy-Item -LiteralPath $lib -Destination (Join-Path $root 'native/lib/libglfw3.a') -Force
    Copy-Item -LiteralPath (Join-Path $package 'LICENSE.md') -Destination (Join-Path $root 'native/GLFW-LICENSE.md') -Force
    Write-Host 'GLFW 3.4 x64 MinGW installed.'
} finally {
    Remove-Item -LiteralPath $temp -Recurse -Force
}
