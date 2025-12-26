#include "DatabaseManager.h"
#include <sstream>


#pragma comment(lib, "odbc32.lib")

DatabaseManager::DatabaseManager() : henv(NULL), hdbc(NULL), hstmt(NULL) {}
DatabaseManager::~DatabaseManager() { disconnect(); }

void DatabaseManager::resetStmt() {
    if (!hstmt) return;
    SQLFreeStmt(hstmt, SQL_RESET_PARAMS);
    SQLFreeStmt(hstmt, SQL_UNBIND);
    SQLCloseCursor(hstmt);
}

std::wstring DatabaseManager::getLastStmtError() {
    SQLWCHAR sqlstate[6] = { 0 };
    SQLWCHAR message[512] = { 0 };
    SQLINTEGER nativeError = 0;
    SQLSMALLINT textLength = 0;

    SQLRETURN rc = SQLGetDiagRecW(SQL_HANDLE_STMT, hstmt, 1,
        sqlstate, &nativeError, message,
        (SQLSMALLINT)(sizeof(message) / sizeof(SQLWCHAR)),
        &textLength);

    if (rc == SQL_SUCCESS || rc == SQL_SUCCESS_WITH_INFO) {
        std::wstringstream ss;
        ss << L"SQLSTATE=" << sqlstate << L" NativeError=" << nativeError << L" Message=" << message;
        return ss.str();
    }
    return L"Unknown ODBC error.";
}

bool DatabaseManager::connect() {
    SQLRETURN retcode;

    retcode = SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &henv);
    if (retcode != SQL_SUCCESS && retcode != SQL_SUCCESS_WITH_INFO) return false;

    retcode = SQLSetEnvAttr(henv, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, 0);
    if (retcode != SQL_SUCCESS && retcode != SQL_SUCCESS_WITH_INFO) return false;

    retcode = SQLAllocHandle(SQL_HANDLE_DBC, henv, &hdbc);
    if (retcode != SQL_SUCCESS && retcode != SQL_SUCCESS_WITH_INFO) return false;


    SQLWCHAR* connectionString =
        (SQLWCHAR*)L"DRIVER={ODBC Driver 17 for SQL Server};SERVER=G870;DATABASE=university;Trusted_Connection=yes;Encrypt=no;TrustServerCertificate=yes;";

    retcode = SQLDriverConnectW(hdbc, NULL, connectionString, SQL_NTS, NULL, 0, NULL, SQL_DRIVER_COMPLETE);

    if (retcode != SQL_SUCCESS && retcode != SQL_SUCCESS_WITH_INFO) return false;

    retcode = SQLAllocHandle(SQL_HANDLE_STMT, hdbc, &hstmt);
    if (retcode != SQL_SUCCESS && retcode != SQL_SUCCESS_WITH_INFO) return false;

    return true;
}

void DatabaseManager::disconnect() {
    if (hstmt) { SQLFreeHandle(SQL_HANDLE_STMT, hstmt); hstmt = NULL; }
    if (hdbc) { SQLDisconnect(hdbc); SQLFreeHandle(SQL_HANDLE_DBC, hdbc); hdbc = NULL; }
    if (henv) { SQLFreeHandle(SQL_HANDLE_ENV, henv); henv = NULL; }
}

bool DatabaseManager::fetchAllStudents(std::vector<StudentRow>& outRows, std::wstring& outError) {
    outRows.clear(); outError.clear();
    if (!hstmt) { outError = L"Statement handle is null."; return false; }
    resetStmt();

    SQLWCHAR query[] = L"SELECT ID, name, dept_name, tot_cred FROM student;";
    if (SQLExecDirectW(hstmt, query, SQL_NTS) != SQL_SUCCESS) {
        outError = getLastStmtError(); resetStmt(); return false;
    }

    SQLRETURN rc;
    while ((rc = SQLFetch(hstmt)) == SQL_SUCCESS) {
        SQLWCHAR id[64] = { 0 }, name[256] = { 0 }, dept[256] = { 0 };
        SQLINTEGER credits = 0;
        SQLGetData(hstmt, 1, SQL_C_WCHAR, id, sizeof(id), NULL);
        SQLGetData(hstmt, 2, SQL_C_WCHAR, name, sizeof(name), NULL);
        SQLGetData(hstmt, 3, SQL_C_WCHAR, dept, sizeof(dept), NULL);
        SQLGetData(hstmt, 4, SQL_C_SLONG, &credits, 0, NULL);
        outRows.push_back({ id, name, dept, (int)credits });
    }
    resetStmt(); return true;
}

