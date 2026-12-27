#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include "MyEditor.h"

static MyEditor editor;

namespace {
constexpr int IdClear = 1001;
constexpr int IdExit = 1002;
constexpr int IdAbout = 1003;
constexpr int IdFirstTool = 1100;
constexpr int ToolbarId = 2001;

struct ToolInfo {
    const wchar_t* name;
    const wchar_t* tooltip;
    Shape* (*create)();
    RECT icon;
};

const ToolInfo Tools[] = {
    { L"Крапка",            L"Малювати крапку",            [] () -> Shape* { return new PointShape; },   { 12, 12, 12, 12 } },
    { L"Лінія",             L"Малювати лінію",             [] () -> Shape* { return new LineShape; },    { 4, 19, 20, 5 } },
    { L"Прямокутник",       L"Малювати прямокутник",       [] () -> Shape* { return new RectShape; },    { 4, 6, 20, 18 } },
    { L"Еліпс",             L"Малювати еліпс",             [] () -> Shape* { return new EllipseShape; }, { 12, 12, 20, 18 } },
    { L"Лінія з кружечками", L"Малювати лінію з кружечками", [] () -> Shape* { return new LineOOShape; },  { 5, 18, 19, 6 } },
    { L"Каркас куба",       L"Малювати каркас куба",       [] () -> Shape* { return new CubeShape; },    { 3, 9, 16, 21 } },
};
constexpr int ToolCount = sizeof(Tools) / sizeof(Tools[0]);
}

class MainWindow {
public:
    bool Init(HINSTANCE instance, int show);

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    void OnCreate(HWND hwnd);
    void OnCommand(HWND hwnd, int command);
    void OnNotify(NMHDR* header);
    void OnInitMenuPopup(HMENU menu);
    void OnDestroy();
    void CreateToolbar(HWND hwnd);
    HBITMAP CreateToolBitmap(HWND hwnd, int index);
    void SelectTool(int index);

    HINSTANCE instance_{};
    HWND toolbar_{};
    HMENU objectMenu_{};
    HIMAGELIST images_{};
    int selected_{2};
};

bool MainWindow::Init(HINSTANCE instance, int show) {
    instance_ = instance;
    INITCOMMONCONTROLSEX controls{ sizeof(controls), ICC_BAR_CLASSES };
    InitCommonControlsEx(&controls);

    WNDCLASSW wc{};
    wc.hInstance = instance_;
    wc.lpszClassName = L"Lab4EditorWindow";
    wc.lpfnWndProc = WindowProc;
    wc.hCursor = LoadCursor(nullptr, IDC_CROSS);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    if (!RegisterClassW(&wc)) return false;

    HMENU mainMenu = CreateMenu();
    HMENU fileMenu = CreatePopupMenu();
    objectMenu_ = CreatePopupMenu();
    HMENU helpMenu = CreatePopupMenu();
    AppendMenuW(fileMenu, MF_STRING, IdClear, L"Очистити полотно");
    AppendMenuW(fileMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(fileMenu, MF_STRING, IdExit, L"Вихід");
    for (int i = 0; i < ToolCount; ++i) {
        AppendMenuW(objectMenu_, MF_STRING, IdFirstTool + i, Tools[i].name);
    }
    AppendMenuW(helpMenu, MF_STRING, IdAbout, L"Про програму");
    AppendMenuW(mainMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(fileMenu), L"Файл");
    AppendMenuW(mainMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(objectMenu_), L"Об'єкти");
    AppendMenuW(mainMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(helpMenu), L"Довідка");

    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"Lab4 - графічний редактор - варіант 17",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, 960, 680,
        nullptr, mainMenu, instance_, this);
    if (!hwnd) return false;
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);
    return true;
}

HBITMAP MainWindow::CreateToolBitmap(HWND hwnd, int index) {
    HDC screen = GetDC(hwnd);
    HDC memory = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, 24, 24);
    HGDIOBJ oldBitmap = SelectObject(memory, bitmap);
    RECT rect{ 0, 0, 24, 24 };
    HBRUSH background = CreateSolidBrush(RGB(255, 0, 255));
    FillRect(memory, &rect, background);
    DeleteObject(background);

    Shape* shape = Tools[index].create();
    const RECT& c = Tools[index].icon;
    shape->Set(c.left, c.top, c.right, c.bottom);
    shape->Show(memory, false);
    delete shape;

    SelectObject(memory, oldBitmap);
    DeleteDC(memory);
    ReleaseDC(hwnd, screen);
    return bitmap;
}

