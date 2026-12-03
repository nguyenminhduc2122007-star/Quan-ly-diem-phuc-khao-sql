USE university;

-- 1. Các bảng gốc University Database
CREATE TABLE IF NOT EXISTS classroom (
    building VARCHAR(15),
    room_number VARCHAR(7),
    capacity NUMERIC(4,0),
    PRIMARY KEY (building, room_number)
);

CREATE TABLE IF NOT EXISTS department (
    dept_name VARCHAR(20), 
    building VARCHAR(15), 
    budget NUMERIC(12,2) CHECK (budget > 0),
    PRIMARY KEY (dept_name)
);

CREATE TABLE IF NOT EXISTS course (
    course_id VARCHAR(8), 
    title VARCHAR(50), 
    dept_name VARCHAR(20),
    credits NUMERIC(2,0) CHECK (credits > 0),
    PRIMARY KEY (course_id),
    FOREIGN KEY (dept_name) REFERENCES department (dept_name) ON DELETE SET NULL
);

CREATE TABLE IF NOT EXISTS instructor (
    ID VARCHAR(5), 
    name VARCHAR(20) NOT NULL, 
    dept_name VARCHAR(20), 
    salary NUMERIC(8,2) CHECK (salary > 29000),
    PRIMARY KEY (ID),
    FOREIGN KEY (dept_name) REFERENCES department (dept_name) ON DELETE SET NULL
);

CREATE TABLE IF NOT EXISTS section (
    course_id VARCHAR(8), 
    sec_id VARCHAR(8),
    semester VARCHAR(6) CHECK (semester IN ('Fall', 'Winter', 'Spring', 'Summer')), 
    year NUMERIC(4,0) CHECK (year > 1701 AND year < 2100), 
    building VARCHAR(15),
    room_number VARCHAR(7),
    time_slot_id VARCHAR(4),
    PRIMARY KEY (course_id, sec_id, semester, year),
    FOREIGN KEY (course_id) REFERENCES course (course_id) ON DELETE CASCADE,
    FOREIGN KEY (building, room_number) REFERENCES classroom (building, room_number) ON DELETE SET NULL
);

CREATE TABLE IF NOT EXISTS teaches (
    ID VARCHAR(5), 
    course_id VARCHAR(8),
    sec_id VARCHAR(8), 
    semester VARCHAR(6),
    year NUMERIC(4,0),
    PRIMARY KEY (ID, course_id, sec_id, semester, year),
    FOREIGN KEY (course_id, sec_id, semester, year) REFERENCES section (course_id, sec_id, semester, year) ON DELETE CASCADE,
    FOREIGN KEY (ID) REFERENCES instructor (ID) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS student (
    ID VARCHAR(5), 
    name VARCHAR(20) NOT NULL, 
    dept_name VARCHAR(20), 
    tot_cred NUMERIC(3,0) CHECK (tot_cred >= 0),
    PRIMARY KEY (ID),
    FOREIGN KEY (dept_name) REFERENCES department (dept_name) ON DELETE SET NULL
);

CREATE TABLE IF NOT EXISTS takes (
    ID VARCHAR(5), 
    course_id VARCHAR(8),
    sec_id VARCHAR(8), 
    semester VARCHAR(6),
    year NUMERIC(4,0),
    grade VARCHAR(2),
    PRIMARY KEY (ID, course_id, sec_id, semester, year),
    FOREIGN KEY (course_id, sec_id, semester, year) REFERENCES section (course_id, sec_id, semester, year) ON DELETE CASCADE,
    FOREIGN KEY (ID) REFERENCES student (ID) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS advisor (
    s_ID VARCHAR(5),
    i_ID VARCHAR(5),
    PRIMARY KEY (s_ID),
    FOREIGN KEY (i_ID) REFERENCES instructor (ID) ON DELETE SET NULL,
    FOREIGN KEY (s_ID) REFERENCES student (ID) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS time_slot (
    time_slot_id VARCHAR(4),
    day VARCHAR(1),
    start_hr NUMERIC(2) CHECK (start_hr >= 0 AND start_hr < 24),
    start_min NUMERIC(2) CHECK (start_min >= 0 AND start_min < 60),
    end_hr NUMERIC(2) CHECK (end_hr >= 0 AND end_hr < 24),
    end_min NUMERIC(2) CHECK (end_min >= 0 AND end_min < 60),
    PRIMARY KEY (time_slot_id, day, start_hr, start_min)
);

CREATE TABLE IF NOT EXISTS prereq (
    course_id VARCHAR(8), 
    prereq_id VARCHAR(8),
    PRIMARY KEY (course_id, prereq_id),
    FOREIGN KEY (course_id) REFERENCES course (course_id) ON DELETE CASCADE,
    FOREIGN KEY (prereq_id) REFERENCES course (course_id)
);

-- 2. Bảng Phục khảo cho Đề tài 4
CREATE TABLE IF NOT EXISTS grade_appeal (
    appeal_id INT AUTO_INCREMENT PRIMARY KEY,
    student_id VARCHAR(5) NOT NULL,
    course_id VARCHAR(8) NOT NULL,
    sec_id VARCHAR(8) NOT NULL,
    semester VARCHAR(6) NOT NULL,
    year NUMERIC(4,0) NOT NULL,
    old_grade VARCHAR(2),
    reason TEXT,
    status ENUM('Pending', 'Approved', 'Rejected') DEFAULT 'Pending',
    new_grade VARCHAR(2) DEFAULT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (student_id, course_id, sec_id, semester, year) 
        REFERENCES takes(ID, course_id, sec_id, semester, year)
        ON DELETE CASCADE
);

-- 3. Stored Procedure phê duyệt phúc khảo
DROP PROCEDURE IF EXISTS approve_grade_appeal;
DELIMITER //
CREATE PROCEDURE approve_grade_appeal(
    IN p_appeal_id INT,
    IN p_new_grade VARCHAR(2)
)
BEGIN
    UPDATE grade_appeal
    SET status = 'Approved', 
        new_grade = p_new_grade
    WHERE appeal_id = p_appeal_id;

    UPDATE takes t
    JOIN grade_appeal ga 
      ON t.ID = ga.student_id 
     AND t.course_id = ga.course_id 
     AND t.sec_id = ga.sec_id 
     AND t.semester = ga.semester 
     AND t.year = ga.year
    SET t.grade = p_new_grade
    WHERE ga.appeal_id = p_appeal_id;
END //
DELIMITER ;