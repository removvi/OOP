#include "MyEditor.h"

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
    if (count < Capacity) {
        pcshape[count++] = current;
        current = current->Clone();
    } else {
        MessageBoxW(hwnd, L"Досягнуто ліміт 118 об'єктів.", L"Lab4", MB_OK | MB_ICONWARNING);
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

    BitBlt(dc, 0, 0, client.right, client.bottom, buffer, 0, 0, SRCCOPY);
    SelectObject(buffer, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(buffer);
    EndPaint(hwnd, &paint);
}

void MyEditor::Clear(HWND hwnd) {
    for (int i = 0; i < count; ++i) {
        delete pcshape[i];
        pcshape[i] = nullptr;
    }
    count = 0;
    InvalidateRect(hwnd, nullptr, FALSE);
}
