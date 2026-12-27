#include <windows.h>
#include <random>
#include <string>
#include <vector>
#include "Common.h"

namespace {
std::vector<std::vector<int>> matrix;
MatrixParams params{};

void Generate(const MatrixParams& p) {
    static std::mt19937 random{ std::random_device{}() };
    std::uniform_int_distribution<int> value(p.min, p.max);
    params = p;
    matrix.assign(p.n, std::vector<int>(p.n));
    for (auto& row : matrix) {
        for (int& cell : row) cell = value(random);
    }
}

std::wstring MatrixText() {
    std::wstring text;
    for (const auto& row : matrix) {
        for (size_t j = 0; j < row.size(); ++j) {
            if (j) text += L' ';
            text += std::to_wstring(row[j]);
        }
        text += L"\r\n";
    }
    return text;
}

bool WriteClipboard(HWND hwnd, const std::wstring& text) {
    for (int attempt = 0; attempt < 10; ++attempt) {
        if (OpenClipboard(hwnd)) {
            EmptyClipboard();
            size_t bytes = (text.size() + 1) * sizeof(wchar_t);
            HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
            if (memory) {
                memcpy(GlobalLock(memory), text.c_str(), bytes);
                GlobalUnlock(memory);
                if (!SetClipboardData(CF_UNICODETEXT, memory)) GlobalFree(memory);
            }
            CloseClipboard();
            return memory != nullptr;
        }
        Sleep(30);
    }
    return false;
}

void Paint(HWND hwnd) {
    PAINTSTRUCT ps{};
    HDC dc = BeginPaint(hwnd, &ps);
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
    if (matrix.empty()) {
        const wchar_t* wait = L"Очікую параметри від Lab6...";
        TextOutW(dc, 10, 10, wait, lstrlenW(wait));
    } else {
        std::wstring title = L"Матриця " + std::to_wstring(params.n) + L"x" + std::to_wstring(params.n) +
            L", діапазон [" + std::to_wstring(params.min) + L"; " + std::to_wstring(params.max) + L"]";
        TextOutW(dc, 10, 10, title.c_str(), static_cast<int>(title.size()));
        const int cellW = 44, cellH = 22;
        for (int i = 0; i < params.n; ++i) {
            for (int j = 0; j < params.n; ++j) {
                RECT cell{ 10 + j * cellW, 40 + i * cellH, 10 + (j + 1) * cellW, 40 + (i + 1) * cellH };
                std::wstring value = std::to_wstring(matrix[i][j]);
                DrawTextW(dc, value.c_str(), -1, &cell, DT_RIGHT | DT_SINGLELINE | DT_VCENTER);
            }
        }
        std::wstring note = L"Дані записано в Clipboard у текстовому форматі.";
        TextOutW(dc, 10, 50 + params.n * cellH, note.c_str(), static_cast<int>(note.size()));
    }
    EndPaint(hwnd, &ps);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_COPYDATA: {
        auto data = reinterpret_cast<COPYDATASTRUCT*>(lParam);
        if (data->dwData != CopyMatrixParams || data->cbData != sizeof(MatrixParams)) return FALSE;
        Generate(*static_cast<MatrixParams*>(data->lpData));
        InvalidateRect(hwnd, nullptr, TRUE);
        WriteClipboard(hwnd, MatrixText());
        PostMessageW(reinterpret_cast<HWND>(wParam), MsgDataReady(), params.n, 0);
        return TRUE;
    }
    case WM_PAINT:
        Paint(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    WNDCLASSW wc{};
    wc.hInstance = instance;
    wc.lpszClassName = Object2Class;
    wc.lpfnWndProc = WindowProc;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
    RegisterClassW(&wc);
    HWND hwnd = CreateWindowExW(0, Object2Class, L"Object2 - генерація матриці",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 520, 420, nullptr, nullptr, instance, nullptr);
    if (!hwnd) return 1;
    ShowWindow(hwnd, show);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
