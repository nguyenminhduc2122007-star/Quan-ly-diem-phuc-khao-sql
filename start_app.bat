@echo off
echo ==================================================
echo   DANG KHOI DONG MYSQL CONTAINER TRENN DOCKER...
echo ==================================================
docker start university-db

echo.
echo ==================================================
echo   DANG CHAY UNG DUNG QUAN LY DIEM & PHUC KHAO...
echo ==================================================
.\QuanLyDiem_PhucKhao.exe config.txt

pause