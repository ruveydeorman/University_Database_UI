#pragma once
#include <windows.h>
#include <sql.h>
#include <sqlext.h>
#include <iostream>
#include <string>
#include <vector>

struct StudentRow {
    std::wstring id;
    std::wstring name;
    std::wstring dept;
    int credits;
};

struct DepartmentRow {
    std::wstring dept_name;
    std::wstring building;
    double budget;
};

struct CourseRow {
    std::wstring course_id;
    std::wstring title;
    std::wstring dept_name;
    double credits;
};

struct InstructorRow {
    std::wstring id;
    std::wstring name;
    std::wstring dept_name;
    double salary;
};

class DatabaseManager {
private:
    SQLHENV henv;
    SQLHDBC hdbc;
    SQLHSTMT hstmt;

    std::wstring getLastStmtError();

    void resetStmt();

public:
    DatabaseManager();
    ~DatabaseManager();

    bool connect();
    void disconnect();

    bool fetchAllStudents(std::vector<StudentRow>& outRows, std::wstring& outError);
    bool insertStudent(const std::wstring& id, const std::wstring& name, const std::wstring& dept, int credits, std::wstring& outError);
    bool updateStudentCredits(const std::wstring& id, int newCredits, std::wstring& outError);
    bool deleteStudentById(const std::wstring& id, std::wstring& outError);

    bool fetchAllDepartments(std::vector<DepartmentRow>& outRows, std::wstring& outError);
    bool insertDepartment(const std::wstring& deptName, const std::wstring& building, double budget, std::wstring& outError);
    bool updateDepartmentBudget(const std::wstring& deptName, double newBudget, std::wstring& outError);
    bool deleteDepartmentByName(const std::wstring& deptName, std::wstring& outError);

    bool fetchAllCourses(std::vector<CourseRow>& outRows, std::wstring& outError);
    bool insertCourse(const std::wstring& courseId, const std::wstring& title, const std::wstring& deptName, double credits, std::wstring& outError);
    bool deleteCourseById(const std::wstring& courseId, std::wstring& outError);

    bool fetchAllInstructors(std::vector<InstructorRow>& outRows, std::wstring& outError);
    bool insertInstructor(const std::wstring& id, const std::wstring& name, const std::wstring& deptName, double salary, std::wstring& outError);
    bool deleteInstructorById(const std::wstring& id, std::wstring& outError);
};