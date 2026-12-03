-- Dữ liệu mẫu cho bảng Phúc khảo (Lấy trực tiếp từ dữ liệu thực tế trong bảng takes)
INSERT INTO grade_appeal (student_id, course_id, sec_id, semester, year, old_grade, reason)
SELECT ID, course_id, sec_id, semester, year, grade, 'Thầy chấm sót câu tự luận / Bài tập nhóm'
FROM takes
WHERE grade IS NOT NULL
LIMIT 3;