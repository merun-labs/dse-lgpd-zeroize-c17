@echo off
cl /nologo /O2 /std:c17 /W4 dse_bench.c /Fe:dse_bench.exe
if errorlevel 1 exit /b 1
dse_bench.exe
