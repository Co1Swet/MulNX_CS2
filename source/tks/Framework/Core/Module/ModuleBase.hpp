#pragma once
#include "ModuleCoroutine.hpp"
#include <shared_mutex>
#include <queue>

namespace tks {
    class MessageChannel;

    class ModuleBase :public ModuleCoroutine {
        std::queue<tks::Message> bufferMsgs{};
        TKSHandle hModule;
    protected:
        mutable std::shared_mutex smutex;
    public:
        tks::MessageChannel* msgChannel;

    private:
        tks::IModule* FindModule(const std::string& name)const;
        TKSHandle GetHandle()const override final;
        void SetHandle(TKSHandle handle)override final;
    protected:
        void Update()override final;
    public:
        bool DrainBootstraps(tks::Framework::Core* core)override final;
        bool EntryInit()override final;
        bool EntryDeinit()override final;
        
        template<typename T>
        inline T* FindModule()const {
            auto finded = static_cast<T*>(this->FindModule(std::string(T::GetLeafName())));
            auto pStatic = &T::GetInstance();
            if (finded != pStatic)return nullptr;
            return pStatic;
        }
    };
}