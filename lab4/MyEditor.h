#pragma once

#include <windows.h>
#include "Shape.h"

class MyEditor {
public:
    MyEditor();
    ~MyEditor();
    MyEditor(const MyEditor&) = delete;
    MyEditor& operator=(const MyEditor&) = delete;

    void Start(Shape* shape);
    void OnLBdown(HWND hwnd, POINT point);
    void OnMouseMove(HWND hwnd, POINT point);
    void OnLBup(HWND hwnd, POINT point);
    void OnPaint(HWND hwnd);
    void Clear(HWND hwnd);

private:
    static constexpr int Capacity = 118;

    Shape** pcshape;
    int count{};
    Shape* current{};
    bool drawing{};
    POINT first{};
};
