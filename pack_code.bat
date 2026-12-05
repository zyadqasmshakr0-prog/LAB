@echo off
chcp 65001 >nul
set "OUT=ready_to_upload.txt"
if exist "%OUT%" del "%OUT%"

echo جاري تجميع ملفات الكود المطلوبة لتشغيل التطبيق...

for /r %%f in (*.cpp *.h *.c *.hpp *.py *.dart *.html *.css *.js *.json *.ini) do (
    echo %%f | findstr /i /v "\\build\\ \\.git\\ \\.vscode\\ \\__pycache__\\ \\Release\\ \\Debug\\" >nul
    if not errorlevel 1 (
        echo ================================================== >> "%OUT%"
        echo FILE: %%~nxf ^| PATH: %%f >> "%OUT%"
        echo ================================================== >> "%OUT%"
        type "%%f" >> "%OUT%"
        echo. >> "%OUT%"
        echo. >> "%OUT%"
    )
)

echo تم التجميع بنجاح في الملف: %OUT%
explorer /select,"%OUT%"
pause
