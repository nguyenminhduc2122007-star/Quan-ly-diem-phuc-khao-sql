#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mysql.h>
#include <windows.h>

typedef struct {
    char host[50];
    int port;
    char user[50];
    char password[50];
    char database[50];
} DBConfig;

void clear_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int load_config(const char *filename, DBConfig *config) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        printf("Loi: Khong the mo file cau hinh %s!\n", filename);
        return 0;
    }

    config->port = 3306; // Mac dinh
    char line[256];
    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\r\n")] = 0; // Xoa ky tu xuong dong
        char key[50] = {0}, value[100] = {0};
        if (sscanf(line, "%49[^=]=%99s", key, value) == 2) {
            if (strcmp(key, "host") == 0) strcpy(config->host, value);
            else if (strcmp(key, "port") == 0) config->port = atoi(value);
            else if (strcmp(key, "user") == 0) strcpy(config->user, value);
            else if (strcmp(key, "password") == 0) strcpy(config->password, value);
            else if (strcmp(key, "database") == 0) strcpy(config->database, value);
        }
    }
    fclose(file);
    return 1;
}

float grade_to_gpa(const char *grade) {
    if (strcmp(grade, "A") == 0) return 4.0;
    if (strcmp(grade, "A-") == 0) return 3.7;
    if (strcmp(grade, "B+") == 0) return 3.3;
    if (strcmp(grade, "B") == 0) return 3.0;
    if (strcmp(grade, "B-") == 0) return 2.7;
    if (strcmp(grade, "C+") == 0) return 2.3;
    if (strcmp(grade, "C") == 0) return 2.0;
    if (strcmp(grade, "C-") == 0) return 1.7;
    if (strcmp(grade, "D") == 0) return 1.0;
    if (strcmp(grade, "F") == 0) return 0.0;
    return -1.0;
}