bool DatabaseManager::insertStudent(const std::wstring& id, const std::wstring& name, const std::wstring& dept, int credits, std::wstring& outError) {
    outError.clear(); if (!hstmt) return false; resetStmt();
    SQLWCHAR query[] = L"INSERT INTO student (ID, name, dept_name, tot_cred) VALUES (?, ?, ?, ?)";
    if (SQLPrepareW(hstmt, query, SQL_NTS) != SQL_SUCCESS) { outError = getLastStmtError(); resetStmt(); return false; }

    SQLWCHAR idBuf[32]; wcsncpy_s(idBuf, id.c_str(), _TRUNCATE);
    SQLWCHAR nameBuf[256]; wcsncpy_s(nameBuf, name.c_str(), _TRUNCATE);
    SQLWCHAR deptBuf[128]; wcsncpy_s(deptBuf, dept.c_str(), _TRUNCATE);
    SQLINTEGER credVal = credits;
    SQLLEN len = SQL_NTS;

    SQLBindParameter(hstmt, 1, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 32, 0, idBuf, 0, &len);
    SQLBindParameter(hstmt, 2, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 255, 0, nameBuf, 0, &len);
    SQLBindParameter(hstmt, 3, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 127, 0, deptBuf, 0, &len);
    SQLBindParameter(hstmt, 4, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &credVal, 0, NULL);

    if (SQLExecute(hstmt) != SQL_SUCCESS) { outError = getLastStmtError(); resetStmt(); return false; }
    resetStmt(); return true;
}

bool DatabaseManager::updateStudentCredits(const std::wstring& id, int newCredits, std::wstring& outError) {
    outError.clear(); if (!hstmt) return false; resetStmt();
    SQLWCHAR query[] = L"UPDATE student SET tot_cred = ? WHERE ID = ?";
    SQLPrepareW(hstmt, query, SQL_NTS);

    SQLINTEGER credVal = newCredits;
    SQLWCHAR idBuf[32]; wcsncpy_s(idBuf, id.c_str(), _TRUNCATE);
    SQLLEN len = SQL_NTS;

    SQLBindParameter(hstmt, 1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &credVal, 0, NULL);
    SQLBindParameter(hstmt, 2, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 32, 0, idBuf, 0, &len);

    if (SQLExecute(hstmt) != SQL_SUCCESS) { outError = getLastStmtError(); resetStmt(); return false; }

    SQLLEN rows = 0; SQLRowCount(hstmt, &rows); resetStmt();
    if (rows == 0) { outError = L"No student found with this ID."; return false; }
    return true;
}

bool DatabaseManager::deleteStudentById(const std::wstring& id, std::wstring& outError) {
    outError.clear(); if (!hstmt) return false; resetStmt();
    SQLWCHAR query[] = L"DELETE FROM student WHERE ID = ?";
    SQLPrepareW(hstmt, query, SQL_NTS);
    SQLWCHAR idBuf[32]; wcsncpy_s(idBuf, id.c_str(), _TRUNCATE);
    SQLLEN len = SQL_NTS;
    SQLBindParameter(hstmt, 1, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 32, 0, idBuf, 0, &len);

    if (SQLExecute(hstmt) != SQL_SUCCESS) { outError = getLastStmtError(); resetStmt(); return false; }

    SQLLEN rows = 0; SQLRowCount(hstmt, &rows); resetStmt();
    if (rows == 0) { outError = L"No student found to delete."; return false; }
    return true;
}

bool DatabaseManager::fetchAllDepartments(std::vector<DepartmentRow>& outRows, std::wstring& outError) {
    outRows.clear(); if (!hstmt) return false; resetStmt();
    SQLWCHAR query[] = L"SELECT dept_name, building, budget FROM department;";
    if (SQLExecDirectW(hstmt, query, SQL_NTS) != SQL_SUCCESS) { outError = getLastStmtError(); resetStmt(); return false; }

    SQLRETURN rc;
    while ((rc = SQLFetch(hstmt)) == SQL_SUCCESS) {
        SQLWCHAR dept[128] = { 0 }, bld[128] = { 0 }; double budget = 0.0;
        SQLGetData(hstmt, 1, SQL_C_WCHAR, dept, sizeof(dept), NULL);
        SQLGetData(hstmt, 2, SQL_C_WCHAR, bld, sizeof(bld), NULL);
        SQLGetData(hstmt, 3, SQL_C_DOUBLE, &budget, 0, NULL);
        outRows.push_back({ dept, bld, budget });
    }
    resetStmt(); return true;
}

