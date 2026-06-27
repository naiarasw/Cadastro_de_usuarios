@echo off
if not exist bin mkdir bin
gcc -Wall -Wextra -std=c99 -O2 -Isrc -o bin/sistema_usuarios.exe src/main.c src/hash.c src/bloom.c src/stats.c src/utils.c -lm
if errorlevel 1 exit /b 1
echo Compilacao concluida: bin\sistema_usuarios.exe
