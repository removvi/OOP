#include <windows.h>
#include <cmath>
#include <cstdio>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "Common.h"

namespace {
std::vector<std::vector<int>> matrix;
std::wstring result = L"Очікую команду від Lab6...";

bool ReadClipboard(HWND hwnd, std::wstring& text) {
    for (int attempt = 0; attempt < 10; ++attempt) {
        if (OpenClipboard(hwnd)) {
            bool ok = false;
            if (HANDLE data = GetClipboardData(CF_UNICODETEXT)) {
                if (auto chars = static_cast<const wchar_t*>(GlobalLock(data))) {
                    text = chars;
                    GlobalUnlock(data);
                    ok = true;
                }
            }
            CloseClipboard();
            return ok;
        }
        Sleep(30);
    }
    return false;
}

bool Parse(const std::wstring& text) {
    matrix.clear();
    std::wistringstream lines(text);
    std::wstring line;
    while (std::getline(lines, line)) {
        std::wistringstream numbers(line);
        std::vector<int> row;
        int value;
        while (numbers >> value) row.push_back(value);
        if (!row.empty()) matrix.push_back(row);
    }
    for (const auto& row : matrix) {
        if (row.size() != matrix.size()) return false;
    }
    return !matrix.empty();
}

long double Determinant() {
    const size_t n = matrix.size();
    std::vector<std::vector<long double>> a(n, std::vector<long double>(n));
    for (size_t i = 0; i < n; ++i)
        for (size_t j = 0; j < n; ++j) a[i][j] = matrix[i][j];

    long double det = 1;
    for (size_t k = 0; k < n; ++k) {
        size_t pivot = k;
        for (size_t i = k + 1; i < n; ++i)
            if (std::fabs(a[i][k]) > std::fabs(a[pivot][k])) pivot = i;
        if (a[pivot][k] == 0) return 0;
        if (pivot != k) {
            std::swap(a[pivot], a[k]);
            det = -det;
        }
        det *= a[k][k];
        for (size_t i = k + 1; i < n; ++i) {
            long double factor = a[i][k] / a[k][k];
            for (size_t j = k; j < n; ++j) a[i][j] -= factor * a[k][j];
        }
    }
    return det;
}

std::wstring Format(long double value) {
    wchar_t buffer[64];
    double rounded = static_cast<double>(std::round(value));
    if (std::fabs(rounded) < 9e15) {
        swprintf(buffer, 64, L"%lld", static_cast<long long>(rounded));
    } else {
        swprintf(buffer, 64, L"%.6e", static_cast<double>(value));
    }
    return buffer;
}

void OnReadClipboard(HWND hwnd, HWND manager) {
    std::wstring text;
    if (!ReadClipboard(hwnd, text)) {
        result = L"Не вдалося прочитати Clipboard";
    } else if (!Parse(text)) {
        result = L"У Clipboard немає квадратної матриці";
    } else {
        result = L"det = " + Format(Determinant());
    }
    InvalidateRect(hwnd, nullptr, TRUE);

    COPYDATASTRUCT data{ CopyDeterminant, static_cast<DWORD>((result.size() + 1) * sizeof(wchar_t)),
        const_cast<wchar_t*>(result.c_str()) };
    if (manager) SendMessageW(manager, WM_COPYDATA, reinterpret_cast<WPARAM>(hwnd), reinterpret_cast<LPARAM>(&data));
}

void Paint(HWND hwnd) {
    PAINTSTRUCT ps{};
    HDC dc = BeginPaint(hwnd, &ps);
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
    const wchar_t* title = L"Матриця, прочитана з Clipboard:";
    TextOutW(dc, 10, 10, title, lstrlenW(title));
    const int cellW = 44, cellH = 22;
    const int n = static_cast<int>(matrix.size());
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            RECT cell{ 10 + j * cellW, 40 + i * cellH, 10 + (j + 1) * cellW, 40 + (i + 1) * cellH };
            std::wstring value = std::to_wstring(matrix[i][j]);
            DrawTextW(dc, value.c_str(), -1, &cell, DT_RIGHT | DT_SINGLELINE | DT_VCENTER);
        }
    }

    HFONT big = CreateFontW(28, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    HGDIOBJ old = SelectObject(dc, big);
    TextOutW(dc, 10, 55 + n * cellH, result.c_str(), static_cast<int>(result.size()));
    SelectObject(dc, old);
    DeleteObject(big);
    EndPaint(hwnd, &ps);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == MsgReadClipboard()) {
        OnReadClipboard(hwnd, reinterpret_cast<HWND>(wParam));
        return 0;
    }
    switch (message) {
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
    wc.lpszClassName = Object3Class;
    wc.lpfnWndProc = WindowProc;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
    RegisterClassW(&wc);
    HWND hwnd = CreateWindowExW(0, Object3Class, L"Object3 - детермінант матриці",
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
