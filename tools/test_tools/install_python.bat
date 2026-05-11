@echo off
chcp 65001 >nul 2>&1
title BYD拾音氛围灯 - Python 安装助手
echo.
echo ╔══════════════════════════════════════════════════╗
echo ║  BYD拾音氛围灯 Touch Event Test Tool Installer   ║
echo ║           正在准备安装 Python 环境...            ║
echo ╚══════════════════════════════════════════════════╝
echo.

:: 检查管理员权限
net session >nul 2>&1
if %errorLevel% neq 0 (
    echo ❌ 请右键点击此文件 → 以管理员身份运行！
    echo.
    pause
    exit /b 1
)

echo ✅ 管理员权限确认成功
echo.

:: 设置下载目录
set "DOWNLOAD_DIR=%TEMP%\byd_python_install"
if not exist "%DOWNLOAD_DIR%" mkdir "%DOWNLOAD_DIR%"

echo 📥 步骤 1/4: 下载 Python 3.11.9 安装包...
echo    这可能需要 1-3 分钟，取决于网速...
echo.

:: 使用 PowerShell 下载（带进度显示）
powershell -Command "& {
    $ProgressPreference = 'SilentlyContinue'
    $url = 'https://www.python.org/ftp/python/3.11.9/python-3.11.9-amd64.exe'
    $outFile = '%DOWNLOAD_DIR%\python-3.11.9-amd64.exe'
    
    Write-Host '   正在连接 python.org...' -ForegroundColor Cyan
    
    try {
        $wc = New-Object System.Net.WebClient
        $wc.DownloadFile($url, $outFile)
        
        if ((Test-Path $outFile) -and (Get-Item $outFile).Length -gt 20MB) {
            Write-Host '   ✅ 下载完成!' -ForegroundColor Green
            exit 0
        } else {
            Write-Host '   ❌ 下载失败或文件不完整' -ForegroundColor Red
            exit 1
        }
    } catch {
        Write-Host ("   ❌ 下载错误: " + $_.Exception.Message) -ForegroundColor Red
        exit 1
    }
}"

if %errorLevel% neq 0 (
    echo.
    echo ❌ 下载失败！请检查网络连接后重试。
    echo    或者手动访问: https://www.python.org/downloads/
    echo.
    pause
    exit /b 1
)

echo.
echo 🔧 步骤 2/4: 静默安装 Python...
echo    正在安装，请稍候...
echo.

:: 运行 Python 安装程序（静默模式 + 添加到PATH）
"%DOWNLOAD_DIR%\python-3.11.9-amd64.exe" /quiet InstallAllUsers=0 PrependPath=1 Include_test=0

if %errorLevel% neq 0 (
    echo.
    echo ⚠️  静静安装可能需要权限，尝试普通模式...
    start /wait "" "%DOWNLOAD_DIR%\python-3.11.9-amd64.exe" InstallAllUsers=0 PrependPath=1 Include_test=0
)

echo.
echo 📦 步骤 3/4: 刷新环境变量...

:: 刷新 PATH（当前会话）
for /f "tokens=*" %%i in ('where python 2^>nul') do set "PYTHON_PATH=%%~dpi"
if defined PYTHON_PATH (
    echo ✅ Python 已安装到: %PYTHON_PATH%
) else (
    echo ⚠️  PATH 尚未刷新，请重启此窗口后继续...
)

echo.
echo 🐍 步骤 4/4: 安装加密依赖库...
echo.

:: 刷新环境变量后调用 pip
set "PATH=%LOCALAPPDATA%\Programs\Python\Python311;%LOCALAPPDATA%\Programs\Python\Python311\Scripts;%PATH%"

python --version >nul 2>&1
if %errorLevel% equ 0 (
    for %%L in (ecdsa pycryptodome) do (
        echo    正在安装 %%L ...
        pip install %%L -q --default-timeout=60
        if !errorLevel! equ 0 (
            echo    ✅ %%L 安装成功
        ) else (
            echo    ⚠️  %%L 安装可能失败，稍后可手动重试: pip install %%L
        )
    )
) else (
    echo ⚠️  Python 未就绪，跳过依赖库安装
)

echo.
echo ╔══════════════════════════════════════════════════╗
echo ║              ✅ 安装完成！                     ║
echo ╠══════════════════════════════════════════════════╣
echo ║                                                ║
echo ║  接下来的步骤:                                  ║
echo ║  1. 关闭此窗口                                ║
echo ║  2. 打开新的 PowerShell 或 CMD                 ║
echo ║  3. 运行以下命令启动测试工具:                  ║
echo ║                                                ║
echo ║     cd d:\AAA_DY\my_project\...\tools          ║
echo ║     python touch_crypto_test_tool.py           ║
echo ║                                                ║
echo ╚══════════════════════════════════════════════════╝
echo.

:: 清理临时文件
if exist "%DOWNLOAD_DIR%" rmdir /s /q "%DOWNLOAD_DIR%" 2>nul

pause
