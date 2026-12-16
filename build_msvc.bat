@echo off
cl /nologo /O2 /std:c17 /W4 q16_bench.c /Fe:q16_bench.exe
if errorlevel 1 exit /b 1
q16_bench.exe
