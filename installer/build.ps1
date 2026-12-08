<#
    构建 Bambu Studio 起始 G-code 调参器 安装程序

    用法:
        powershell -ExecutionPolicy Bypass -File installer\build.ps1
        powershell -ExecutionPolicy Bypass -File installer\build.ps1 -SkipDisclaimer

    产物:
        installer\dist\StartGcodeTunerSetup.exe

    依赖:
        - .NET SDK（dotnet 命令）
        - Python 3（可选；用于把 DISCLAIMER.md 重新生成为内嵌纯文本）

    说明:
        目标框架 net471（.NET Framework 4.7.1）。Win10 1803+ / Win11 系统自带，
        最终用户不需要安装任何运行时，单个 exe 约 90 KB。
#>
param(
    [switch]$SkipDisclaimer,
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$proj = Join-Path $root "StartGcodeTunerSetup"
$repo = Split-Path -Parent $root
$md = Join-Path $repo "DISCLAIMER.md"
$txt = Join-Path $proj "disclaimer.txt"

Write-Host "==> 仓库: $repo"

# 1) 免责声明：单一来源是仓库根目录的 DISCLAIMER.md
if (-not $SkipDisclaimer) {
    if (-not (Test-Path $md)) {
        throw "找不到 $md"
    }
    $py = Get-Command python -ErrorAction SilentlyContinue
    if ($null -eq $py) {
        $py = Get-Command python3 -ErrorAction SilentlyContinue
    }
    if ($null -ne $py) {
        Write-Host "==> 由 DISCLAIMER.md 生成 disclaimer.txt"
        & $py.Source (Join-Path $root "tools\md2txt.py") $md $txt
        if ($LASTEXITCODE -ne 0) { throw "生成免责声明失败（退出码 $LASTEXITCODE）" }
    }
    else {
        if (-not (Test-Path $txt)) {
            throw "未找到 Python，且 $txt 不存在。请安装 Python 3 后重试，或使用 -SkipDisclaimer 并自行准备 disclaimer.txt"
        }
        Write-Warning "未找到 Python，跳过重新生成，使用现有 disclaimer.txt。"
        Write-Warning "如果刚改过 DISCLAIMER.md，请先运行： python installer\tools\md2txt.py DISCLAIMER.md installer\StartGcodeTunerSetup\disclaimer.txt"
    }
}
else {
    Write-Host "==> 跳过免责声明生成（-SkipDisclaimer）"
}

# 2) 编译
$dotnet = Get-Command dotnet -ErrorAction SilentlyContinue
if ($null -eq $dotnet) {
    throw "未找到 dotnet。请安装 .NET SDK 6.0 或更高版本： https://dotnet.microsoft.com/download"
}

Write-Host "==> dotnet build ($Configuration)"
Push-Location $proj
try {
    & $dotnet.Source build -c $Configuration -v m -nologo
    if ($LASTEXITCODE -ne 0) { throw "编译失败" }
}
finally {
    Pop-Location
}

# 3) 收集产物
$built = Join-Path $proj "bin\$Configuration\net471\StartGcodeTunerSetup.exe"
if (-not (Test-Path $built)) {
    throw "编译结束但没有找到 $built"
}

$dist = Join-Path $root "dist"
if (-not (Test-Path $dist)) { New-Item -ItemType Directory -Path $dist | Out-Null }

Copy-Item -LiteralPath $built -Destination (Join-Path $dist "StartGcodeTunerSetup.exe") -Force

$cfg = "$built.config"
if (Test-Path $cfg) {
    Copy-Item -LiteralPath $cfg -Destination (Join-Path $dist "StartGcodeTunerSetup.exe.config") -Force
}

$fi = Get-Item (Join-Path $dist "StartGcodeTunerSetup.exe")
$sha = (Get-FileHash -LiteralPath $fi.FullName -Algorithm SHA256).Hash.ToLower()
Write-Host ""
Write-Host "==> 完成"
Write-Host ("    文件: " + $fi.FullName)
Write-Host ("    大小: " + [Math]::Round($fi.Length / 1KB, 1) + " KB")
Write-Host ("    SHA256: " + $sha)
Write-Host ""
Write-Host "提示: 把 BambuStudio.dll 放在 exe 同目录（或 exe 同目录的 payload\ 下），"
Write-Host "      安装程序会自动选中它。"
