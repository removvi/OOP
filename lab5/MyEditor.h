#pragma once

#include <windows.h>
#include <functional>
#include "Shape.h"

class MyEditor {
public:
    static MyEditor& Instance();

    MyEditor(const MyEditor&) = delete;
    MyEditor& operator=(const MyEditor&) = delete;

    void Start(Shape* shape);
    void OnLBdown(HWND hwnd, POINT point);
    void OnMouseMove(HWND hwnd, POINT point);
    void OnLBup(HWND hwnd, POINT point);
    void OnPaint(HWND hwnd);

    int Count() const { return count; }
    const Shape* At(int index) const { return pcshape[index]; }
    void Select(HWND hwnd, int index);
    void Remove(HWND hwnd, int index);
    void Clear(HWND hwnd);
    bool Save(const wchar_t* path) const;
    bool Load(HWND hwnd, const wchar_t* path);

    void SetOnChanged(std::function<void()> callback) { onChanged = std::move(callback); }

private:
    MyEditor();
    ~MyEditor();
    bool Add(Shape* shape);
    void Notify() { if (onChanged) onChanged(); }

    static constexpr int Capacity = 118;

    Shape** pcshape;
    int count{};
    int selected{-1};
    Shape* current{};
    bool drawing{};
    POINT first{};
    std::function<void()> onChanged;
};
