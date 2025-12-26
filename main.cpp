#include <windows.h>
#include <string>
#include <vector>
#include <sstream>
#include "DatabaseManager.h"

#pragma comment(lib, "comctl32.lib")

#define IDC_OUTBOX  101 

#define IDC_S_ID    102
#define IDC_S_NAME  103
#define IDC_S_DEPT  104
#define IDC_S_CRED  105
#define IDC_BTN_S_LIST  201
#define IDC_BTN_S_ADD   202
#define IDC_BTN_S_UPD   203
#define IDC_BTN_S_DEL   204

#define IDC_D_NAME  110
#define IDC_D_BUILD 111
#define IDC_D_BUD   112
#define IDC_BTN_D_LIST  210
#define IDC_BTN_D_ADD   211
#define IDC_BTN_D_UPD   212
#define IDC_BTN_D_DEL   213

#define IDC_C_ID    120
#define IDC_C_TITLE 121
#define IDC_C_DEPT  122
#define IDC_C_CRED  123
#define IDC_BTN_C_LIST  220
#define IDC_BTN_C_ADD   221
#define IDC_BTN_C_DEL   222

#define IDC_I_ID    130
#define IDC_I_NAME  131
#define IDC_I_DEPT  132
#define IDC_I_SAL   133
#define IDC_BTN_I_LIST  230
#define IDC_BTN_I_ADD   231
#define IDC_BTN_I_DEL   232

static DatabaseManager g_db;


static std::wstring GetText(HWND hWnd) {
    int len = GetWindowTextLengthW(hWnd);
    std::wstring s(len, L'\0');
    GetWindowTextW(hWnd, &s[0], len + 1);
    return s;
}

static void SetText(HWND hWnd, const std::wstring& s) {
    SetWindowTextW(hWnd, s.c_str());
}

static bool ToInt(const std::wstring& s, int& out) {
    try {
        size_t idx = 0;
        int v = std::stoi(s, &idx);
        if (idx != s.size()) return false;
        out = v;
        return true;
    }
    catch (...) { return false; }
}

static bool ToDouble(const std::wstring& s, double& out) {
    try {
        size_t idx = 0;
        double v = std::stod(s, &idx);
        if (idx != s.size()) return false;
        out = v;
        return true;
    }
    catch (...) { return false; }
}


static void ShowStudents(HWND hOut) {
    std::vector<StudentRow> rows;
    std::wstring err;
    if (!g_db.fetchAllStudents(rows, err)) { SetText(hOut, L"ERROR (Student List):\r\n" + err); return; }

    std::wstringstream ss;
    ss << L"[STUDENT LIST]\r\n";
    ss << L"ID\tName\tDept\tCredits\r\n";
    ss << L"--------------------------------------------------------\r\n";
    for (auto& r : rows) ss << r.id << L"\t" << r.name << L"\t" << r.dept << L"\t" << r.credits << L"\r\n";
    SetText(hOut, ss.str());
}

static void ShowDepartments(HWND hOut) {
    std::vector<DepartmentRow> rows;
    std::wstring err;
    if (!g_db.fetchAllDepartments(rows, err)) { SetText(hOut, L"ERROR (Dept List):\r\n" + err); return; }

    std::wstringstream ss;
    ss << L"[DEPARTMENT LIST]\r\n";
    ss << L"Name\tBuilding\tBudget\r\n";
    ss << L"--------------------------------------------------------\r\n";
    for (auto& r : rows) ss << r.dept_name << L"\t" << r.building << L"\t" << r.budget << L"\r\n";
    SetText(hOut, ss.str());
}

static void ShowCourses(HWND hOut) {
    std::vector<CourseRow> rows;
    std::wstring err;
    if (!g_db.fetchAllCourses(rows, err)) { SetText(hOut, L"ERROR (Course List):\r\n" + err); return; }

    std::wstringstream ss;
    ss << L"[COURSE LIST]\r\n";
    ss << L"ID\tTitle\tDept\tCredits\r\n";
    ss << L"--------------------------------------------------------\r\n";
    for (auto& r : rows) ss << r.course_id << L"\t" << r.title << L"\t" << r.dept_name << L"\t" << r.credits << L"\r\n";
    SetText(hOut, ss.str());
}

