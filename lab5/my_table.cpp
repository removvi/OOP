#include "my_table.h"
#include <commctrl.h>

namespace {
constexpr int IdList = 100;
constexpr int IdDelete = 101;

std::vector<WORD> BuildTemplate(const wchar_t* title) {
    std::vector<WORD> data(sizeof(DLGTEMPLATE) / sizeof(WORD), 0);
    auto dlg = reinterpret_cast<DLGTEMPLATE*>(data.data());
    dlg->style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | DS_SETFONT;
    dlg->cx = 260;
    dlg->cy = 200;
    data.push_back(0);
    data.push_back(0);
    for (const wchar_t* p = title; *p; ++p) data.push_back(*p);
    data.push_back(0);
    data.push_back(9);
    for (const wchar_t* p = L"Segoe UI"; *p; ++p) data.push_back(*p);
    data.push_back(0);
    return data;
}
}

MyTable::MyTable(std::vector<std::wstring> columns) : columns_(std::move(columns)) {}

MyTable::~MyTable() {
    if (dialog_) DestroyWindow(dialog_);
}

bool MyTable::Open(HWND owner, HINSTANCE instance) {
    if (dialog_) {
        SetForegroundWindow(dialog_);
        return true;
    }
    std::vector<WORD> tmpl = BuildTemplate(L"Таблиця об'єктів");
    dialog_ = CreateDialogIndirectParamW(instance, reinterpret_cast<DLGTEMPLATE*>(tmpl.data()),
        owner, DialogProc, reinterpret_cast<LPARAM>(this));
    if (!dialog_) return false;
    ShowWindow(dialog_, SW_SHOW);
    return true;
}

void MyTable::Close() {
    if (dialog_) DestroyWindow(dialog_);
}

void MyTable::SetRows(std::vector<Row> rows) {
    rows_ = std::move(rows);
    if (list_) Fill();
}

bool MyTable::PreTranslate(MSG* message) {
    return dialog_ && IsDialogMessageW(dialog_, message);
}

INT_PTR CALLBACK MyTable::DialogProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_INITDIALOG) SetWindowLongPtrW(hwnd, DWLP_USER, lParam);
    auto self = reinterpret_cast<MyTable*>(GetWindowLongPtrW(hwnd, DWLP_USER));
    return self ? self->HandleMessage(hwnd, message, wParam, lParam) : FALSE;
}

void MyTable::CreateControls(HWND hwnd) {
    HINSTANCE instance = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hwnd, GWLP_HINSTANCE));
    HFONT font = reinterpret_cast<HFONT>(SendMessageW(hwnd, WM_GETFONT, 0, 0));

    list_ = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, nullptr,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(IdList), instance, nullptr);
    ListView_SetExtendedListViewStyle(list_, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    SendMessageW(list_, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);

    for (size_t i = 0; i < columns_.size(); ++i) {
        LVCOLUMNW column{};
        column.mask = LVCF_TEXT | LVCF_WIDTH;
        column.cx = i == 1 ? 140 : 55;
        column.pszText = const_cast<wchar_t*>(columns_[i].c_str());
        ListView_InsertColumn(list_, static_cast<int>(i), &column);
    }

    deleteButton_ = CreateWindowExW(0, L"BUTTON", L"Видалити вибраний",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(IdDelete), instance, nullptr);
    SendMessageW(deleteButton_, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
}

void MyTable::Layout() {
    RECT client{};
    GetClientRect(dialog_, &client);
    const int pad = 8, buttonHeight = 28;
    MoveWindow(list_, pad, pad, client.right - 2 * pad, client.bottom - 3 * pad - buttonHeight, TRUE);
    MoveWindow(deleteButton_, pad, client.bottom - pad - buttonHeight, 160, buttonHeight, TRUE);
}

void MyTable::Fill() {
    ListView_DeleteAllItems(list_);
    for (size_t r = 0; r < rows_.size(); ++r) {
        for (size_t c = 0; c < rows_[r].size() && c < columns_.size(); ++c) {
            LVITEMW item{};
            item.mask = LVIF_TEXT;
            item.iItem = static_cast<int>(r);
            item.iSubItem = static_cast<int>(c);
            item.pszText = const_cast<wchar_t*>(rows_[r][c].c_str());
            if (c == 0) ListView_InsertItem(list_, &item);
            else ListView_SetItem(list_, &item);
        }
    }
}

void MyTable::DeleteSelected() {
    int index = ListView_GetNextItem(list_, -1, LVNI_SELECTED);
    if (index >= 0 && onDelete_) onDelete_(index);
}

INT_PTR MyTable::HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_INITDIALOG:
        dialog_ = hwnd;
        CreateControls(hwnd);
        Layout();
        Fill();
        return TRUE;
    case WM_SIZE:
        if (list_) Layout();
        return TRUE;
    case WM_COMMAND:
        if (LOWORD(wParam) == IdDelete) DeleteSelected();
        if (LOWORD(wParam) == IDCANCEL) Close();
        return TRUE;
    case WM_NOTIFY: {
        auto header = reinterpret_cast<NMHDR*>(lParam);
        if (header->idFrom != IdList) return FALSE;
        if (header->code == LVN_ITEMCHANGED) {
            auto change = reinterpret_cast<NMLISTVIEW*>(lParam);
            if ((change->uChanged & LVIF_STATE) && (change->uNewState & LVIS_SELECTED) && onSelect_) {
                onSelect_(change->iItem);
            }
        } else if (header->code == LVN_KEYDOWN) {
            if (reinterpret_cast<NMLVKEYDOWN*>(lParam)->wVKey == VK_DELETE) DeleteSelected();
        }
        return TRUE;
    }
    case WM_CLOSE:
        Close();
        return TRUE;
    case WM_DESTROY:
        if (dialog_ == hwnd) {
            dialog_ = nullptr;
            list_ = nullptr;
            if (onClosed_) onClosed_();
        }
        return TRUE;
    }
    return FALSE;
}
