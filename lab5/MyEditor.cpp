#include "MyEditor.h"
#include <cstdio>

MyEditor& MyEditor::Instance() {
    static MyEditor instance;
    return instance;
}

MyEditor::MyEditor() : pcshape(new Shape*[Capacity]{}) {}

MyEditor::~MyEditor() {
    for (int i = 0; i < count; ++i) delete pcshape[i];
    delete[] pcshape;
    delete current;
}

void MyEditor::Start(Shape* shape) {
    delete current;
    current = shape;
    drawing = false;
}

bool MyEditor::Add(Shape* shape) {
    if (count >= Capacity) return false;
    pcshape[count++] = shape;
    return true;
}

void MyEditor::OnLBdown(HWND hwnd, POINT point) {
    if (!current) return;
    first = point;
    current->Set(point.x, point.y, point.x, point.y);
    drawing = true;
    SetCapture(hwnd);
}

void MyEditor::OnMouseMove(HWND hwnd, POINT point) {
    if (!drawing) return;
    current->Set(first.x, first.y, point.x, point.y);
    InvalidateRect(hwnd, nullptr, FALSE);
}

void MyEditor::OnLBup(HWND hwnd, POINT point) {
    if (!drawing) return;
    drawing = false;
    ReleaseCapture();
    current->Set(first.x, first.y, point.x, point.y);
    if (Add(current)) {
        current = current->Clone();
        Notify();
    } else {
        MessageBoxW(hwnd, L"Досягнуто ліміт 118 об'єктів.", L"Lab5", MB_OK | MB_ICONWARNING);
    }
    InvalidateRect(hwnd, nullptr, FALSE);
}

void MyEditor::OnPaint(HWND hwnd) {
    PAINTSTRUCT paint{};
    HDC dc = BeginPaint(hwnd, &paint);
    RECT client{};
    GetClientRect(hwnd, &client);
    HDC buffer = CreateCompatibleDC(dc);
    HBITMAP bitmap = CreateCompatibleBitmap(dc, client.right, client.bottom);
    HGDIOBJ oldBitmap = SelectObject(buffer, bitmap);
    FillRect(buffer, &client, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));

    for (int i = 0; i < count; ++i) pcshape[i]->Show(buffer, false);
    if (drawing) current->Show(buffer, true);

    if (selected >= 0 && selected < count) {
        RECT r = pcshape[selected]->Bounds();
        InflateRect(&r, 5, 5);
        HPEN pen = CreatePen(PS_DASH, 1, RGB(220, 0, 0));
        HGDIOBJ oldPen = SelectObject(buffer, pen);
        HGDIOBJ oldBrush = SelectObject(buffer, GetStockObject(HOLLOW_BRUSH));
        Rectangle(buffer, r.left, r.top, r.right, r.bottom);
        SelectObject(buffer, oldBrush);
        SelectObject(buffer, oldPen);
        DeleteObject(pen);
    }

    BitBlt(dc, 0, 0, client.right, client.bottom, buffer, 0, 0, SRCCOPY);
    SelectObject(buffer, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(buffer);
    EndPaint(hwnd, &paint);
}

void MyEditor::Select(HWND hwnd, int index) {
    selected = index;
    InvalidateRect(hwnd, nullptr, FALSE);
}

void MyEditor::Remove(HWND hwnd, int index) {
    if (index < 0 || index >= count) return;
    delete pcshape[index];
    for (int i = index; i < count - 1; ++i) pcshape[i] = pcshape[i + 1];
    pcshape[--count] = nullptr;
    selected = -1;
    Notify();
    InvalidateRect(hwnd, nullptr, FALSE);
}

void MyEditor::Clear(HWND hwnd) {
    for (int i = 0; i < count; ++i) {
        delete pcshape[i];
        pcshape[i] = nullptr;
    }
    count = 0;
    selected = -1;
    Notify();
    InvalidateRect(hwnd, nullptr, FALSE);
}

bool MyEditor::Save(const wchar_t* path) const {
    FILE* file = _wfopen(path, L"w");
    if (!file) return false;
    std::fprintf(file, "# Lab5: type x1 y1 x2 y2\n");
    for (int i = 0; i < count; ++i) {
        long x1, y1, x2, y2;
        pcshape[i]->Get(x1, y1, x2, y2);
        std::fprintf(file, "%s %ld %ld %ld %ld\n", pcshape[i]->Key(), x1, y1, x2, y2);
    }
    std::fclose(file);
    return true;
}

bool MyEditor::Load(HWND hwnd, const wchar_t* path) {
    FILE* file = _wfopen(path, L"r");
    if (!file) return false;
    for (int i = 0; i < count; ++i) delete pcshape[i];
    count = 0;
    selected = -1;

    char line[256];
    while (std::fgets(line, sizeof(line), file)) {
        char key[64];
        long x1, y1, x2, y2;
        if (line[0] == '#') continue;
        if (std::sscanf(line, "%63s %ld %ld %ld %ld", key, &x1, &y1, &x2, &y2) != 5) continue;
        Shape* shape = CreateShapeByKey(key);
        if (!shape) continue;
        shape->Set(x1, y1, x2, y2);
        if (!Add(shape)) { delete shape; break; }
    }
    std::fclose(file);
    Notify();
    InvalidateRect(hwnd, nullptr, FALSE);
    return true;
}
