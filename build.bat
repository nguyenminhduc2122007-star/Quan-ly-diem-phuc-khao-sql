@echo off
echo Dang bien dich main.c...
gcc main.c -o QuanLyDiem_PhucKhao.exe -lmysql
if %errorlevel% equ 0 (
    echo Bien dich thanh cong! File binary: QuanLyDiem_PhucKhao.exe
) else (
    echo Bien dich that bai! Vui long kiem tra lai GCC va Thu vien MySQL C Connector.
)
pause