void MainWindow::CreateToolbar(HWND hwnd) {
    toolbar_ = CreateWindowExW(0, TOOLBARCLASSNAMEW, nullptr,
        WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | CCS_TOP,
        0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ToolbarId), instance_, nullptr);
    SendMessageW(toolbar_, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
    images_ = ImageList_Create(24, 24, ILC_COLOR32 | ILC_MASK, ToolCount, 0);
    for (int i = 0; i < ToolCount; ++i) {
        HBITMAP bitmap = CreateToolBitmap(hwnd, i);
        ImageList_AddMasked(images_, bitmap, RGB(255, 0, 255));
        DeleteObject(bitmap);
    }
    SendMessageW(toolbar_, TB_SETIMAGELIST, 0, reinterpret_cast<LPARAM>(images_));

    TBBUTTON buttons[ToolCount]{};
    for (int i = 0; i < ToolCount; ++i) {
        buttons[i].iBitmap = i;
        buttons[i].idCommand = IdFirstTool + i;
        buttons[i].fsState = TBSTATE_ENABLED;
        buttons[i].fsStyle = BTNS_CHECKGROUP;
    }
    SendMessageW(toolbar_, TB_ADDBUTTONS, ToolCount, reinterpret_cast<LPARAM>(buttons));
    SendMessageW(toolbar_, TB_AUTOSIZE, 0, 0);
}

void MainWindow::SelectTool(int index) {
    selected_ = index;
    editor.Start(Tools[index].create());
    SendMessageW(toolbar_, TB_CHECKBUTTON, IdFirstTool + index, TRUE);
}

LRESULT CALLBACK MainWindow::WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    auto self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        self = static_cast<MainWindow*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    return self ? self->HandleMessage(hwnd, message, wParam, lParam)
                : DefWindowProcW(hwnd, message, wParam, lParam);
}

void MainWindow::OnCreate(HWND hwnd) {
    CreateToolbar(hwnd);
    SelectTool(selected_);
}

void MainWindow::OnCommand(HWND hwnd, int command) {
    if (command >= IdFirstTool && command < IdFirstTool + ToolCount) {
        SelectTool(command - IdFirstTool);
    } else if (command == IdClear) {
        editor.Clear(hwnd);
    } else if (command == IdExit) {
        DestroyWindow(hwnd);
    } else if (command == IdAbout) {
        MessageBoxW(hwnd, L"Лабораторна робота №4\nГрафічний редактор об'єктів\nВаріант 17",
            L"Про програму", MB_OK | MB_ICONINFORMATION);
    }
}

void MainWindow::OnNotify(NMHDR* header) {
    if (header->code != TTN_GETDISPINFOW) return;
    auto info = reinterpret_cast<NMTTDISPINFOW*>(header);
    int index = static_cast<int>(header->idFrom) - IdFirstTool;
    if (index >= 0 && index < ToolCount) info->lpszText = const_cast<wchar_t*>(Tools[index].tooltip);
}

void MainWindow::OnInitMenuPopup(HMENU menu) {
    if (menu == objectMenu_) {
        CheckMenuRadioItem(objectMenu_, IdFirstTool, IdFirstTool + ToolCount - 1,
            IdFirstTool + selected_, MF_BYCOMMAND);
    }
}

void MainWindow::OnDestroy() {
    if (images_) ImageList_Destroy(images_);
    images_ = nullptr;
    PostQuitMessage(0);
}

LRESULT MainWindow::HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    POINT point{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    switch (message) {
    case WM_CREATE:        OnCreate(hwnd); return 0;
    case WM_SIZE:          SendMessageW(toolbar_, TB_AUTOSIZE, 0, 0); return 0;
    case WM_COMMAND:       OnCommand(hwnd, LOWORD(wParam)); return 0;
    case WM_NOTIFY:        OnNotify(reinterpret_cast<NMHDR*>(lParam)); return 0;
    case WM_INITMENUPOPUP: OnInitMenuPopup(reinterpret_cast<HMENU>(wParam)); return 0;
    case WM_LBUTTONDOWN:   editor.OnLBdown(hwnd, point); return 0;
    case WM_MOUSEMOVE:     editor.OnMouseMove(hwnd, point); return 0;
    case WM_LBUTTONUP:     editor.OnLBup(hwnd, point); return 0;
    case WM_PAINT:         editor.OnPaint(hwnd); return 0;
    case WM_ERASEBKGND:    return 1;
    case WM_DESTROY:       OnDestroy(); return 0;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    MainWindow window;
    if (!window.Init(instance, show)) return 1;
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}
