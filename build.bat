@echo off
chcp 65001 >nul
gcc -Wall -Wextra -O2 -o alarme.exe src\plataforma.c src\fila.c src\configuracao.c src\registro.c src\tarefas.c src\interface.c src\main.c
if %errorlevel% neq 0 goto erro
echo.
echo Compilacao concluida com sucesso: alarme.exe
goto fim
:erro
echo.
echo Erro na compilacao. Verifique se o gcc MinGW esta instalado e no PATH.
pause
exit /b 1
:fim