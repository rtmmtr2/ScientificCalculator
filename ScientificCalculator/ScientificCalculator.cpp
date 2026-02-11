#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <string>
#include <sstream>
#include <cmath>
#include <vector>
#include <map>
#include <stack>
#include <iomanip>
#include <cctype>
#include <algorithm>
#include <strsafe.h>
#include "ScientificCalculator.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(linker, "\"/manifestdependency:type='win32' \
name='Microsoft.Windows.Common-Controls' version='6.0.0.0' \
processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

// 常量定义
#define ID_BUTTON_BASE 1000
#define ID_DISPLAY 2000
#define ID_HISTORY 2001
#define ID_STATUS 2002

// 计算模式
enum CalcMode {
    MODE_DECIMAL,
    MODE_HEXADECIMAL,
    MODE_OCTAL,
    MODE_BINARY
};

// 全局变量
static HWND g_hwndMain;
static HWND g_hwndDisplay;
static HWND g_hwndHistory;
static HWND g_hwndStatus;
static CalcMode g_currentMode = MODE_DECIMAL;
static std::string g_currentInput = "";
static std::string g_currentResult = "0";
static std::vector<std::string> g_calculationHistory;
static bool g_isRadians = true;
static bool g_isShowingResult = false;
static double g_memoryValue = 0.0;
static bool g_memoryUsed = false;

// 按钮定义
struct CalculatorButton {
    int id;
    const wchar_t* label;
    const char* command;
    int row, col;
    int width, height;
    bool isFunction;
    bool isNumber;
    bool isOperator;
    COLORREF bgColor;
    COLORREF textColor;
};

// 颜色定义
const COLORREF COLOR_BLUE = RGB(70, 130, 200);
const COLORREF COLOR_GREEN = RGB(70, 180, 120);
const COLORREF COLOR_RED = RGB(220, 80, 80);
const COLORREF COLOR_ORANGE = RGB(240, 160, 60);
const COLORREF COLOR_PURPLE = RGB(160, 100, 220);
const COLORREF COLOR_DARKGRAY = RGB(60, 60, 70);
const COLORREF COLOR_LIGHTGRAY = RGB(180, 180, 190);
const COLORREF COLOR_BLACK = RGB(0, 0, 0);
const COLORREF COLOR_WHITE = RGB(255, 255, 255);

