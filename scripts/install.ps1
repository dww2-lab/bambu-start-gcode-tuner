<#
.SYNOPSIS
    用自己编译的 BambuStudio.dll 替换官方安装里的同名文件（需管理员）。

.EXAMPLE
    # 右键"以管理员身份运行 PowerShell"，或从管理员终端执行
    .\install.ps1 -Source .\build_app\src\BambuStudio.dll -Target "C:\Program Files\Bambu Studio"

.NOTES
    1. 会先结束正在运行的 Bambu Studio（DLL 被占用无法覆盖）
    2. 首次替换会把官方 DLL 备份成 BambuStudio.dll.official.bak
    3. 若目标文件仍被占用，会先改名为 *.loaded.bak 再拷贝
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)] [string] $Source,
    [string] $Target = "C:\Program Files\Bambu Studio"
)

$ErrorActionPreference = 'Stop'

$Source = (Resolve-Path $Source).Path
$dest   = Join-Path $Target 'BambuStudio.dll'
$bak    = Join-Path $Target 'BambuStudio.dll.official.bak'

if (-not (Test-Path $dest)) {
    throw "目标目录里没有 BambuStudio.dll，确认 -Target 指向安装根目录：$Target"
}

$principal = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    throw "需要管理员权限：请右键以管理员身份运行 PowerShell，或从管理员终端执行本脚本。"
}

Get-Process -Name 'bambu-studio' -ErrorAction SilentlyContinue | ForEach-Object {
    Write-Host "结束进程 $($_.Name) (PID $($_.Id))"
    $_.CloseMainWindow() | Out-Null
}
Start-Sleep -Seconds 2
Get-Process -Name 'bambu-studio' -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 1

if (-not (Test-Path $bak)) {
    Copy-Item $dest $bak -Force
    Write-Host "已备份官方 DLL -> $bak"
} else {
    Write-Host "官方备份已存在，跳过备份 -> $bak"
}

try {
    Copy-Item $Source $dest -Force
} catch {
    $loaded = Join-Path $Target 'BambuStudio.dll.loaded.bak'
    Write-Host "目标被占用，改名后重试 -> $loaded"
    Rename-Item $dest $loaded -Force
    Copy-Item $Source $dest -Force
}

$fi = Get-Item $dest
$orig = Get-Item $bak
Write-Host ("完成：{0} MB（官方 {1} MB），时间 {2}" -f `
    [math]::Round($fi.Length / 1MB, 1), [math]::Round($orig.Length / 1MB, 1), $fi.LastWriteTime)
Write-Host "如需还原：Copy-Item '$bak' '$dest' -Force"