bool DatabaseManager::insertDepartment(const std::wstring& deptName, const std::wstring& building, double budget, std::wstring& outError) {
    outError.clear(); if (!hstmt) return false; resetStmt();
    SQLWCHAR query[] = L"INSERT INTO department (dept_name, building, budget) VALUES (?, ?, ?)";
    SQLPrepareW(hstmt, query, SQL_NTS);
    SQLWCHAR dBuf[128], bBuf[128]; double bud = budget; SQLLEN len = SQL_NTS;
    wcsncpy_s(dBuf, deptName.c_str(), _TRUNCATE); wcsncpy_s(bBuf, building.c_str(), _TRUNCATE);

    SQLBindParameter(hstmt, 1, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 50, 0, dBuf, 0, &len);
    SQLBindParameter(hstmt, 2, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 50, 0, bBuf, 0, &len);
    SQLBindParameter(hstmt, 3, SQL_PARAM_INPUT, SQL_C_DOUBLE, SQL_DOUBLE, 0, 0, &bud, 0, NULL);

    if (SQLExecute(hstmt) != SQL_SUCCESS) { outError = getLastStmtError(); resetStmt(); return false; }
    resetStmt(); return true;
}

bool DatabaseManager::updateDepartmentBudget(const std::wstring& deptName, double newBudget, std::wstring& outError) {
    outError.clear(); if (!hstmt) return false; resetStmt();
    SQLWCHAR query[] = L"UPDATE department SET budget = ? WHERE dept_name = ?";
    SQLPrepareW(hstmt, query, SQL_NTS);
    SQLWCHAR dBuf[128]; double bud = newBudget; SQLLEN len = SQL_NTS;
    wcsncpy_s(dBuf, deptName.c_str(), _TRUNCATE);
    SQLBindParameter(hstmt, 1, SQL_PARAM_INPUT, SQL_C_DOUBLE, SQL_DOUBLE, 0, 0, &bud, 0, NULL);
    SQLBindParameter(hstmt, 2, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 50, 0, dBuf, 0, &len);
    if (SQLExecute(hstmt) != SQL_SUCCESS) { outError = getLastStmtError(); resetStmt(); return false; }
    SQLLEN r = 0; SQLRowCount(hstmt, &r); resetStmt();
    if (r == 0) { outError = L"Department not found."; return false; }
    return true;
}

bool DatabaseManager::deleteDepartmentByName(const std::wstring& deptName, std::wstring& outError) {
    outError.clear(); if (!hstmt) return false; resetStmt();
    SQLWCHAR query[] = L"DELETE FROM department WHERE dept_name = ?";
    SQLPrepareW(hstmt, query, SQL_NTS);
    SQLWCHAR dBuf[128]; wcsncpy_s(dBuf, deptName.c_str(), _TRUNCATE); SQLLEN len = SQL_NTS;
    SQLBindParameter(hstmt, 1, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 50, 0, dBuf, 0, &len);
    if (SQLExecute(hstmt) != SQL_SUCCESS) { outError = getLastStmtError(); resetStmt(); return false; }
    SQLLEN r = 0; SQLRowCount(hstmt, &r); resetStmt();
    if (r == 0) { outError = L"Department not found."; return false; }
    return true;
}

bool DatabaseManager::fetchAllCourses(std::vector<CourseRow>& outRows, std::wstring& outError) {
    outRows.clear(); if (!hstmt) return false; resetStmt();
    SQLWCHAR query[] = L"SELECT course_id, title, dept_name, credits FROM course;";
    if (SQLExecDirectW(hstmt, query, SQL_NTS) != SQL_SUCCESS) { outError = getLastStmtError(); resetStmt(); return false; }
    SQLRETURN rc;
    while ((rc = SQLFetch(hstmt)) == SQL_SUCCESS) {
        SQLWCHAR c[64] = {}, t[256] = {}, d[128] = {}; double cr = 0;
        SQLGetData(hstmt, 1, SQL_C_WCHAR, c, sizeof(c), NULL);
        SQLGetData(hstmt, 2, SQL_C_WCHAR, t, sizeof(t), NULL);
        SQLGetData(hstmt, 3, SQL_C_WCHAR, d, sizeof(d), NULL);
        SQLGetData(hstmt, 4, SQL_C_DOUBLE, &cr, 0, NULL);
        outRows.push_back({ c, t, d, cr });
    }
    resetStmt(); return true;
}

bool DatabaseManager::insertCourse(const std::wstring& courseId, const std::wstring& title, const std::wstring& deptName, double credits, std::wstring& outError) {
    outError.clear(); if (!hstmt) return false; resetStmt();
    SQLWCHAR query[] = L"INSERT INTO course (course_id, title, dept_name, credits) VALUES (?, ?, ?, ?)";
    SQLPrepareW(hstmt, query, SQL_NTS);
    SQLWCHAR c[64], t[256], d[128]; double cr = credits; SQLLEN len = SQL_NTS;
    wcsncpy_s(c, courseId.c_str(), _TRUNCATE); wcsncpy_s(t, title.c_str(), _TRUNCATE); wcsncpy_s(d, deptName.c_str(), _TRUNCATE);
    SQLBindParameter(hstmt, 1, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 10, 0, c, 0, &len);
    SQLBindParameter(hstmt, 2, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 50, 0, t, 0, &len);
    SQLBindParameter(hstmt, 3, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 50, 0, d, 0, &len);
    SQLBindParameter(hstmt, 4, SQL_PARAM_INPUT, SQL_C_DOUBLE, SQL_DOUBLE, 0, 0, &cr, 0, NULL);
    if (SQLExecute(hstmt) != SQL_SUCCESS) { outError = getLastStmtError(); resetStmt(); return false; }
    resetStmt(); return true;
}