// 优化后的按钮布局 - 科学计算器
CalculatorButton g_buttons[] = {
    // 第一行：基本函数
    {ID_BUTTON_BASE + 0, L"sin", "sin", 0, 0, 1, 1, true, false, false, COLOR_BLUE, COLOR_WHITE},
    {ID_BUTTON_BASE + 1, L"cos", "cos", 0, 1, 1, 1, true, false, false, COLOR_BLUE, COLOR_WHITE},
    {ID_BUTTON_BASE + 2, L"tan", "tan", 0, 2, 1, 1, true, false, false, COLOR_BLUE, COLOR_WHITE},
    {ID_BUTTON_BASE + 3, L"log", "log10", 0, 3, 1, 1, true, false, false, COLOR_GREEN, COLOR_WHITE},
    {ID_BUTTON_BASE + 4, L"ln", "ln", 0, 4, 1, 1, true, false, false, COLOR_GREEN, COLOR_WHITE},
    {ID_BUTTON_BASE + 5, L"π", "pi", 0, 5, 1, 1, true, false, false, COLOR_PURPLE, COLOR_WHITE},

    // 第二行：高级函数
    {ID_BUTTON_BASE + 6, L"asin", "asin", 1, 0, 1, 1, true, false, false, COLOR_BLUE, COLOR_WHITE},
    {ID_BUTTON_BASE + 7, L"acos", "acos", 1, 1, 1, 1, true, false, false, COLOR_BLUE, COLOR_WHITE},
    {ID_BUTTON_BASE + 8, L"atan", "atan", 1, 2, 1, 1, true, false, false, COLOR_BLUE, COLOR_WHITE},
    {ID_BUTTON_BASE + 9, L"x²", "square", 1, 3, 1, 1, true, false, false, COLOR_GREEN, COLOR_WHITE},
    {ID_BUTTON_BASE + 10, L"√", "sqrt", 1, 4, 1, 1, true, false, false, COLOR_GREEN, COLOR_WHITE},
    {ID_BUTTON_BASE + 11, L"xʸ", "power", 1, 5, 1, 1, true, false, false, COLOR_GREEN, COLOR_WHITE},

    // 第三行：内存功能
    {ID_BUTTON_BASE + 12, L"MC", "memory_clear", 2, 0, 1, 1, true, false, false, COLOR_PURPLE, COLOR_WHITE},
    {ID_BUTTON_BASE + 13, L"MR", "memory_recall", 2, 1, 1, 1, true, false, false, COLOR_PURPLE, COLOR_WHITE},
    {ID_BUTTON_BASE + 14, L"M+", "memory_add", 2, 2, 1, 1, true, false, false, COLOR_PURPLE, COLOR_WHITE},
    {ID_BUTTON_BASE + 15, L"M-", "memory_subtract", 2, 3, 1, 1, true, false, false, COLOR_PURPLE, COLOR_WHITE},
    {ID_BUTTON_BASE + 16, L"MS", "memory_store", 2, 4, 1, 1, true, false, false, COLOR_PURPLE, COLOR_WHITE},
    {ID_BUTTON_BASE + 17, L"M▽", "memory_menu", 2, 5, 1, 1, true, false, false, COLOR_PURPLE, COLOR_WHITE},

    // 第四行：清除和括号
    {ID_BUTTON_BASE + 18, L"(", "(", 3, 0, 1, 1, true, false, false, COLOR_DARKGRAY, COLOR_WHITE},
    {ID_BUTTON_BASE + 19, L")", ")", 3, 1, 1, 1, true, false, false, COLOR_DARKGRAY, COLOR_WHITE},
    {ID_BUTTON_BASE + 20, L"⌫", "backspace", 3, 2, 1, 1, true, false, false, COLOR_RED, COLOR_WHITE},
    {ID_BUTTON_BASE + 21, L"CE", "clear_entry", 3, 3, 1, 1, true, false, false, COLOR_RED, COLOR_WHITE},
    {ID_BUTTON_BASE + 22, L"C", "clear_all", 3, 4, 1, 1, true, false, false, COLOR_RED, COLOR_WHITE},
    {ID_BUTTON_BASE + 23, L"±", "plus_minus", 3, 5, 1, 1, true, false, false, COLOR_DARKGRAY, COLOR_WHITE},

    // 第五行：数字7-9和运算符
    {ID_BUTTON_BASE + 24, L"7", "7", 4, 0, 1, 1, false, true, false, COLOR_LIGHTGRAY, COLOR_BLACK},
    {ID_BUTTON_BASE + 25, L"8", "8", 4, 1, 1, 1, false, true, false, COLOR_LIGHTGRAY, COLOR_BLACK},
    {ID_BUTTON_BASE + 26, L"9", "9", 4, 2, 1, 1, false, true, false, COLOR_LIGHTGRAY, COLOR_BLACK},
    {ID_BUTTON_BASE + 27, L"÷", "/", 4, 3, 1, 1, true, false, false, COLOR_ORANGE, COLOR_WHITE},
    {ID_BUTTON_BASE + 28, L"1/x", "reciprocal", 4, 4, 1, 1, true, false, false, COLOR_GREEN, COLOR_WHITE},
    {ID_BUTTON_BASE + 29, L"n!", "factorial", 4, 5, 1, 1, true, false, false, COLOR_GREEN, COLOR_WHITE},

    // 第六行：数字4-6和运算符
    {ID_BUTTON_BASE + 30, L"4", "4", 5, 0, 1, 1, false, true, false, COLOR_LIGHTGRAY, COLOR_BLACK},
    {ID_BUTTON_BASE + 31, L"5", "5", 5, 1, 1, 1, false, true, false, COLOR_LIGHTGRAY, COLOR_BLACK},
    {ID_BUTTON_BASE + 32, L"6", "6", 5, 2, 1, 1, false, true, false, COLOR_LIGHTGRAY, COLOR_BLACK},
    {ID_BUTTON_BASE + 33, L"×", "*", 5, 3, 1, 1, true, false, false, COLOR_ORANGE, COLOR_WHITE},
    {ID_BUTTON_BASE + 34, L"sinh", "sinh", 5, 4, 1, 1, true, false, false, COLOR_BLUE, COLOR_WHITE},
    {ID_BUTTON_BASE + 35, L"cosh", "cosh", 5, 5, 1, 1, true, false, false, COLOR_BLUE, COLOR_WHITE},

    // 第七行：数字1-3和运算符
    {ID_BUTTON_BASE + 36, L"1", "1", 6, 0, 1, 1, false, true, false, COLOR_LIGHTGRAY, COLOR_BLACK},
    {ID_BUTTON_BASE + 37, L"2", "2", 6, 1, 1, 1, false, true, false, COLOR_LIGHTGRAY, COLOR_BLACK},
    {ID_BUTTON_BASE + 38, L"3", "3", 6, 2, 1, 1, false, true, false, COLOR_LIGHTGRAY, COLOR_BLACK},
    {ID_BUTTON_BASE + 39, L"-", "-", 6, 3, 1, 1, true, false, false, COLOR_ORANGE, COLOR_WHITE},
    {ID_BUTTON_BASE + 40, L"tanh", "tanh", 6, 4, 1, 1, true, false, false, COLOR_BLUE, COLOR_WHITE},
    {ID_BUTTON_BASE + 41, L"exp", "exp", 6, 5, 1, 1, true, false, false, COLOR_GREEN, COLOR_WHITE},

    // 第八行：数字0、小数点、等于和加号
    {ID_BUTTON_BASE + 42, L"0", "0", 7, 0, 2, 1, false, true, false, COLOR_LIGHTGRAY, COLOR_BLACK},
    {ID_BUTTON_BASE + 43, L".", ".", 7, 2, 1, 1, true, false, false, COLOR_LIGHTGRAY, COLOR_BLACK},
    {ID_BUTTON_BASE + 44, L"+", "+", 7, 3, 1, 1, true, false, false, COLOR_ORANGE, COLOR_WHITE},
    {ID_BUTTON_BASE + 45, L"=", "equals", 7, 4, 2, 1, true, false, false, COLOR_ORANGE, COLOR_WHITE},

    // 第九行：模式切换和其他功能
    {ID_BUTTON_BASE + 46, L"DEC", "mode_decimal", 8, 0, 1, 1, true, false, false, COLOR_DARKGRAY, COLOR_WHITE},
    {ID_BUTTON_BASE + 47, L"HEX", "mode_hex", 8, 1, 1, 1, true, false, false, COLOR_DARKGRAY, COLOR_WHITE},
    {ID_BUTTON_BASE + 48, L"OCT", "mode_octal", 8, 2, 1, 1, true, false, false, COLOR_DARKGRAY, COLOR_WHITE},
    {ID_BUTTON_BASE + 49, L"BIN", "mode_binary", 8, 3, 1, 1, true, false, false, COLOR_DARKGRAY, COLOR_WHITE},
    {ID_BUTTON_BASE + 50, L"RAD", "toggle_radians", 8, 4, 1, 1, true, false, false, COLOR_DARKGRAY, COLOR_WHITE},
    {ID_BUTTON_BASE + 51, L"DEG", "toggle_degrees", 8, 5, 1, 1, true, false, false, COLOR_DARKGRAY, COLOR_WHITE}
};

