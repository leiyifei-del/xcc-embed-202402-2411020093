@echo off
rem 启动 DHT11 环境监测网关
rem 用法: start.cmd [COM口] [端口]
rem 默认: COM5, 8765
setlocal
set COM=%1
set PORT=%2
if "%COM%"=="" set COM=COM5
if "%PORT%"=="" set PORT=8765
node "%~dp0server.mjs" %COM% %PORT%
pause
