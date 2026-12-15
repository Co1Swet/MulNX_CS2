#include "PathManager.hpp"
#include <tks/Framework/Core/Core.hpp>
#include <tks/Framework/Core/ModuleManager/ModuleManager.hpp>
#include <tks/Framework/Systems/Systems.hpp>
#include <tks/ThirdParty/pugixml/pugixml.hpp>

tks::PathManager::PathManager() {
    this->bootstraps.push_back([]() {
        WCHAR path[MAX_PATH] = { 0 };
        GetModuleFileNameW(ins->Core->hMyOriginModule, path, MAX_PATH);
        auto filePath = fs::path(path);
        ins->Root = filePath.parent_path().parent_path();

        ins->CoreName = ins->Core->GetOriginName();
        ins->CoreRoot = ins->Root / ins->CoreName;
        ins->LoadPathLists(ins->Root / "PathLists.xml");
        ins->CheckShared();
        return true;
        });
}

bool tks::PathManager::Init() {
    
    return true;
}

bool tks::PathManager::LoadPathLists(const fs::path& xmlPath) {
    pugi::xml_document xml;
    pugi::xml_parse_result result = xml.load_file(xmlPath.wstring().c_str());
    if (!result)tks::ErrorTerminate("PathLists.xml加载失败，请检查");
    auto nodePath = xml.child("Path");
    auto nodeShared = nodePath.child("Shared");
    if (!nodeShared)tks::ErrorTerminate("PathLists.xml文件疑似损坏");
    for (const auto& nodeShardPath : nodeShared.children("Path")) {
        // 这里不需要担心损坏，最差是空
        this->Shareds.push_back(nodeShardPath.attribute("Name").as_string());
    }
    return true;
}
bool tks::PathManager::CheckShared() {
    for (const auto& shared : this->Shareds) {
        fs::path Path = this->Root / shared;
        if (fs::exists(Path)) {
            this->LogInfo("检测到共享目录已创建：" + Path.string());
        }
        else {
            try {
                fs::create_directory(Path);
                this->LogSucc("成功创建新的共享目录" + Path.string());
            }
            catch (const std::exception& e) {
                this->LogError("在创建共享目录" + Path.string() + "时出现错误：" + e.what());
            }
        }
    }
    return true;
}

fs::path tks::PathManager::PathGetForModule(const std::string_view moduleName, const std::string& Target) {
    auto path = this->CoreRoot / moduleName / Target;
    if (!fs::exists(path)) {
        this->LogInfo(std::format("模块[{}]尝试访问不存在的文件夹，将尝试为其创建", moduleName));
        try {
            // 可创建多级目录
            if (!fs::create_directories(path)) {
                this->LogError("创建文件夹失败！路径：" + path.string());
                return {};
            }
            else {
                this->LogSucc("文件夹创建成功：" + path.string());
            }
        }
        catch (const fs::filesystem_error& e) {
            tks::ErrorTerminate("创建文件夹时发生文件系统错误：" + std::string(e.what()) + " 路径：" + path.string());
        }
        catch (...) {
            tks::ErrorTerminate("在创建文件夹时发生未知错误：" + path.string());
        }
    }
    else if (!fs::is_directory(path)) {
        tks::ErrorTerminate(std::format("模块[{}]的路径存在但不是文件夹：{}", moduleName, path.string()));
    }

    return path;
}

fs::path tks::PathManager::PathGetForShared(const std::string& Target) {
    auto path = this->Root / Target;

    if (!fs::exists(path)) {
        this->LogInfo("共享资源路径不存在，将尝试为其创建：" + path.string());
        try {
            // 可创建多级目录
            if (!fs::create_directories(path)) {
                this->LogError("创建共享目录失败！路径：" + path.string());
                return {};
            }
            else {
                this->LogSucc("共享目录创建成功：" + path.string());
            }
        }
        catch (const fs::filesystem_error& e) {
            tks::ErrorTerminate("创建共享目录时发生文件系统错误：" + std::string(e.what()) + " 路径：" + path.string());
        }
        catch (...) {
            tks::ErrorTerminate("在创建共享目录时发生未知错误：" + path.string());
        }
    }
    else if (!fs::is_directory(path)) {
        tks::ErrorTerminate("共享路径存在但不是文件夹：" + path.string());
    }

    return path;
}