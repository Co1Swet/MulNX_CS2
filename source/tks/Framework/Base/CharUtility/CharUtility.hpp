#pragma once
#include <tks/Framework/Base/fs.hpp>
#include <string>

namespace tks {
    namespace CharUtility {
        std::wstring U8ToW(const std::string& u8String);
        std::string WToU8(const std::wstring& wString);
    }
}