#pragma once

#include "common.h"

enum JobType {
    JOB_BOOST = 1,
    JOB_REVERT = 2,
    JOB_SCARLETT = 3,
    JOB_REOPEN = 4
};

struct JobParam {
    HWND hwnd;
    int type;
};

void PostLogLine(HWND hwnd, const std::wstring& text);

void DoBoost(HWND hwnd);
void DoRevert(HWND hwnd);
void DoReopen(HWND hwnd);
bool LaunchScarlett(HWND hwnd);

SystemTelemetry SampleTelemetry();

DWORD WINAPI JobThread(LPVOID param);
