#pragma once
#include <tks/Framework/Base/fs.hpp>

namespace tks {
    class PathManager;
    template<typename T>
    class PathMixin {
        T* This() { return static_cast<T*>(this); }
        PathManager* pPath = nullptr;
    public:
        PathMixin() {
            This()->bootstraps.push_back([this]() {
                this->pPath = This()->FindModule<PathManager>();
                return true;
                });
        }
        fs::path PathGet(const std::string& Target) {
            return this->pPath->PathGetForModule(This()->GetName(), Target);
        }
        PathManager* Path()const {
            return this->pPath;
        }
    };
}