static void ShowInstructors(HWND hOut) {
    std::vector<InstructorRow> rows;
    std::wstring err;
    if (!g_db.fetchAllInstructors(rows, err)) { SetText(hOut, L"ERROR (Instructor List):\r\n" + err); return; }

    std::wstringstream ss;
    ss << L"[INSTRUCTOR LIST]\r\n";
    ss << L"ID\tName\tDept\tSalary\r\n";
    ss << L"--------------------------------------------------------\r\n";
    for (auto& r : rows) ss << r.id << L"\t" << r.name << L"\t" << r.dept_name << L"\t" << r.salary << L"\r\n";
    SetText(hOut, ss.str());
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HWND hOut;

    static HWND sId, sName, sDept, sCred;
    static HWND dName, dBuild, dBud;
    static HWND cId, cTitle, cDept, cCred;
    static HWND iId, iName, iDept, iSal;

    switch (msg) {
    case WM_CREATE: {
        int y = 10;

        CreateWindowW(L"STATIC", L"STUDENT", WS_CHILD | WS_VISIBLE, 20, y, 200, 20, hwnd, NULL, NULL, NULL); y += 25;

        CreateWindowW(L"STATIC", L"ID:", WS_CHILD | WS_VISIBLE, 20, y, 80, 20, hwnd, NULL, NULL, NULL);
        sId = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 100, y - 2, 180, 22, hwnd, (HMENU)IDC_S_ID, NULL, NULL);
        CreateWindowW(L"STATIC", L"Name:", WS_CHILD | WS_VISIBLE, 300, y, 80, 20, hwnd, NULL, NULL, NULL);
        sName = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 380, y - 2, 180, 22, hwnd, (HMENU)IDC_S_NAME, NULL, NULL);
        y += 28;

        CreateWindowW(L"STATIC", L"Dept:", WS_CHILD | WS_VISIBLE, 20, y, 80, 20, hwnd, NULL, NULL, NULL);
        sDept = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 100, y - 2, 180, 22, hwnd, (HMENU)IDC_S_DEPT, NULL, NULL);
        CreateWindowW(L"STATIC", L"Credits:", WS_CHILD | WS_VISIBLE, 300, y, 80, 20, hwnd, NULL, NULL, NULL);
        sCred = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 380, y - 2, 180, 22, hwnd, (HMENU)IDC_S_CRED, NULL, NULL);
        y += 28;

        CreateWindowW(L"BUTTON", L"List", WS_CHILD | WS_VISIBLE, 580, y - 56, 80, 24, hwnd, (HMENU)IDC_BTN_S_LIST, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Insert", WS_CHILD | WS_VISIBLE, 580, y - 28, 80, 24, hwnd, (HMENU)IDC_BTN_S_ADD, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Update", WS_CHILD | WS_VISIBLE, 670, y - 56, 80, 24, hwnd, (HMENU)IDC_BTN_S_UPD, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Delete", WS_CHILD | WS_VISIBLE, 670, y - 28, 80, 24, hwnd, (HMENU)IDC_BTN_S_DEL, NULL, NULL);
        y += 15;

        CreateWindowW(L"STATIC", L"DEPARTMENT", WS_CHILD | WS_VISIBLE, 20, y, 200, 20, hwnd, NULL, NULL, NULL); y += 25;

        CreateWindowW(L"STATIC", L"Name:", WS_CHILD | WS_VISIBLE, 20, y, 80, 20, hwnd, NULL, NULL, NULL);
        dName = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 100, y - 2, 180, 22, hwnd, (HMENU)IDC_D_NAME, NULL, NULL);
        CreateWindowW(L"STATIC", L"Building:", WS_CHILD | WS_VISIBLE, 300, y, 80, 20, hwnd, NULL, NULL, NULL);
        dBuild = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 380, y - 2, 180, 22, hwnd, (HMENU)IDC_D_BUILD, NULL, NULL);
        y += 28;

        CreateWindowW(L"STATIC", L"Budget:", WS_CHILD | WS_VISIBLE, 20, y, 80, 20, hwnd, NULL, NULL, NULL);
        dBud = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 100, y - 2, 180, 22, hwnd, (HMENU)IDC_D_BUD, NULL, NULL);

        CreateWindowW(L"BUTTON", L"List", WS_CHILD | WS_VISIBLE, 580, y - 28, 80, 24, hwnd, (HMENU)IDC_BTN_D_LIST, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Insert", WS_CHILD | WS_VISIBLE, 670, y - 28, 80, 24, hwnd, (HMENU)IDC_BTN_D_ADD, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Update Budget", WS_CHILD | WS_VISIBLE, 580, y, 170, 24, hwnd, (HMENU)IDC_BTN_D_UPD, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Delete", WS_CHILD | WS_VISIBLE, 670, y + 28, 80, 24, hwnd, (HMENU)IDC_BTN_D_DEL, NULL, NULL);
        y += 55;

        CreateWindowW(L"STATIC", L"COURSE", WS_CHILD | WS_VISIBLE, 20, y, 200, 20, hwnd, NULL, NULL, NULL); y += 25;

        CreateWindowW(L"STATIC", L"CourseID:", WS_CHILD | WS_VISIBLE, 20, y, 80, 20, hwnd, NULL, NULL, NULL);
        cId = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 100, y - 2, 180, 22, hwnd, (HMENU)IDC_C_ID, NULL, NULL);
        CreateWindowW(L"STATIC", L"Title:", WS_CHILD | WS_VISIBLE, 300, y, 80, 20, hwnd, NULL, NULL, NULL);
        cTitle = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 380, y - 2, 180, 22, hwnd, (HMENU)IDC_C_TITLE, NULL, NULL);
        y += 28;

        CreateWindowW(L"STATIC", L"Dept:", WS_CHILD | WS_VISIBLE, 20, y, 80, 20, hwnd, NULL, NULL, NULL);
        cDept = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 100, y - 2, 180, 22, hwnd, (HMENU)IDC_C_DEPT, NULL, NULL);
        CreateWindowW(L"STATIC", L"Credits:", WS_CHILD | WS_VISIBLE, 300, y, 80, 20, hwnd, NULL, NULL, NULL);
        cCred = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 380, y - 2, 180, 22, hwnd, (HMENU)IDC_C_CRED, NULL, NULL);

        CreateWindowW(L"BUTTON", L"List", WS_CHILD | WS_VISIBLE, 580, y - 28, 80, 24, hwnd, (HMENU)IDC_BTN_C_LIST, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Insert", WS_CHILD | WS_VISIBLE, 670, y - 28, 80, 24, hwnd, (HMENU)IDC_BTN_C_ADD, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Delete", WS_CHILD | WS_VISIBLE, 580, y, 170, 24, hwnd, (HMENU)IDC_BTN_C_DEL, NULL, NULL);
        y += 45;
        CreateWindowW(L"STATIC", L"INSTRUCTOR", WS_CHILD | WS_VISIBLE, 20, y, 200, 20, hwnd, NULL, NULL, NULL); y += 25;

        CreateWindowW(L"STATIC", L"ID:", WS_CHILD | WS_VISIBLE, 20, y, 80, 20, hwnd, NULL, NULL, NULL);
        iId = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 100, y - 2, 180, 22, hwnd, (HMENU)IDC_I_ID, NULL, NULL);
        CreateWindowW(L"STATIC", L"Name:", WS_CHILD | WS_VISIBLE, 300, y, 80, 20, hwnd, NULL, NULL, NULL);
        iName = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 380, y - 2, 180, 22, hwnd, (HMENU)IDC_I_NAME, NULL, NULL);
        y += 28;

        CreateWindowW(L"STATIC", L"Dept:", WS_CHILD | WS_VISIBLE, 20, y, 80, 20, hwnd, NULL, NULL, NULL);
        iDept = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 100, y - 2, 180, 22, hwnd, (HMENU)IDC_I_DEPT, NULL, NULL);
        CreateWindowW(L"STATIC", L"Salary:", WS_CHILD | WS_VISIBLE, 300, y, 80, 20, hwnd, NULL, NULL, NULL);
        iSal = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 380, y - 2, 180, 22, hwnd, (HMENU)IDC_I_SAL, NULL, NULL);

        CreateWindowW(L"BUTTON", L"List", WS_CHILD | WS_VISIBLE, 580, y - 28, 80, 24, hwnd, (HMENU)IDC_BTN_I_LIST, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Insert", WS_CHILD | WS_VISIBLE, 670, y - 28, 80, 24, hwnd, (HMENU)IDC_BTN_I_ADD, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Delete", WS_CHILD | WS_VISIBLE, 580, y, 170, 24, hwnd, (HMENU)IDC_BTN_I_DEL, NULL, NULL);
        y += 50;

        hOut = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER |
            ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL,
            20, y, 730, 230, hwnd, (HMENU)IDC_OUTBOX, NULL, NULL);

        if (!g_db.connect()) {
            MessageBoxW(hwnd, L"Database Connection Failed!\nCheck SQL Server & Connection String.", L"Error", MB_ICONERROR);
        }
        else {
            SetText(hOut, L"Connected to Database.\r\nUse buttons to manage records.");
        }
        break;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);

        if (id == IDC_BTN_S_LIST) ShowStudents(hOut);
        else if (id == IDC_BTN_S_ADD) {
            auto sid = GetText(sId); auto name = GetText(sName); auto dept = GetText(sDept); auto credStr = GetText(sCred); int cred = 0;
            if (sid.empty() || name.empty() || dept.empty() || credStr.empty()) { MessageBoxW(hwnd, L"Fill all Student fields.", L"Warning", MB_ICONWARNING); break; }
            if (!ToInt(credStr, cred)) { MessageBoxW(hwnd, L"Credits must be integer.", L"Warning", MB_ICONWARNING); break; }
            std::wstring err;
            if (!g_db.insertStudent(sid, name, dept, cred, err)) MessageBoxW(hwnd, (L"Error:\n" + err).c_str(), L"DB Error", MB_ICONERROR);
            else { MessageBoxW(hwnd, L"Student Inserted.", L"Success", MB_ICONINFORMATION); ShowStudents(hOut); }
        }
        else if (id == IDC_BTN_S_UPD) {
            auto sid = GetText(sId); auto credStr = GetText(sCred); int cred = 0;
            if (sid.empty() || credStr.empty()) { MessageBoxW(hwnd, L"Enter Student ID and new Credits.", L"Warning", MB_ICONWARNING); break; }
            if (!ToInt(credStr, cred)) { MessageBoxW(hwnd, L"Credits must be integer.", L"Warning", MB_ICONWARNING); break; }
            std::wstring err;
            if (!g_db.updateStudentCredits(sid, cred, err)) MessageBoxW(hwnd, (L"Error:\n" + err).c_str(), L"DB Error", MB_ICONERROR);
            else { MessageBoxW(hwnd, L"Student Updated.", L"Success", MB_ICONINFORMATION); ShowStudents(hOut); }
        }
        else if (id == IDC_BTN_S_DEL) {
            auto sid = GetText(sId);
            if (sid.empty()) { MessageBoxW(hwnd, L"Enter Student ID.", L"Warning", MB_ICONWARNING); break; }
            if (MessageBoxW(hwnd, L"Delete this student?", L"Confirm", MB_YESNO | MB_ICONQUESTION) != IDYES) break;
            std::wstring err;
            if (!g_db.deleteStudentById(sid, err)) MessageBoxW(hwnd, (L"Error:\n" + err).c_str(), L"DB Error", MB_ICONERROR);
            else { MessageBoxW(hwnd, L"Student Deleted.", L"Success", MB_ICONINFORMATION); ShowStudents(hOut); }
        }

        else if (id == IDC_BTN_D_LIST) ShowDepartments(hOut);
        else if (id == IDC_BTN_D_ADD) {
            auto dn = GetText(dName); auto b = GetText(dBuild); auto bs = GetText(dBud); double budget = 0.0;
            if (dn.empty() || b.empty() || bs.empty()) { MessageBoxW(hwnd, L"Fill all Dept fields.", L"Warning", MB_ICONWARNING); break; }
            if (!ToDouble(bs, budget)) { MessageBoxW(hwnd, L"Budget must be numeric.", L"Warning", MB_ICONWARNING); break; }
            std::wstring err;
            if (!g_db.insertDepartment(dn, b, budget, err)) MessageBoxW(hwnd, err.c_str(), L"Error", MB_ICONERROR);
            else ShowDepartments(hOut);
        }
        else if (id == IDC_BTN_D_UPD) {
            auto dn = GetText(dName); auto bs = GetText(dBud); double budget = 0.0;
            if (dn.empty() || bs.empty()) { MessageBoxW(hwnd, L"Enter Dept Name and new Budget.", L"Warning", MB_ICONWARNING); break; }
            if (!ToDouble(bs, budget)) break;
            std::wstring err;
            if (!g_db.updateDepartmentBudget(dn, budget, err)) MessageBoxW(hwnd, err.c_str(), L"Error", MB_ICONERROR);
            else ShowDepartments(hOut);
        }
        else if (id == IDC_BTN_D_DEL) {
            auto dn = GetText(dName);
            if (dn.empty()) break;
            std::wstring err;
            if (!g_db.deleteDepartmentByName(dn, err)) MessageBoxW(hwnd, err.c_str(), L"Error", MB_ICONERROR);
            else ShowDepartments(hOut);
        }

        else if (id == IDC_BTN_C_LIST) ShowCourses(hOut);
        else if (id == IDC_BTN_C_ADD) {
            auto cid = GetText(cId); auto t = GetText(cTitle); auto dn = GetText(cDept); auto cs = GetText(cCred); double cr = 0;
            if (cid.empty() || t.empty() || dn.empty() || cs.empty()) break;
            if (!ToDouble(cs, cr)) break;
            std::wstring err;
            if (!g_db.insertCourse(cid, t, dn, cr, err)) MessageBoxW(hwnd, err.c_str(), L"Error", MB_ICONERROR);
            else ShowCourses(hOut);
        }
        else if (id == IDC_BTN_C_DEL) {
            auto cid = GetText(cId);
            if (cid.empty()) break;
            std::wstring err;
            if (!g_db.deleteCourseById(cid, err)) MessageBoxW(hwnd, err.c_str(), L"Error", MB_ICONERROR);
            else ShowCourses(hOut);
        }

        else if (id == IDC_BTN_I_LIST) ShowInstructors(hOut);
        else if (id == IDC_BTN_I_ADD) {
            auto iid = GetText(iId); auto n = GetText(iName); auto dn = GetText(iDept); auto ss = GetText(iSal); double sal = 0;
            if (iid.empty() || n.empty() || dn.empty() || ss.empty()) break;
            if (!ToDouble(ss, sal)) break;
            std::wstring err;
            if (!g_db.insertInstructor(iid, n, dn, sal, err)) MessageBoxW(hwnd, err.c_str(), L"Error", MB_ICONERROR);
            else ShowInstructors(hOut);
        }
        else if (id == IDC_BTN_I_DEL) {
            auto iid = GetText(iId);
            if (iid.empty()) break;
            std::wstring err;
            if (!g_db.deleteInstructorById(iid, err)) MessageBoxW(hwnd, err.c_str(), L"Error", MB_ICONERROR);
            else ShowInstructors(hOut);
        }

        break;
    }

    case WM_DESTROY:
        g_db.disconnect();
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"UniversityAppClass";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0, CLASS_NAME, L"University Database System - Lab 7",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VSCROLL,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 950,
        NULL, NULL, hInstance, NULL
    );

    if (!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}