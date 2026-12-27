#include <windows.h>
#include <algorithm>
#include <string>
#include <vector>
#include "Common.h"

namespace {
constexpr int IdRun = 1001;
constexpr int IdExit = 1002;
constexpr int IdAbout = 1003;
constexpr int IdEditN = 201;
constexpr int IdEditMin = 202;
constexpr int IdEditMax = 203;
}

class Manager {
public:
    bool Init(HINSTANCE instance, int show);

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    static INT_PTR CALLBACK DialogProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    bool AskParams();
    void Run();
    HWND EnsureRunning(const wchar_t* windowClass, const wchar_t* exeName);
    void Arrange(HWND object2, HWND object3);
    void CloseObjects();
    void Log(const std::wstring& line);
    void Paint();

    HINSTANCE instance_{};
    HWND window_{};
    MatrixParams params_{ 4, -10, 10 };
    std::vector<std::wstring> log_;
};

namespace {
std::vector<WORD> DialogTemplate() {
    std::vector<WORD> data(sizeof(DLGTEMPLATE) / sizeof(WORD), 0);
    auto dlg = reinterpret_cast<DLGTEMPLATE*>(data.data());
    dlg->style = WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | DS_SETFONT | DS_CENTER;
    dlg->cx = 170;
    dlg->cy = 110;
    data.push_back(0);
    data.push_back(0);
    for (const wchar_t* p = L"Параметри матриці"; *p; ++p) data.push_back(*p);
    data.push_back(0);
    data.push_back(9);
    for (const wchar_t* p = L"Segoe UI"; *p; ++p) data.push_back(*p);
    data.push_back(0);
    return data;
}

void AddControl(HWND dialog, const wchar_t* cls, const wchar_t* text, DWORD style, int id,
                int x, int y, int w, int h) {
    RECT r{ x, y, x + w, y + h };
    MapDialogRect(dialog, &r);
    HWND control = CreateWindowExW(cls == std::wstring(L"EDIT") ? WS_EX_CLIENTEDGE : 0, cls, text,
        WS_CHILD | WS_VISIBLE | style, r.left, r.top, r.right - r.left, r.bottom - r.top,
        dialog, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
    SendMessageW(control, WM_SETFONT, SendMessageW(dialog, WM_GETFONT, 0, 0), TRUE);
}
}

bool Manager::Init(HINSTANCE instance, int show) {
    instance_ = instance;
    WNDCLASSW wc{};
    wc.hInstance = instance;
    wc.lpszClassName = Lab6Class;
    wc.lpfnWndProc = WindowProc;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
    if (!RegisterClassW(&wc)) return false;

    HMENU menu = CreateMenu();
    HMENU work = CreatePopupMenu();
    HMENU help = CreatePopupMenu();
    AppendMenuW(work, MF_STRING, IdRun, L"Виконати...");
    AppendMenuW(work, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(work, MF_STRING, IdExit, L"Вихід");
    AppendMenuW(help, MF_STRING, IdAbout, L"Про програму");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(work), L"Робота");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(help), L"Довідка");

    window_ = CreateWindowExW(0, Lab6Class, L"Lab6 - менеджер (варіант 1: детермінант)",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 460, 420, nullptr, menu, instance, this);
    if (!window_) return false;
    ShowWindow(window_, show);
    Log(L"Виберіть Робота -> Виконати...");
    return true;
}

LRESULT CALLBACK Manager::WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    auto self = reinterpret_cast<Manager*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        self = static_cast<Manager*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
        self->window_ = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    return self ? self->HandleMessage(hwnd, message, wParam, lParam)
                : DefWindowProcW(hwnd, message, wParam, lParam);
}

INT_PTR CALLBACK Manager::DialogProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_INITDIALOG) {
        SetWindowLongPtrW(hwnd, DWLP_USER, lParam);
        auto p = reinterpret_cast<MatrixParams*>(lParam);
        AddControl(hwnd, L"STATIC", L"Розмір n (1-10):", 0, -1, 10, 12, 70, 10);
        AddControl(hwnd, L"STATIC", L"Min:", 0, -1, 10, 32, 70, 10);
        AddControl(hwnd, L"STATIC", L"Max:", 0, -1, 10, 52, 70, 10);
        AddControl(hwnd, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, IdEditN, 85, 10, 70, 13);
        AddControl(hwnd, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, IdEditMin, 85, 30, 70, 13);
        AddControl(hwnd, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, IdEditMax, 85, 50, 70, 13);
        AddControl(hwnd, L"BUTTON", L"Виконати", WS_TABSTOP | BS_DEFPUSHBUTTON, IDOK, 30, 80, 55, 16);
        AddControl(hwnd, L"BUTTON", L"Відміна", WS_TABSTOP, IDCANCEL, 95, 80, 55, 16);
        SetDlgItemInt(hwnd, IdEditN, p->n, TRUE);
        SetDlgItemInt(hwnd, IdEditMin, p->min, TRUE);
        SetDlgItemInt(hwnd, IdEditMax, p->max, TRUE);
        SetFocus(GetDlgItem(hwnd, IdEditN));
        return FALSE;
    }
    if (message == WM_COMMAND) {
        auto p = reinterpret_cast<MatrixParams*>(GetWindowLongPtrW(hwnd, DWLP_USER));
        if (LOWORD(wParam) == IDOK) {
            BOOL okN, okMin, okMax;
            int n = static_cast<int>(GetDlgItemInt(hwnd, IdEditN, &okN, TRUE));
            int mn = static_cast<int>(GetDlgItemInt(hwnd, IdEditMin, &okMin, TRUE));
            int mx = static_cast<int>(GetDlgItemInt(hwnd, IdEditMax, &okMax, TRUE));
            if (!okN || !okMin || !okMax || n < 1 || n > 10 || mn > mx || mn < -1000 || mx > 1000) {
                MessageBoxW(hwnd, L"n: від 1 до 10; Min <= Max; значення від -1000 до 1000.",
                    L"Помилка вводу", MB_OK | MB_ICONWARNING);
                return TRUE;
            }
            *p = { n, mn, mx };
            EndDialog(hwnd, IDOK);
            return TRUE;
        }
        if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(hwnd, IDCANCEL);
            return TRUE;
        }
    }
    return FALSE;
}

