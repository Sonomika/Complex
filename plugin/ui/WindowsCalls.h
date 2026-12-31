// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The few Windows functions the panel needs. windows.h itself clashes with the names in DPF.
#pragma once

#ifdef _WIN32
extern "C" __declspec(dllimport) short __stdcall GetAsyncKeyState(int);
extern "C" __declspec(dllimport) int __stdcall GetSystemMetrics(int);
extern "C" __declspec(dllimport) void* __stdcall GetFocus(void);
extern "C" __declspec(dllimport) void* __stdcall SetFocus(void*);
extern "C" __declspec(dllimport) void* __stdcall GetParent(void*);
extern "C" __declspec(dllimport) void* __stdcall ShellExecuteW(void*, const wchar_t*, const wchar_t*, const wchar_t*,
                                                               const wchar_t*, int);
#endif
