@echo off
if not exist bin mkdir bin
gcc -Wall -Wextra -std=c99 -O2 -o bin/gerar_dados.exe testes/gerar_dados.c
if errorlevel 1 exit /b 1
bin\gerar_dados.exe