// 函数声明
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK ButtonProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
void CreateControls(HWND hwnd);
void UpdateDisplay();
void UpdateHistory();
void UpdateStatus();
void HandleButtonCommand(const char* command);
void AppendToInput(const std::string& text);
void ClearAll();
void ClearEntry();
void Backspace();
double EvaluateExpression(const std::string& expr);
double EvaluateMathFunction(const std::string& func, double value);
double DegreesToRadians(double degrees);
double RadiansToDegrees(double radians);
double Factorial(int n);
std::string FormatNumber(double value, CalcMode mode = MODE_DECIMAL);
void AddToHistory(const std::string& expr, double result);
void SetMode(CalcMode mode);
void ToggleAngleMode();
void MemoryStore(double value);
void MemoryRecall();
void MemoryAdd(double value);
void MemorySubtract(double value);
void MemoryClear();
void CreateMenu(HWND hwnd);
void ShowAboutDialog(HWND hwnd);
void DrawButton(HDC hdc, HWND hwnd, CalculatorButton* btn);
HFONT CreateButtonFont(HWND hwnd, CalculatorButton* btn);

// 全局字体句柄
static HFONT g_hDisplayFont = NULL;
static HFONT g_hHistoryFont = NULL;
static HFONT g_hStatusFont = NULL;

// 程序入口点
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    PSTR szCmdLine, int iCmdShow) {

    // 初始化公共控件
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_WIN95_CLASSES | ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icex);

    const wchar_t CLASS_NAME[] = L"ScientificCalculatorClass";

    // 使用WNDCLASSEX正确设置窗口类
    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;

    // 尝试加载自定义图标，如果没有则使用系统默认
    wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_SCIENTIFICCALCULATOR));
    if (!wc.hIcon) {
        wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    }

    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(240, 240, 245));
    wc.lpszMenuName = NULL;
    wc.lpszClassName = CLASS_NAME;
    wc.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_SCIENTIFICCALCULATOR));

    if (!RegisterClassEx(&wc)) {
        MessageBox(NULL, L"窗口注册失败!", L"错误", MB_ICONERROR);
        return 0;
    }

    // 创建主窗口
    g_hwndMain = CreateWindowEx(
        0,
        CLASS_NAME,
        L"ScientificCalculator - 科学计算器",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_THICKFRAME,
        CW_USEDEFAULT, CW_USEDEFAULT,
        615, 780,
        NULL, NULL, hInstance, NULL);

    if (g_hwndMain == NULL) {
        MessageBox(NULL, L"窗口创建失败!", L"错误", MB_ICONERROR);
        return 0;
    }

    ShowWindow(g_hwndMain, iCmdShow);
    UpdateWindow(g_hwndMain);

    // 消息循环
    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // 清理字体资源
    if (g_hDisplayFont) DeleteObject(g_hDisplayFont);
    if (g_hHistoryFont) DeleteObject(g_hHistoryFont);
    if (g_hStatusFont) DeleteObject(g_hStatusFont);

    return 0;
}

// 按钮子类化窗口过程
LRESULT CALLBACK ButtonProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        // 获取按钮ID并找到对应的按钮信息
        int id = GetDlgCtrlID(hwnd);
        if (id >= ID_BUTTON_BASE && id <= ID_BUTTON_BASE + 100) {
            int buttonIndex = id - ID_BUTTON_BASE;
            if (buttonIndex < sizeof(g_buttons) / sizeof(g_buttons[0])) {
                // 绘制自定义按钮
                DrawButton(hdc, hwnd, &g_buttons[buttonIndex]);
                EndPaint(hwnd, &ps);
                return 0;
            }
        }

        EndPaint(hwnd, &ps);
        break;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, ButtonProc, uIdSubclass);
        break;
    }

    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

// 创建按钮字体 - 简化版本，所有按钮都使用20号字体
HFONT CreateButtonFont(HWND hwnd, CalculatorButton* btn) {
    // 所有按钮都使用20号字体
    // 根据按钮类型设置不同的粗细
    int fontWeight = FW_NORMAL;

    if (btn->isNumber) {
        fontWeight = FW_BOLD;  // 数字按钮加粗
    }
    else if (btn->isOperator) {
        fontWeight = FW_BOLD;  // 运算符按钮加粗
    }
    else if (btn->isFunction) {
        fontWeight = FW_SEMIBOLD;  // 函数按钮半粗
    }
    else {
        fontWeight = FW_NORMAL;  // 其他按钮正常
    }

    // 创建字体
    return CreateFont(
        30, 0, 0, 0,          // 字体高度20
        fontWeight,
        FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE,
        L"Segoe UI");
}

