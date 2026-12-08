# 构建 BambuGcodeTuner.exe（独立版调参工具）
# 用法: powershell -ExecutionPolicy Bypass -File tool\build.ps1 [-StudioSrc <BambuStudio 补丁源码目录>] [-BoostInclude <boost-1_84 目录>]
param(
    [string]$StudioSrc = "..\..\BambuStudio-02.09.02.65",
    [string]$BoostInclude = "..\..\deps_dest\usr\local\include\boost-1_84"
)
$ErrorActionPreference = "Stop"

# 必须在脚本自己所在的目录（tool\）里编译：cl 的 main.cpp / /Fe 都是相对路径，
# 从仓库根目录调 -File tool\build.ps1 会让 cl 找不到源文件——而且 cl 失败不会
# 中断脚本，最后照样打印 "built"，很容易误判成功。
Set-Location -LiteralPath $PSScriptRoot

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
# 两个坑，都踩过：
#  1) 必须用 cl.exe 的绝对路径。PowerShell 5.1 里 `cl` 是 Clear-Host 的别名，
#     优先级高于外部程序——直接写 `cl ...` 只会清屏，然后脚本照样打印 "built"，
#     产物根本没更新。
#  2) 整条命令写在一行。用反引号续行在本仓库的 LF 行尾下会被当成语句结束。
& "$msvc\bin\Hostx64\x64\cl.exe" /nologo /utf-8 /EHsc /std:c++17 /O2 /MT '/DBOOST_LIB_TOOLSET="vc144"' main.cpp /Fe:BambuGcodeTuner.exe /I"$StudioSrc\src" /I"$BoostInclude" /link user32.lib gdi32.lib shell32.lib comctl32.lib advapi32.lib
if ($LASTEXITCODE -ne 0) { throw "cl.exe 编译失败，退出码 $LASTEXITCODE" }
# 打印实际产物，避免"看到 built 就以为编了"——脚本历史上真的假成功过
Get-Item (Join-Path $PSScriptRoot 'BambuGcodeTuner.exe') |
    ForEach-Object { Write-Host ("=> " + $_.FullName + "  " + $_.Length + " bytes  " + $_.LastWriteTime) }
