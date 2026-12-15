#pragma once
#include <tks/Framework/Framework.hpp>

class DLLInjectHelper final :public tks::Module<DLLInjectHelper> {
public:
    bool Init()override;
    bool InjectDll(HANDLE hProcess, const std::wstring& dllPath);
    bool InitDLL(HANDLE hProcess, const std::wstring& dllName, const char* initFuncName);
};