// 绘制按钮
void DrawButton(HDC hdc, HWND hwnd, CalculatorButton* btn) {
    RECT rect;
    GetClientRect(hwnd, &rect);

    // 创建内存DC
    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, rect.right, rect.bottom);
    HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

    // 填充背景
    HBRUSH bgBrush = CreateSolidBrush(btn->bgColor);
    FillRect(memDC, &rect, bgBrush);
    DeleteObject(bgBrush);

    // 绘制边框
    HPEN borderPen = CreatePen(PS_SOLID, 1,
        (btn->bgColor != COLOR_LIGHTGRAY) ? RGB(100, 100, 100) : RGB(180, 180, 180));
    HPEN oldPen = (HPEN)SelectObject(memDC, borderPen);

    MoveToEx(memDC, rect.left, rect.top, NULL);
    LineTo(memDC, rect.right - 1, rect.top);
    LineTo(memDC, rect.right - 1, rect.bottom - 1);
    LineTo(memDC, rect.left, rect.bottom - 1);
    LineTo(memDC, rect.left, rect.top);

    SelectObject(memDC, oldPen);
    DeleteObject(borderPen);

    // 设置字体 - 所有按钮都使用20号字体
    HFONT hFont = CreateButtonFont(hwnd, btn);
    HFONT oldFont = (HFONT)SelectObject(memDC, hFont);

    // 设置文本颜色
    SetTextColor(memDC, btn->textColor);
    SetBkMode(memDC, TRANSPARENT);

    // 绘制文本
    DrawText(memDC, btn->label, -1, &rect,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // 恢复并删除字体
    SelectObject(memDC, oldFont);
    DeleteObject(hFont);

    // 复制到屏幕
    BitBlt(hdc, 0, 0, rect.right, rect.bottom, memDC, 0, 0, SRCCOPY);

    // 清理
    SelectObject(memDC, oldBitmap);
    DeleteObject(memBitmap);
    DeleteDC(memDC);
}

// 窗口过程
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        CreateControls(hwnd);
        CreateMenu(hwnd);
        UpdateDisplay();
        UpdateStatus();
        return 0;

    case WM_COMMAND: {
        int id = LOWORD(wParam);

        // 处理按钮点击
        if (id >= ID_BUTTON_BASE && id <= ID_BUTTON_BASE + 100) {
            int buttonIndex = id - ID_BUTTON_BASE;
            if (buttonIndex < sizeof(g_buttons) / sizeof(g_buttons[0])) {
                HandleButtonCommand(g_buttons[buttonIndex].command);
            }
        }

        // 处理菜单命令
        switch (id) {
        case 1:  // 文件->退出
            DestroyWindow(hwnd);
            break;
        case 2:  // 编辑->复制
            if (OpenClipboard(hwnd)) {
                EmptyClipboard();
                std::string text = g_isShowingResult ? g_currentResult : g_currentInput;
                if (text.empty()) text = "0";

                HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, text.length() + 1);
                if (hMem) {
                    char* pMem = (char*)GlobalLock(hMem);
                    strcpy_s(pMem, text.length() + 1, text.c_str());
                    GlobalUnlock(hMem);
                    SetClipboardData(CF_TEXT, hMem);
                }
                CloseClipboard();
            }
            break;
        case 3:  // 编辑->粘贴
            if (OpenClipboard(hwnd)) {
                HANDLE hData = GetClipboardData(CF_TEXT);
                if (hData) {
                    char* pText = (char*)GlobalLock(hData);
                    if (pText) {
                        AppendToInput(pText);
                        GlobalUnlock(hData);
                    }
                }
                CloseClipboard();
            }
            break;
        case 4:  // 编辑->清除历史
            g_calculationHistory.clear();
            UpdateHistory();
            break;
        case 10: // 视图->十进制
            SetMode(MODE_DECIMAL);
            break;
        case 11: // 视图->十六进制
            SetMode(MODE_HEXADECIMAL);
            break;
        case 12: // 视图->八进制
            SetMode(MODE_OCTAL);
            break;
        case 13: // 视图->二进制
            SetMode(MODE_BINARY);
            break;
        case 20: // 角度->弧度
            g_isRadians = true;
            UpdateStatus();
            break;
        case 21: // 角度->度
            g_isRadians = false;
            UpdateStatus();
            break;
        case 30: // 帮助->关于
            ShowAboutDialog(hwnd);
            break;
        }
        return 0;
    }

    case WM_KEYDOWN:
        switch (wParam) {
        case VK_ESCAPE:
            ClearAll();
            break;
        case VK_DELETE:
            ClearEntry();
            break;
        case VK_BACK:
            Backspace();
            break;
        case VK_RETURN:
            HandleButtonCommand("equals");
            break;
        case '0': case '1': case '2': case '3': case '4':
        case '5': case '6': case '7': case '8': case '9':
            AppendToInput(std::string(1, (char)wParam));
            break;
        case VK_OEM_PLUS:
            if (GetKeyState(VK_SHIFT) < 0) {
                AppendToInput("+");
            }
            else {
                HandleButtonCommand("equals");
            }
            break;
        case VK_OEM_MINUS:
            AppendToInput("-");
            break;
        case VK_MULTIPLY:
            AppendToInput("*");
            break;
        case VK_OEM_2:
            AppendToInput("/");
            break;
        case VK_OEM_PERIOD:
            AppendToInput(".");
            break;
        }
        return 0;

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        HWND hwndStatic = (HWND)lParam;

        if (hwndStatic == g_hwndDisplay) {
            SetTextColor(hdc, RGB(255, 255, 255));
            SetBkColor(hdc, RGB(40, 44, 52));
            return (LRESULT)CreateSolidBrush(RGB(40, 44, 52));
        }
        else if (hwndStatic == g_hwndHistory) {
            SetTextColor(hdc, RGB(220, 220, 220));
            SetBkColor(hdc, RGB(50, 54, 62));
            return (LRESULT)CreateSolidBrush(RGB(50, 54, 62));
        }
        else if (hwndStatic == g_hwndStatus) {
            SetTextColor(hdc, RGB(200, 200, 200));
            SetBkColor(hdc, RGB(60, 64, 72));
            return (LRESULT)CreateSolidBrush(RGB(60, 64, 72));
        }
        break;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// 创建控件
