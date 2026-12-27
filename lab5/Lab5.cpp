#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <string>
#include "MyEditor.h"
#include "my_table.h"

namespace {
constexpr int IdOpen = 1001;
constexpr int IdSave = 1002;
constexpr int IdTable = 1003;
constexpr int IdClear = 1004;
constexpr int IdExit = 1005;
constexpr int IdAbout = 1006;
constexpr int IdFirstTool = 1100;
constexpr int ToolbarId = 2001;

MyEditor& Editor() { return MyEditor::Instance(); }
}

class MainWindow {
public:
    MainWindow() : table_({ L"№", L"Тип", L"x1", L"y1", L"x2", L"y2" }) {}
    bool Init(HINSTANCE instance, int show);
    bool PreTranslate(MSG* message) { return table_.PreTranslate(message); }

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
    void ToggleTable();
    void RefreshTable();
    bool AskFileName(bool save, std::wstring& path);

    HINSTANCE instance_{};
    HWND window_{};
    HWND toolbar_{};
    HMENU fileMenu_{};
    HMENU objectMenu_{};
    HIMAGELIST images_{};
    int selected_{2};
    MyTable table_;
};

bool MainWindow::Init(HINSTANCE instance, int show) {
    instance_ = instance;
    INITCOMMONCONTROLSEX controls{ sizeof(controls), ICC_BAR_CLASSES | ICC_LISTVIEW_CLASSES };
    InitCommonControlsEx(&controls);

    WNDCLASSW wc{};
    wc.hInstance = instance_;
    wc.lpszClassName = L"Lab5EditorWindow";
    wc.lpfnWndProc = WindowProc;
    wc.hCursor = LoadCursor(nullptr, IDC_CROSS);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    if (!RegisterClassW(&wc)) return false;

    HMENU mainMenu = CreateMenu();
    fileMenu_ = CreatePopupMenu();
    objectMenu_ = CreatePopupMenu();
    HMENU helpMenu = CreatePopupMenu();
    AppendMenuW(fileMenu_, MF_STRING, IdOpen, L"Відкрити...");
    AppendMenuW(fileMenu_, MF_STRING, IdSave, L"Зберегти як...");
    AppendMenuW(fileMenu_, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(fileMenu_, MF_STRING, IdTable, L"Таблиця об'єктів");
    AppendMenuW(fileMenu_, MF_STRING, IdClear, L"Очистити полотно");
    AppendMenuW(fileMenu_, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(fileMenu_, MF_STRING, IdExit, L"Вихід");
    const auto& types = ShapeTypes();
    for (size_t i = 0; i < types.size(); ++i) {
        Shape* shape = types[i].create();
        AppendMenuW(objectMenu_, MF_STRING, IdFirstTool + i, shape->Name());
        delete shape;
    }
    AppendMenuW(helpMenu, MF_STRING, IdAbout, L"Про програму");
    AppendMenuW(mainMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(fileMenu_), L"Файл");
    AppendMenuW(mainMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(objectMenu_), L"Об'єкти");
    AppendMenuW(mainMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(helpMenu), L"Довідка");

    window_ = CreateWindowExW(0, wc.lpszClassName, L"Lab5 - графічний редактор - варіант 17",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, 960, 680,
        nullptr, mainMenu, instance_, this);
    if (!window_) return false;
    ShowWindow(window_, show);
    UpdateWindow(window_);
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

    const ShapeType& type = ShapeTypes()[index];
    Shape* shape = type.create();
    shape->Set(type.icon.left, type.icon.top, type.icon.right, type.icon.bottom);
    shape->Show(memory, false);
    delete shape;

    SelectObject(memory, oldBitmap);
    DeleteDC(memory);
    ReleaseDC(hwnd, screen);
    return bitmap;
}

void MainWindow::CreateToolbar(HWND hwnd) {
    const int count = static_cast<int>(ShapeTypes().size());
    toolbar_ = CreateWindowExW(0, TOOLBARCLASSNAMEW, nullptr,
        WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | CCS_TOP,
        0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ToolbarId), instance_, nullptr);
    SendMessageW(toolbar_, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
    images_ = ImageList_Create(24, 24, ILC_COLOR32 | ILC_MASK, count, 0);
    for (int i = 0; i < count; ++i) {
        HBITMAP bitmap = CreateToolBitmap(hwnd, i);
        ImageList_AddMasked(images_, bitmap, RGB(255, 0, 255));
        DeleteObject(bitmap);
    }
    SendMessageW(toolbar_, TB_SETIMAGELIST, 0, reinterpret_cast<LPARAM>(images_));
    for (int i = 0; i < count; ++i) {
        TBBUTTON button{};
        button.iBitmap = i;
        button.idCommand = IdFirstTool + i;
        button.fsState = TBSTATE_ENABLED;
        button.fsStyle = BTNS_CHECKGROUP;
        SendMessageW(toolbar_, TB_ADDBUTTONS, 1, reinterpret_cast<LPARAM>(&button));
    }
    SendMessageW(toolbar_, TB_AUTOSIZE, 0, 0);
}

void MainWindow::SelectTool(int index) {
    selected_ = index;
    Editor().Start(ShapeTypes()[index].create());
    SendMessageW(toolbar_, TB_CHECKBUTTON, IdFirstTool + index, TRUE);
}

void MainWindow::RefreshTable() {
    std::vector<MyTable::Row> rows;
    for (int i = 0; i < Editor().Count(); ++i) {
        const Shape* shape = Editor().At(i);
        long x1, y1, x2, y2;
        shape->Get(x1, y1, x2, y2);
        rows.push_back({ std::to_wstring(i + 1), shape->Name(), std::to_wstring(x1),
            std::to_wstring(y1), std::to_wstring(x2), std::to_wstring(y2) });
    }
    table_.SetRows(std::move(rows));
}

void MainWindow::ToggleTable() {
    if (table_.IsOpen()) {
        table_.Close();
    } else if (table_.Open(window_, instance_)) {
        RefreshTable();
    }
}

bool MainWindow::AskFileName(bool save, std::wstring& path) {
    wchar_t buffer[MAX_PATH] = L"shapes.txt";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = window_;
    ofn.lpstrFilter = L"Текстові файли (*.txt)\0*.txt\0Усі файли\0*.*\0";
    ofn.lpstrFile = buffer;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"txt";
    ofn.Flags = save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST;
    BOOL ok = save ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn);
    if (ok) path = buffer;
    return ok;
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
    window_ = hwnd;
    CreateToolbar(hwnd);
    SelectTool(selected_);

    Editor().SetOnChanged([this] { RefreshTable(); });
    table_.OnSelect([this](int index) { Editor().Select(window_, index); });
    table_.OnDelete([this](int index) { Editor().Remove(window_, index); });
    table_.OnClosed([this] { Editor().Select(window_, -1); });
}

void MainWindow::OnCommand(HWND hwnd, int command) {
    const int count = static_cast<int>(ShapeTypes().size());
    std::wstring path;
    if (command >= IdFirstTool && command < IdFirstTool + count) {
        SelectTool(command - IdFirstTool);
    } else if (command == IdTable) {
        ToggleTable();
    } else if (command == IdSave) {
        if (AskFileName(true, path) && !Editor().Save(path.c_str())) {
            MessageBoxW(hwnd, L"Не вдалося записати файл.", L"Lab5", MB_OK | MB_ICONERROR);
        }
    } else if (command == IdOpen) {
        if (AskFileName(false, path) && !Editor().Load(hwnd, path.c_str())) {
            MessageBoxW(hwnd, L"Не вдалося відкрити файл.", L"Lab5", MB_OK | MB_ICONERROR);
        }
    } else if (command == IdClear) {
        Editor().Clear(hwnd);
    } else if (command == IdExit) {
        DestroyWindow(hwnd);
    } else if (command == IdAbout) {
        MessageBoxW(hwnd, L"Лабораторна робота №5\nБагатовіконний графічний редактор\nВаріант 17",
            L"Про програму", MB_OK | MB_ICONINFORMATION);
    }
}

void MainWindow::OnNotify(NMHDR* header) {
    if (header->code != TTN_GETDISPINFOW) return;
    auto info = reinterpret_cast<NMTTDISPINFOW*>(header);
    int index = static_cast<int>(header->idFrom) - IdFirstTool;
    if (index >= 0 && index < static_cast<int>(ShapeTypes().size())) {
        info->lpszText = const_cast<wchar_t*>(ShapeTypes()[index].tooltip);
    }
}

void MainWindow::OnInitMenuPopup(HMENU menu) {
    if (menu == objectMenu_) {
        CheckMenuRadioItem(objectMenu_, IdFirstTool,
            IdFirstTool + static_cast<int>(ShapeTypes().size()) - 1,
            IdFirstTool + selected_, MF_BYCOMMAND);
    } else if (menu == fileMenu_) {
        CheckMenuItem(fileMenu_, IdTable, MF_BYCOMMAND | (table_.IsOpen() ? MF_CHECKED : MF_UNCHECKED));
    }
}

void MainWindow::OnDestroy() {
    table_.Close();
    Editor().SetOnChanged(nullptr);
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
    case WM_LBUTTONDOWN:   Editor().OnLBdown(hwnd, point); return 0;
    case WM_MOUSEMOVE:     Editor().OnMouseMove(hwnd, point); return 0;
    case WM_LBUTTONUP:     Editor().OnLBup(hwnd, point); return 0;
    case WM_PAINT:         Editor().OnPaint(hwnd); return 0;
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
        if (window.PreTranslate(&message)) continue;
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}