bool Manager::AskParams() {
    std::vector<WORD> tmpl = DialogTemplate();
    MatrixParams p = params_;
    INT_PTR result = DialogBoxIndirectParamW(instance_, reinterpret_cast<DLGTEMPLATE*>(tmpl.data()),
        window_, DialogProc, reinterpret_cast<LPARAM>(&p));
    if (result != IDOK) return false;
    params_ = p;
    return true;
}

HWND Manager::EnsureRunning(const wchar_t* windowClass, const wchar_t* exeName) {
    if (HWND existing = FindWindowW(windowClass, nullptr)) {
        Log(std::wstring(exeName) + L" вже запущено - використовуємо його вікно");
        return existing;
    }
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring exe = path;
    exe = exe.substr(0, exe.find_last_of(L"\\/") + 1) + exeName;

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe.c_str(), nullptr, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        Log(L"Не вдалося запустити " + exe);
        return nullptr;
    }
    WaitForInputIdle(pi.hProcess, 5000);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    HWND hwnd = nullptr;
    for (int i = 0; i < 50 && !hwnd; ++i) {
        hwnd = FindWindowW(windowClass, nullptr);
        if (!hwnd) Sleep(100);
    }
    Log(std::wstring(exeName) + (hwnd ? L" запущено" : L" не відповідає"));
    return hwnd;
}

void Manager::Arrange(HWND object2, HWND object3) {
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    const int width = (work.right - work.left) / 3;
    const int height = (std::min)(520, static_cast<int>(work.bottom - work.top));
    HWND windows[3] = { window_, object2, object3 };
    for (int i = 0; i < 3; ++i) {
        if (IsIconic(windows[i])) ShowWindow(windows[i], SW_RESTORE);
        SetWindowPos(windows[i], HWND_TOP, work.left + i * width, work.top, width, height,
            SWP_SHOWWINDOW | SWP_NOACTIVATE);
    }
}

void Manager::Run() {
    if (!AskParams()) return;
    log_.clear();
    Log(L"n = " + std::to_wstring(params_.n) + L", Min = " + std::to_wstring(params_.min) +
        L", Max = " + std::to_wstring(params_.max));

    HWND object2 = EnsureRunning(Object2Class, L"Object2.exe");
    HWND object3 = EnsureRunning(Object3Class, L"Object3.exe");
    if (!object2 || !object3) return;
    Arrange(object2, object3);

    COPYDATASTRUCT data{ CopyMatrixParams, sizeof(MatrixParams), &params_ };
    Log(L"Lab6 -> Object2: WM_COPYDATA (n, Min, Max)");
    SendMessageW(object2, WM_COPYDATA, reinterpret_cast<WPARAM>(window_), reinterpret_cast<LPARAM>(&data));
    SetForegroundWindow(window_);
}

void Manager::CloseObjects() {
    for (const wchar_t* cls : { Object2Class, Object3Class }) {
        if (HWND hwnd = FindWindowW(cls, nullptr)) PostMessageW(hwnd, WM_CLOSE, 0, 0);
    }
}

void Manager::Log(const std::wstring& line) {
    log_.push_back(line);
    InvalidateRect(window_, nullptr, TRUE);
}

void Manager::Paint() {
    PAINTSTRUCT ps{};
    HDC dc = BeginPaint(window_, &ps);
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
    int y = 10;
    for (const auto& line : log_) {
        TextOutW(dc, 10, y, line.c_str(), static_cast<int>(line.size()));
        y += 20;
    }
    EndPaint(window_, &ps);
}

LRESULT Manager::HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == MsgDataReady()) {
        Log(L"Object2 -> Lab6: дані в Clipboard");
        if (HWND object3 = FindWindowW(Object3Class, nullptr)) {
            Log(L"Lab6 -> Object3: прочитати Clipboard");
            PostMessageW(object3, MsgReadClipboard(), reinterpret_cast<WPARAM>(hwnd), 0);
        }
        return 0;
    }
    switch (message) {
    case WM_COPYDATA: {
        auto data = reinterpret_cast<COPYDATASTRUCT*>(lParam);
        if (data->dwData == CopyDeterminant && data->cbData >= sizeof(wchar_t)) {
            std::wstring text(static_cast<const wchar_t*>(data->lpData), data->cbData / sizeof(wchar_t) - 1);
            Log(L"Object3 -> Lab6: " + text);
            Log(L"Готово. Можна виконати ще раз.");
            return TRUE;
        }
        return FALSE;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == IdRun) Run();
        if (LOWORD(wParam) == IdExit) DestroyWindow(hwnd);
        if (LOWORD(wParam) == IdAbout) {
            MessageBoxW(hwnd, L"Лабораторна робота №6\nВаріант 1: матриця n x n і її детермінант",
                L"Про програму", MB_OK | MB_ICONINFORMATION);
        }
        return 0;
    case WM_PAINT:
        Paint();
        return 0;
    case WM_DESTROY:
        CloseObjects();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    Manager manager;
    if (!manager.Init(instance, show)) return 1;
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
