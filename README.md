# Quan-ly-diem-phuc-khao-sql
HƯỚNG DẪN KHỞI TẠO CƠ SỞ DỮ LIỆU "UNIVERSITY" (ĐỀ TÀI 4)

1. Tạo Database trên MySQL:
   CREATE DATABASE university;
   USE university;

2. Chạy file Script theo thứ tự:
   - File 1: "01_DDL_All.sql" (Tạo cấu trúc các bảng và Stored Procedure)
   - File 2: "02_Init_Data.sql" (Nạp dữ liệu mẫu)

3. Lệnh chạy nhanh trên Docker MySQL Container:
   docker exec -i university-db mysql -u root -prootpassword university < 01_DDL_All.sql
   Get-Content 02_Init_Data.sql | docker exec -i university-db mysql -u root -prootpassword university
