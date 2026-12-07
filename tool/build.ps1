# 构建 BambuGcodeTuner.exe（独立版调参工具）
# 用法: powershell -ExecutionPolicy Bypass -File tool\build.ps1 [-StudioSrc <BambuStudio 补丁源码目录>] [-BoostInclude <boost-1_84 目录>]
param(
    [string]$StudioSrc = "..\..\BambuStudio-02.09.02.62",
    [string]$BoostInclude = "..\..\deps_dest\usr\local\include\boost-1_84"
)
$ErrorActionPreference = "Stop"

# 定位 MSVC / WinSDK（vswhere 或默认路径）
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$msvc = ""
$sdk = ""
if (Test-Path $vswhere) {
    $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if ($vsPath) {
        $tools = Get-ChildItem "$vsPath\VC\Tools\MSVC" -Directory | Sort-Object Name -Descending | Select-Object -First 1
        $msvc = $tools.FullName
        $sdk = Get-ChildItem "C:\Program Files (x86)\Windows Kits\10\Include" -Directory |
            Where-Object { $_.Name -match '^\d+\.\d+\.\d+\.\d+$' } | Sort-Object Name -Descending | Select-Object -First 1
        $sdk = $sdk.FullName
    }
}
if (-not $msvc) { $msvc = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207" }
if (-not $sdk)  { $sdk  = "C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0" }
$sdkLib = $sdk -replace '\\Include\\', '\Lib\'
$sdkBin = ($sdk -replace '\\Include\\', '\bin\') + '\x64'

$env:PATH     = "$msvc\bin\Hostx64\x64;$sdkBin;$env:PATH"
$env:INCLUDE  = "$msvc\include;$sdk\ucrt;$sdk\um;$sdk\shared;$sdk\winrt;$sdk\cppwinrt"
$env:LIB      = "$msvc\lib\x64;$sdkLib\ucrt\x64;$sdkLib\um\x64"

# boost 自动链接命名对齐（deps 用 vc144 构建）
cl /nologo /utf-8 /EHsc /std:c++17 /O2 /MT '/DBOOST_LIB_TOOLSET="vc144"' main.cpp `
    /Fe:BambuGcodeTuner.exe /I"$StudioSrc\src" /I"$BoostInclude" `
    /link user32.lib gdi32.lib shell32.lib comctl32.lib advapi32.lib
Write-Host "=> BambuGcodeTuner.exe built (static /MT, no runtime dependency)"
