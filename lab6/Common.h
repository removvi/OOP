#pragma once

#include <windows.h>

constexpr wchar_t Lab6Class[] = L"Lab6ManagerWindow";
constexpr wchar_t Object2Class[] = L"Lab6Object2Window";
constexpr wchar_t Object3Class[] = L"Lab6Object3Window";

constexpr ULONG_PTR CopyMatrixParams = 0x4C360001;
constexpr ULONG_PTR CopyDeterminant = 0x4C360002;

struct MatrixParams {
    int n;
    int min;
    int max;
};

inline UINT MsgDataReady() {
    static const UINT id = RegisterWindowMessageW(L"KPI.Lab6.DataReady");
    return id;
}

inline UINT MsgReadClipboard() {
    static const UINT id = RegisterWindowMessageW(L"KPI.Lab6.ReadClipboard");
    return id;
}