bool DatabaseManager::deleteCourseById(const std::wstring& courseId, std::wstring& outError) {
    outError.clear(); if (!hstmt) return false; resetStmt();
    SQLWCHAR query[] = L"DELETE FROM course WHERE course_id = ?";
    SQLPrepareW(hstmt, query, SQL_NTS);
    SQLWCHAR c[64]; wcsncpy_s(c, courseId.c_str(), _TRUNCATE); SQLLEN len = SQL_NTS;
    SQLBindParameter(hstmt, 1, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 10, 0, c, 0, &len);
    if (SQLExecute(hstmt) != SQL_SUCCESS) { outError = getLastStmtError(); resetStmt(); return false; }
    SQLLEN r = 0; SQLRowCount(hstmt, &r); resetStmt();
    if (r == 0) { outError = L"Course not found."; return false; }
    return true;
}

bool DatabaseManager::fetchAllInstructors(std::vector<InstructorRow>& outRows, std::wstring& outError) {
    outRows.clear(); if (!hstmt) return false; resetStmt();
    SQLWCHAR query[] = L"SELECT ID, name, dept_name, salary FROM instructor;";
    if (SQLExecDirectW(hstmt, query, SQL_NTS) != SQL_SUCCESS) { outError = getLastStmtError(); resetStmt(); return false; }
    SQLRETURN rc;
    while ((rc = SQLFetch(hstmt)) == SQL_SUCCESS) {
        SQLWCHAR i[64] = {}, n[256] = {}, d[128] = {}; double s = 0;
        SQLGetData(hstmt, 1, SQL_C_WCHAR, i, sizeof(i), NULL);
        SQLGetData(hstmt, 2, SQL_C_WCHAR, n, sizeof(n), NULL);
        SQLGetData(hstmt, 3, SQL_C_WCHAR, d, sizeof(d), NULL);
        SQLGetData(hstmt, 4, SQL_C_DOUBLE, &s, 0, NULL);
        outRows.push_back({ i, n, d, s });
    }
    resetStmt(); return true;
}

bool DatabaseManager::insertInstructor(const std::wstring& id, const std::wstring& name, const std::wstring& deptName, double salary, std::wstring& outError) {
    outError.clear(); if (!hstmt) return false; resetStmt();
    SQLWCHAR query[] = L"INSERT INTO instructor (ID, name, dept_name, salary) VALUES (?, ?, ?, ?)";
    SQLPrepareW(hstmt, query, SQL_NTS);
    SQLWCHAR i[64], n[256], d[128]; double s = salary; SQLLEN len = SQL_NTS;
    wcsncpy_s(i, id.c_str(), _TRUNCATE); wcsncpy_s(n, name.c_str(), _TRUNCATE); wcsncpy_s(d, deptName.c_str(), _TRUNCATE);
    SQLBindParameter(hstmt, 1, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 9, 0, i, 0, &len);
    SQLBindParameter(hstmt, 2, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 50, 0, n, 0, &len);
    SQLBindParameter(hstmt, 3, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 50, 0, d, 0, &len);
    SQLBindParameter(hstmt, 4, SQL_PARAM_INPUT, SQL_C_DOUBLE, SQL_DOUBLE, 0, 0, &s, 0, NULL);
    if (SQLExecute(hstmt) != SQL_SUCCESS) { outError = getLastStmtError(); resetStmt(); return false; }
    resetStmt(); return true;
}

bool DatabaseManager::deleteInstructorById(const std::wstring& id, std::wstring& outError) {
    outError.clear(); if (!hstmt) return false; resetStmt();
    SQLWCHAR query[] = L"DELETE FROM instructor WHERE ID = ?";
    SQLPrepareW(hstmt, query, SQL_NTS);
    SQLWCHAR i[64]; wcsncpy_s(i, id.c_str(), _TRUNCATE); SQLLEN len = SQL_NTS;
    SQLBindParameter(hstmt, 1, SQL_PARAM_INPUT, SQL_C_WCHAR, SQL_WVARCHAR, 9, 0, i, 0, &len);
    if (SQLExecute(hstmt) != SQL_SUCCESS) { outError = getLastStmtError(); resetStmt(); return false; }
    SQLLEN r = 0; SQLRowCount(hstmt, &r); resetStmt();
    if (r == 0) { outError = L"Instructor not found."; return false; }
    return true;
}