void CreateControls(HWND hwnd) {
    // 创建显示框
    g_hwndDisplay = CreateWindowEx(
        WS_EX_CLIENTEDGE, L"EDIT", L"0",
        WS_CHILD | WS_VISIBLE | ES_RIGHT | ES_READONLY | ES_MULTILINE,
        15, 15, 570, 70,
        hwnd, (HMENU)ID_DISPLAY, NULL, NULL);

    // 设置显示框字体
    g_hDisplayFont = CreateFont(60, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Consolas");
    SendMessage(g_hwndDisplay, WM_SETFONT, (WPARAM)g_hDisplayFont, TRUE);

    // 创建状态栏
    g_hwndStatus = CreateWindowEx(
        0, L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_CENTER,
        15, 95, 570, 25,
        hwnd, (HMENU)ID_STATUS, NULL, NULL);

    // 设置状态栏字体
    g_hStatusFont = CreateFont(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    SendMessage(g_hwndStatus, WM_SETFONT, (WPARAM)g_hStatusFont, TRUE);

    // 创建历史框
    g_hwndHistory = CreateWindowEx(
        WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_READONLY | ES_MULTILINE | ES_AUTOVSCROLL,
        15, 135, 570, 100,
        hwnd, (HMENU)ID_HISTORY, NULL, NULL);

    g_hHistoryFont = CreateFont(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Consolas");
    SendMessage(g_hwndHistory, WM_SETFONT, (WPARAM)g_hHistoryFont, TRUE);

    // 创建按钮
    int buttonWidth = 90;
    int buttonHeight = 45;
    int startX = 15;
    int startY = 250;
    int spacing = 5;

    for (int i = 0; i < sizeof(g_buttons) / sizeof(g_buttons[0]); i++) {
        CalculatorButton btn = g_buttons[i];
        int x = startX + btn.col * (buttonWidth + spacing);
        int y = startY + btn.row * (buttonHeight + spacing);

        DWORD style = WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_OWNERDRAW;

        HWND hButton = CreateWindow(
            L"BUTTON", btn.label,
            style,
            x, y, buttonWidth * btn.width, buttonHeight * btn.height,
            hwnd, (HMENU)btn.id, NULL, NULL);

        SetWindowSubclass(hButton, ButtonProc, btn.id, (DWORD_PTR)&g_buttons[i]);
    }
}

// 创建菜单
void CreateMenu(HWND hwnd) {
    HMENU hMenuBar = CreateMenu();

    HMENU hFileMenu = CreateMenu();
    AppendMenu(hFileMenu, MF_STRING, 1, L"退出(&X)");
    AppendMenu(hMenuBar, MF_POPUP, (UINT_PTR)hFileMenu, L"文件(&F)");

    HMENU hEditMenu = CreateMenu();
    AppendMenu(hEditMenu, MF_STRING, 2, L"复制(&C)\tCtrl+C");
    AppendMenu(hEditMenu, MF_STRING, 3, L"粘贴(&V)\tCtrl+V");
    AppendMenu(hEditMenu, MF_SEPARATOR, 0, NULL);
    AppendMenu(hEditMenu, MF_STRING, 4, L"清除历史");
    AppendMenu(hMenuBar, MF_POPUP, (UINT_PTR)hEditMenu, L"编辑(&E)");

    HMENU hViewMenu = CreateMenu();
    AppendMenu(hViewMenu, MF_STRING | MF_CHECKED, 10, L"十进制(&DEC)\tF2");
    AppendMenu(hViewMenu, MF_STRING, 11, L"十六进制(&HEX)\tF3");
    AppendMenu(hViewMenu, MF_STRING, 12, L"八进制(&OCT)\tF4");
    AppendMenu(hViewMenu, MF_STRING, 13, L"二进制(&BIN)\tF5");
    AppendMenu(hMenuBar, MF_POPUP, (UINT_PTR)hViewMenu, L"视图(&V)");

    HMENU hAngleMenu = CreateMenu();
    AppendMenu(hAngleMenu, MF_STRING | MF_CHECKED, 20, L"弧度(&RAD)\tF6");
    AppendMenu(hAngleMenu, MF_STRING, 21, L"度(&DEG)\tF7");
    AppendMenu(hMenuBar, MF_POPUP, (UINT_PTR)hAngleMenu, L"角度(&A)");

    HMENU hHelpMenu = CreateMenu();
    AppendMenu(hHelpMenu, MF_STRING, 30, L"关于(&A)...\tF1");
    AppendMenu(hMenuBar, MF_POPUP, (UINT_PTR)hHelpMenu, L"帮助(&H)");

    SetMenu(hwnd, hMenuBar);
}

// 更新显示
void UpdateDisplay() {
    std::string displayText = g_isShowingResult ? g_currentResult : g_currentInput;
    if (displayText.empty()) displayText = "0";

    std::wstring wdisplayText(displayText.begin(), displayText.end());
    SetWindowText(g_hwndDisplay, wdisplayText.c_str());
}

// 更新历史记录
void UpdateHistory() {
    std::string historyText;
    for (const auto& item : g_calculationHistory) {
        historyText += item + "\r\n";
    }

    std::wstring whistoryText(historyText.begin(), historyText.end());
    SetWindowText(g_hwndHistory, whistoryText.c_str());

    SendMessage(g_hwndHistory, WM_VSCROLL, SB_BOTTOM, 0);
}

// 更新状态
void UpdateStatus() {
    std::string status;
    switch (g_currentMode) {
    case MODE_DECIMAL: status = "DEC"; break;
    case MODE_HEXADECIMAL: status = "HEX"; break;
    case MODE_OCTAL: status = "OCT"; break;
    case MODE_BINARY: status = "BIN"; break;
    }

    status += "|Angle Mode:";
    status += g_isRadians ? "RAD" : "DEG";

    if (g_memoryUsed) {
        status += "|Memory:Saved";
    }

    std::wstring wstatus(status.begin(), status.end());
    SetWindowText(g_hwndStatus, wstatus.c_str());
}

// 处理按钮命令
void HandleButtonCommand(const char* command) {
    if (strcmp(command, "clear_all") == 0) {
        ClearAll();
    }
    else if (strcmp(command, "clear_entry") == 0) {
        ClearEntry();
    }
    else if (strcmp(command, "backspace") == 0) {
        Backspace();
    }
    else if (strcmp(command, "equals") == 0) {
        try {
            if (g_currentInput.empty()) {
                return;
            }

            double result = EvaluateExpression(g_currentInput);
            g_currentResult = FormatNumber(result, g_currentMode);
            g_isShowingResult = true;
            AddToHistory(g_currentInput, result);
            UpdateDisplay();
            UpdateHistory();
        }
        catch (const std::exception& e) {
            g_currentResult = "error";
            g_isShowingResult = true;
            UpdateDisplay();
        }
    }
    else if (strcmp(command, "plus_minus") == 0) {
        if (!g_currentInput.empty() && !g_isShowingResult) {
            if (g_currentInput[0] == '-') {
                g_currentInput = g_currentInput.substr(1);
            }
            else {
                g_currentInput = "-" + g_currentInput;
            }
            UpdateDisplay();
        }
    }
    else if (strcmp(command, "memory_store") == 0) {
        try {
            double value = EvaluateExpression(g_currentInput);
            MemoryStore(value);
            UpdateStatus();
        }
        catch (...) {
        }
    }
    else if (strcmp(command, "memory_recall") == 0) {
        MemoryRecall();
    }
    else if (strcmp(command, "memory_add") == 0) {
        try {
            double value = EvaluateExpression(g_currentInput);
            MemoryAdd(value);
            UpdateStatus();
        }
        catch (...) {
        }
    }
    else if (strcmp(command, "memory_subtract") == 0) {
        try {
            double value = EvaluateExpression(g_currentInput);
            MemorySubtract(value);
            UpdateStatus();
        }
        catch (...) {
        }
    }
    else if (strcmp(command, "memory_clear") == 0) {
        MemoryClear();
        UpdateStatus();
    }
    else if (strcmp(command, "memory_menu") == 0) {
        HMENU hMenu = CreatePopupMenu();
        AppendMenu(hMenu, MF_STRING, 1000, L"查看内存值");
        AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
        AppendMenu(hMenu, MF_STRING, 1001, L"清除所有内存");

        POINT pt;
        GetCursorPos(&pt);
        TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, g_hwndMain, NULL);
        DestroyMenu(hMenu);
    }
    else if (strcmp(command, "mode_decimal") == 0) {
        SetMode(MODE_DECIMAL);
    }
    else if (strcmp(command, "mode_hex") == 0) {
        SetMode(MODE_HEXADECIMAL);
    }
    else if (strcmp(command, "mode_octal") == 0) {
        SetMode(MODE_OCTAL);
    }
    else if (strcmp(command, "mode_binary") == 0) {
        SetMode(MODE_BINARY);
    }
    else if (strcmp(command, "toggle_radians") == 0) {
        g_isRadians = true;
        UpdateStatus();
    }
    else if (strcmp(command, "toggle_degrees") == 0) {
        g_isRadians = false;
        UpdateStatus();
    }
    else {
        if (g_isShowingResult) {
            // 判断输入的是运算符还是数字
            if (
                strcmp(command, "+") == 0 ||
                strcmp(command, "-") == 0 ||
                strcmp(command, "*") == 0 ||
                strcmp(command, "/") == 0 ||
                strcmp(command, "^") == 0
            ) {
                // 继续运算：用上一次结果作为新表达式的起点
                g_currentInput = g_currentResult;
                g_isShowingResult = false;
            } else if (
                strcmp(command, ".") == 0 ||
                (strlen(command) == 1 && isdigit(command[0]))
            ) {
                // 新输入：清空输入
                g_currentInput = "";
                g_isShowingResult = false;
            } else {
                // 其它情况（如函数），也清空输入
                g_currentInput = "";
                g_isShowingResult = false;
            }
        }

        if (strcmp(command, "pi") == 0) {
            AppendToInput("3.141592653589793");
        }
        else if (strcmp(command, "sin") == 0) {
            AppendToInput("sin(");
        }
        else if (strcmp(command, "cos") == 0) {
            AppendToInput("cos(");
        }
        else if (strcmp(command, "tan") == 0) {
            AppendToInput("tan(");
        }
        else if (strcmp(command, "asin") == 0) {
            AppendToInput("asin(");
        }
        else if (strcmp(command, "acos") == 0) {
            AppendToInput("acos(");
        }
        else if (strcmp(command, "atan") == 0) {
            AppendToInput("atan(");
        }
        else if (strcmp(command, "sinh") == 0) {
            AppendToInput("sinh(");
        }
        else if (strcmp(command, "cosh") == 0) {
            AppendToInput("cosh(");
        }
        else if (strcmp(command, "tanh") == 0) {
            AppendToInput("tanh(");
        }
        else if (strcmp(command, "log10") == 0) {
            AppendToInput("log10(");
        }
        else if (strcmp(command, "ln") == 0) {
            AppendToInput("ln(");
        }
        else if (strcmp(command, "exp") == 0) {
            AppendToInput("exp(");
        }
        else if (strcmp(command, "sqrt") == 0) {
            AppendToInput("sqrt(");
        }
        else if (strcmp(command, "square") == 0) {
            if (g_currentInput.empty()) {
                AppendToInput("0^2");
            }
            else {
                AppendToInput("^2");
            }
        }
        else if (strcmp(command, "power") == 0) {
            AppendToInput("^");
        }
        else if (strcmp(command, "factorial") == 0) {
            AppendToInput("!");
        }
        else if (strcmp(command, "percent") == 0) {
            AppendToInput("/100");
        }
        else if (strcmp(command, "reciprocal") == 0) {
            if (g_currentInput.empty()) {
                AppendToInput("1/");
            }
            else {
                std::string temp = g_currentInput;
                g_currentInput = "1/(" + temp + ")";
                UpdateDisplay();
                return;
            }
        }
        else {
            AppendToInput(command);
        }
    }
}

// 添加到输入
void AppendToInput(const std::string& text) {
    g_currentInput += text;
    UpdateDisplay();
}

// 清除所有
void ClearAll() {
    g_currentInput = "";
    g_currentResult = "0";
    g_isShowingResult = false;
    UpdateDisplay();
}

// 清除输入
void ClearEntry() {
    if (g_isShowingResult) {
        ClearAll();
    }
    else {
        g_currentInput = "";
        UpdateDisplay();
    }
}

// 退格
void Backspace() {
    if (g_isShowingResult) {
        ClearAll();
    }
    else if (!g_currentInput.empty()) {
        g_currentInput.pop_back();
        UpdateDisplay();
    }
}

// 计算表达式
double EvaluateExpression(const std::string& expr) {
    std::stack<double> values;
    std::stack<char> ops;

    auto precedence = [](char op) -> int {
        if (op == '+' || op == '-') return 1;
        if (op == '*' || op == '/') return 2;
        if (op == '^') return 3;
        return 0;
    };

    auto applyOp = [](char op, double a, double b) -> double {
        switch (op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        case '/':
            if (b == 0) throw std::runtime_error("error");
            return a / b;
        case '^': return pow(a, b);
        }
        return 0;
    };

    auto applyFunction = [](const std::string& func, double value) -> double {
        return EvaluateMathFunction(func, value);
    };

    size_t i = 0;
    while (i < expr.length()) {
        if (expr[i] == ' ') { i++; continue; }

        // 处理前缀负号
        if (expr[i] == '-' && (i == 0 || expr[i - 1] == '(')) {
            // 负号后面是数字或括号
            if (i + 1 < expr.length() && (isdigit(expr[i + 1]) || expr[i + 1] == '.')) {
                std::string num = "-";
                i++;
                while (i < expr.length() && (isdigit(expr[i]) || expr[i] == '.')) {
                    num += expr[i++];
                }
                values.push(std::stod(num));
                continue;
            }
            else if (i + 1 < expr.length() && expr[i + 1] == '(') {
                ops.push('-');
                i++;
                continue;
            }
        }

        if (isdigit(expr[i]) || expr[i] == '.') {
            std::string num;
            while (i < expr.length() && (isdigit(expr[i]) || expr[i] == '.')) {
                num += expr[i++];
            }
            values.push(std::stod(num));
            continue;
        }
        else if (isalpha(expr[i])) {
            std::string func;
            while (i < expr.length() && isalpha(expr[i])) {
                func += expr[i++];
            }
            if (i < expr.length() && expr[i] == '(') i++;
            std::string arg;
            int parenCount = 1;
            while (i < expr.length() && parenCount > 0) {
                if (expr[i] == '(') parenCount++;
                else if (expr[i] == ')') parenCount--;
                if (parenCount > 0) arg += expr[i];
                i++;
            }
            double argValue = EvaluateExpression(arg);
            values.push(applyFunction(func, argValue));
            continue;
        }
        else if (expr[i] == '(') {
            ops.push(expr[i]);
            i++;
            continue;
        }
        else if (expr[i] == ')') {
            while (!ops.empty() && ops.top() != '(') {
                char op = ops.top(); ops.pop();
                double b = values.top(); values.pop();
                double a = values.top(); values.pop();
                values.push(applyOp(op, a, b));
            }
            if (!ops.empty()) ops.pop();
            i++;
            continue;
        }
        else {
            // 普通运算符
            while (!ops.empty() && precedence(ops.top()) >= precedence(expr[i])) {
                char op = ops.top(); ops.pop();
                double b = values.top(); values.pop();
                double a = values.top(); values.pop();
                values.push(applyOp(op, a, b));
            }
            ops.push(expr[i]);
            i++;
            continue;
        }
    }

    while (!ops.empty()) {
        char op = ops.top(); ops.pop();
        double b = values.top(); values.pop();
        double a = values.top(); values.pop();
        values.push(applyOp(op, a, b));
    }

    return values.empty() ? 0 : values.top();
}

// 计算数学函数
double EvaluateMathFunction(const std::string& func, double value) {
    if (func == "sin") {
        return sin(g_isRadians ? value : DegreesToRadians(value));
    }
    else if (func == "cos") {
        return cos(g_isRadians ? value : DegreesToRadians(value));
    }
    else if (func == "tan") {
        return tan(g_isRadians ? value : DegreesToRadians(value));
    }
    else if (func == "asin") {
        double result = asin(value);
        return g_isRadians ? result : RadiansToDegrees(result);
    }
    else if (func == "acos") {
        double result = acos(value);
        return g_isRadians ? result : RadiansToDegrees(result);
    }
    else if (func == "atan") {
        double result = atan(value);
        return g_isRadians ? result : RadiansToDegrees(result);
    }
    else if (func == "sinh") {
        return sinh(value);
    }
    else if (func == "cosh") {
        return cosh(value);
    }
    else if (func == "tanh") {
        return tanh(value);
    }
    else if (func == "log10") {
        return log10(value);
    }
    else if (func == "ln") {
        return log(value);
    }
    else if (func == "exp") {
        return exp(value);
    }
    else if (func == "sqrt") {
        return sqrt(value);
    }
    else if (func == "fact" || func == "!") {
        if (value < 0 || value != floor(value)) {
            throw std::runtime_error("error");
        }
        return Factorial((int)value);
    }

    return value;
}

// 角度转弧度
double DegreesToRadians(double degrees) {
    return degrees * 3.141592653589793 / 180.0;
}

// 弧度转角度
double RadiansToDegrees(double radians) {
    return radians * 180.0 / 3.141592653589793;
}

// 阶乘
double Factorial(int n) {
    if (n <= 1) return 1;
    double result = 1;
    for (int i = 2; i <= n; i++) {
        result *= i;
    }
    return result;
}

// 格式化数字
std::string FormatNumber(double value, CalcMode mode) {
    if (mode == MODE_DECIMAL) {
        std::stringstream ss;
        ss << std::fixed << std::setprecision(10) << value;
        std::string result = ss.str();

        size_t dotPos = result.find('.');
        if (dotPos != std::string::npos) {
            while (result.back() == '0') {
                result.pop_back();
            }
            if (result.back() == '.') {
                result.pop_back();
            }
        }
        return result;
    }
    else if (mode == MODE_HEXADECIMAL) {
        char buffer[32];
        sprintf_s(buffer, "%X", (int)value);
        return buffer;
    }
    else if (mode == MODE_OCTAL) {
        char buffer[32];
        sprintf_s(buffer, "%o", (int)value);
        return buffer;
    }
    else if (mode == MODE_BINARY) {
        std::string binary;
        int n = (int)value;
        if (n == 0) return "0";

        while (n > 0) {
            binary = (n % 2 ? "1" : "0") + binary;
            n /= 2;
        }
        return binary;
    }
    return std::to_string(value);
}

// 添加到历史记录
void AddToHistory(const std::string& expr, double result) {
    std::string historyItem = expr + " = " + FormatNumber(result, MODE_DECIMAL);
    g_calculationHistory.push_back(historyItem);

    if (g_calculationHistory.size() > 20) {
        g_calculationHistory.erase(g_calculationHistory.begin());
    }
}

// 设置模式
void SetMode(CalcMode mode) {
    g_currentMode = mode;

    if (g_isShowingResult && !g_currentResult.empty()) {
        try {
            double value = std::stod(g_currentResult);
            g_currentResult = FormatNumber(value, mode);
            UpdateDisplay();
        }
        catch (...) {
        }
    }

    UpdateStatus();
}

// 内存操作
void MemoryStore(double value) {
    g_memoryValue = value;
    g_memoryUsed = true;
}

void MemoryRecall() {
    if (g_memoryUsed) {
        if (g_isShowingResult) {
            g_currentInput = "";
            g_isShowingResult = false;
        }
        AppendToInput(FormatNumber(g_memoryValue, MODE_DECIMAL));
    }
}

void MemoryAdd(double value) {
    if (g_memoryUsed) {
        g_memoryValue += value;
    }
    else {
        MemoryStore(value);
    }
}

void MemorySubtract(double value) {
    if (g_memoryUsed) {
        g_memoryValue -= value;
    }
    else {
        MemoryStore(-value);
    }
}

void MemoryClear() {
    g_memoryValue = 0;
    g_memoryUsed = false;
}

// 显示关于对话框
void ShowAboutDialog(HWND hwnd) {
    MessageBox(hwnd,
        L"科学计算器 v1.0\n\n"
        L"功能包括：\n"
        L"• 基本四则运算\n"
        L"• 三角函数和双曲函数\n"
        L"• 对数和指数函数\n"
        L"• 幂运算和开方\n"
        L"• 阶乘计算\n"
        L"• 多种进制转换\n"
        L"• 内存功能\n"
        L"• 角度/弧度模式\n\n"
        L"快捷键：\n"
        L"F1 - 关于\n"
        L"F2-F5 - 进制切换\n"
        L"F6-F7 - 角度切换\n"
        L"ESC - 清除\n"
        L"Enter - 等于\n"
        L"Backspace - 退格\n\n"
        L"© 2026 https://github.com/rtmmtr2",
        L"关于科学计算器",
        MB_OK | MB_ICONINFORMATION);
}