void tra_cuu_diem_gpa(MYSQL *conn) {
    char student_id[20];
    printf("\nNhap ma sinh vien (VD: 00128): ");
    scanf("%19s", student_id);

    char query[512];
    sprintf(query, 
        "SELECT c.course_id, c.title, c.credits, t.semester, t.year, IFNULL(t.grade, 'N/A') "
        "FROM takes t JOIN course c ON t.course_id = c.course_id "
        "WHERE t.ID = '%s'", student_id);

    if (mysql_query(conn, query)) {
        printf("Loi truy van: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *result = mysql_store_result(conn);
    if (!result) return;

    printf("\n--- BANG DIEM SINH VIEN (MA SV: %s) ---\n", student_id);
    printf("%-10s %-30s %-8s %-8s %-6s %-6s\n", "Ma mon", "Ten mon hoc", "So TC", "Hoc ky", "Nam", "Diem");
    printf("---------------------------------------------------------------------------\n");

    MYSQL_ROW row;
    float total_credits = 0, total_points = 0;

    while ((row = mysql_fetch_row(result))) {
        float credits = atof(row[2]);
        const char *grade = row[5];
        float gpa_point = grade_to_gpa(grade);

        if (gpa_point >= 0) {
            total_credits += credits;
            total_points += gpa_point * credits;
        }

        printf("%-10s %-30s %-8.0f %-8s %-6s %-6s\n", row[0], row[1], credits, row[3], row[4], grade);
    }
    mysql_free_result(result);

    if (total_credits > 0) {
        printf("---------------------------------------------------------------------------\n");
        printf("Tong tin chi tich luy: %.0f | Diem GPA (Thang 4): %.2f\n", total_credits, total_points / total_credits);
    } else {
        printf("Chua co du lieu diem hop le de tinh GPA.\n");
    }
}

void nop_phuc_khao(MYSQL *conn) {
    char sID[20], cID[20], secID[20], sem[20], year[20], reason[256];
    printf("\nNhap ma sinh vien: "); scanf("%19s", sID);
    printf("Nhap ma mon hoc (VD: CS-101): "); scanf("%19s", cID);
    printf("Nhap ma lop (sec_id, VD: 1): "); scanf("%19s", secID);
    printf("Nhap hoc ky (Fall/Spring): "); scanf("%19s", sem);
    printf("Nhap nam hoc (VD: 2009): "); scanf("%19s", year);
    
    clear_input_buffer();
    printf("Nhap ly do xin phuc khao: ");
    if (fgets(reason, sizeof(reason), stdin)) {
        reason[strcspn(reason, "\r\n")] = 0;
    }

    char check_query[512];
    sprintf(check_query, "SELECT grade FROM takes WHERE ID='%s' AND course_id='%s' AND sec_id='%s' AND semester='%s' AND year=%s",
            sID, cID, secID, sem, year);
    
    if (mysql_query(conn, check_query)) {
        printf("Loi kiem tra: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) {
        printf("Loi ket qua kiem tra!\n");
        return;
    }

    MYSQL_ROW row = mysql_fetch_row(res);
    if (!row) {
        printf("Khong tim thay thong tin dang ky hoc phan cua sinh vien!\n");
        mysql_free_result(res);
        return;
    }

    char old_grade[10];
    strncpy(old_grade, row[0] ? row[0] : "N/A", sizeof(old_grade) - 1);
    old_grade[sizeof(old_grade) - 1] = '\0';
    mysql_free_result(res);

    char insert_query[1024];
    sprintf(insert_query, 
        "INSERT INTO grade_appeal (student_id, course_id, sec_id, semester, year, old_grade, reason) "
        "VALUES ('%s', '%s', '%s', '%s', %s, '%s', '%s')",
        sID, cID, secID, sem, year, old_grade, reason);

    if (mysql_query(conn, insert_query)) {
        printf("Loi gui don phuc khao: %s\n", mysql_error(conn));
    } else {
        printf("==> Gui don phuc khao thanh cong! Trang thai: Pending\n");
    }
}

void xem_don_pending(MYSQL *conn) {
    const char *query = 
        "SELECT ga.appeal_id, ga.student_id, s.name, ga.course_id, c.title, ga.old_grade, ga.reason, IFNULL(i.name, 'Chua phan cong') "
        "FROM grade_appeal ga "
        "JOIN student s ON ga.student_id = s.ID "
        "JOIN course c ON ga.course_id = c.course_id "
        "LEFT JOIN teaches te ON ga.course_id = te.course_id AND ga.sec_id = te.sec_id AND ga.semester = te.semester AND ga.year = te.year "
        "LEFT JOIN instructor i ON te.ID = i.ID "
        "WHERE ga.status = 'Pending'";

    if (mysql_query(conn, query)) {
        printf("Loi truy van: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *result = mysql_store_result(conn);
    if (!result) return;

    printf("\n--- DANH SACH DON PHUC KHAO CHO DUYET (PENDING) ---\n");
    printf("%-6s %-8s %-20s %-10s %-25s %-8s %-20s\n", "Ma don", "Ma SV", "Ten sinh vien", "Ma mon", "Ten mon hoc", "Diem cu", "GV Phu trach");
    printf("----------------------------------------------------------------------------------------------------\n");

    MYSQL_ROW row;
    int count = 0;
    while ((row = mysql_fetch_row(result))) {
        printf("%-6s %-8s %-20s %-10s %-25s %-8s %-20s\n", row[0], row[1], row[2], row[3], row[4], row[5], row[7]);
        printf("   └─ Ly do: %s\n", row[6]);
        count++;
    }
    mysql_free_result(result);

    if (count == 0) printf("Khong co don phuc khao nao dang cho xu ly.\n");
}

void phe_duyet_phuc_khao(MYSQL *conn) {
    int appeal_id;
    char new_grade[10];
    printf("\nNhap Ma don phuc khao (appeal_id) muon duyat: ");
    if (scanf("%d", &appeal_id) != 1) return;
    printf("Nhap Diem moi (A, A-, B+, B, C+, C,...): ");
    scanf("%9s", new_grade);

    char query[256];
    sprintf(query, "CALL approve_grade_appeal(%d, '%s')", appeal_id, new_grade);

    if (mysql_query(conn, query)) {
        printf("Loi khi thuc thi phe duyat: %s\n", mysql_error(conn));
    } else {
        printf("==> Phe duyat don phuc khao #%d thanh cong! Diem moi [%s] da duoc cap nhat vao bang diem goc.\n", appeal_id, new_grade);
        // Don sach bo dem ket qua Stored Procedure
        do {
            MYSQL_RES *res = mysql_store_result(conn);
            if (res) mysql_free_result(res);
        } while (mysql_next_result(conn) == 0);
    }
}

void thong_ke_phuc_khao(MYSQL *conn) {
    const char *query = 
        "SELECT c.course_id, c.title, COUNT(ga.appeal_id) AS total_appeals, "
        "SUM(CASE WHEN ga.status = 'Approved' THEN 1 ELSE 0 END) AS approved_count "
        "FROM course c JOIN grade_appeal ga ON c.course_id = ga.course_id "
        "GROUP BY c.course_id, c.title ORDER BY total_appeals DESC";

    if (mysql_query(conn, query)) {
        printf("Loi truy van thong ke: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *result = mysql_store_result(conn);
    if (!result) return;

    printf("\n--- THONG KE MON HOC CO SO LUONG DON PHUC KHAO ---\n");
    printf("%-10s %-30s %-18s %-15s\n", "Ma mon", "Ten mon hoc", "Tong don xin", "Da duyat (Approved)");
    printf("---------------------------------------------------------------------------\n");

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result))) {
        printf("%-10s %-30s %-18s %-15s\n", row[0], row[1], row[2], row[3] ? row[3] : "0");
    }
    mysql_free_result(result);
}

void canh_bao_hoc_tap(MYSQL *conn) {
    const char *query = 
        "SELECT DISTINCT s.ID, s.name, s.dept_name, c.course_id, c.title, t.grade "
        "FROM student s "
        "JOIN takes t ON s.ID = t.ID "
        "JOIN course c ON t.course_id = c.course_id "
        "WHERE t.grade IN ('F', 'D', 'C-') ORDER BY s.ID ASC LIMIT 20";

    if (mysql_query(conn, query)) {
        printf("Loi truy van canh bao: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *result = mysql_store_result(conn);
    if (!result) return;

    printf("\n--- DANH SACH SINH VIEN BI CANH BAO HOC TAP (DIEM F/D/C-) ---\n");
    printf("%-8s %-20s %-15s %-10s %-25s %-6s\n", "Ma SV", "Ten sinh vien", "Khoa", "Ma mon", "Ten mon hoc", "Diem");
    printf("-------------------------------------------------------------------------------------\n");

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result))) {
        printf("%-8s %-20s %-15s %-10s %-25s %-6s\n", row[0], row[1], row[2], row[3], row[4], row[5]);
    }
    mysql_free_result(result);
}

int main(int argc, char *argv[]) {
    DBConfig config;
    const char *config_file = (argc > 1) ? argv[1] : "config.txt";

    printf("Dang doc cau hinh tu file: %s...\n", config_file);
    if (!load_config(config_file, &config)) {
        return 1;
    }

    MYSQL *conn = mysql_init(NULL);
    if (!conn) {
        printf("Loi khoi tao MySQL Client!\n");
        return 1;
    }

    // Tat che do SSL de ket noi local Docker MySQL khong bi loi
    enum mysql_ssl_mode ssl_mode = SSL_MODE_DISABLED;
    mysql_options(conn, MYSQL_OPT_SSL_MODE, &ssl_mode);

    if (!mysql_real_connect(conn, config.host, config.user, config.password, config.database, config.port, NULL, 0)) {
        printf("Loi ket noi CSDL MySQL: %s\n", mysql_error(conn));
        mysql_close(conn);
        return 1;
    }

    printf("==> Ket noi MySQL Server (%s:%d) thanh cong!\n", config.host, config.port);

    int choice;
    while (1) {
        printf("\n==================================================\n");
        printf("   HE THONG QUAN LY DIEM VA PHUC KHAO (C LANG)\n");
        printf("==================================================\n");
        printf("1. Tra cuu bang diem & tinh GPA tich luy sinh vien\n");
        printf("2. Sinh vien nop don xin phuc khao diem\n");
        printf("3. Xem danh sach don phuc khao cho duyat (Pending)\n");
        printf("4. Phe duyat don phuc khao & cap nhat diem goc\n");
        printf("5. Thong ke mon hoc co so luong phuc khao cao nhat\n");
        printf("6. Bao cao danh sach sinh vien bi canh bao hoc tap\n");
        printf("0. Thoat chuong trinh\n");
        printf("--------------------------------------------------\n");
        printf("Chon chuc nang (0-6): ");
        
        if (scanf("%d", &choice) != 1) {
            clear_input_buffer();
            continue;
        }

        switch (choice) {
            case 1: tra_cuu_diem_gpa(conn); break;
            case 2: nop_phuc_khao(conn); break;
            case 3: xem_don_pending(conn); break;
            case 4: phe_duyet_phuc_khao(conn); break;
            case 5: thong_ke_phuc_khao(conn); break;
            case 6: canh_bao_hoc_tap(conn); break;
            case 0:
                printf("Da thoat chuong trinh. Tam biet!\n");
                mysql_close(conn);
                return 0;
            default:
                printf("Lua chon khong hop le!\n");
        }
    }

    mysql_close(conn);
    return 0;
}