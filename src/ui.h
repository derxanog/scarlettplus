#pragma once

#include "common.h"

inline constexpr int kDesignW = 940;
inline constexpr int kDesignH = 620;

LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
void InitUiState(DWORD initialDpi, bool elevated);
