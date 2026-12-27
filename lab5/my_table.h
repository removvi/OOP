#pragma once

#include <windows.h>
#include <functional>
#include <string>
#include <vector>

class MyTable {
public:
    using Row = std::vector<std::wstring>;
    using IndexHandler = std::function<void(int)>;

    explicit MyTable(std::vector<std::wstring> columns);
    ~MyTable();
    MyTable(const MyTable&) = delete;
    MyTable& operator=(const MyTable&) = delete;

    bool Open(HWND owner, HINSTANCE instance);
    void Close();
    bool IsOpen() const { return dialog_ != nullptr; }
    void SetRows(std::vector<Row> rows);
    bool PreTranslate(MSG* message);

    void OnSelect(IndexHandler handler) { onSelect_ = std::move(handler); }
    void OnDelete(IndexHandler handler) { onDelete_ = std::move(handler); }
    void OnClosed(std::function<void()> handler) { onClosed_ = std::move(handler); }

private:
    static INT_PTR CALLBACK DialogProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    INT_PTR HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    void CreateControls(HWND hwnd);
    void Layout();
    void Fill();
    void DeleteSelected();

    std::vector<std::wstring> columns_;
    std::vector<Row> rows_;
    HWND dialog_{};
    HWND list_{};
    HWND deleteButton_{};
    IndexHandler onSelect_;
    IndexHandler onDelete_;
    std::function<void()> onClosed_;
};
