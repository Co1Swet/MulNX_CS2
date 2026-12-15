#pragma once
#include <Windows.h>
extern "C" {
    __declspec(dllexport) DWORD WINAPI TakeSense_Start(void* reserved);
}