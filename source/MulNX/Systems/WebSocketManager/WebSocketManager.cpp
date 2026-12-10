#include "WebSocketManager.hpp"
#include <nlohmann/json.hpp>

bool WebSocketManager::Init() {
    // 关闭它自带的日志功能
    this->server.clear_access_channels(websocketpp::log::alevel::all);
    this->server.clear_error_channels(websocketpp::log::elevel::all);

    auto path = this->PathGet("Config") / "config.yaml";
    try {
        auto yaml = YAML::LoadFilePath(path);
        this->port = yaml["port"].as<uint16_t>();
        this->LogSucc(std::format("从配置文件中读取到指定端口号：{}", this->port));
    }
    catch (const std::exception& e) {
        this->LogError(e.what());
        this->LogError(std::format("解析 yaml 配置出错，端口保持默认{}", this->port));
        return false;
    }
    
    // 初始化服务器
    this->server.init_asio();

    this->server.set_open_handler([](ConnectionHandle handle) {
        ins->connectionHandles.insert(handle);
        });
    this->server.set_close_handler([](ConnectionHandle handle) {
        ins->connectionHandles.erase(handle);
        });
    
    // 注册句柄
    this->server.set_message_handler([](websocketpp::connection_hdl hdl, Server::message_ptr netMsg) {
        ins->OnWebMsg(hdl, netMsg);
        });
    
    this->SubscribeSync("System/Init/End", [](auto&&...) {
        auto* pMsgManager = ins->FindModule<MulNX::MessageManager>();
        for (auto& [type, meta] : pMsgManager->GetMsgInfo()) {
            if (!meta.isAsync)continue;
            if (!meta.makingHandler)continue;
            ins->trans[type] = meta.makingHandler;
        }

        ins->SendTask("Update", "MulNXMain", []() {
            ins->Update();
            return true;
            });

        ins->SendTask("server::run", "Web", []() {
            try {
                if (!ins->pGlobalVars->SystemReady.load()) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                    return true;
                }
                // 这里还是监听本机吧，高级用户自己改代码
                ins->server.listen("127.0.0.1", std::to_string(ins->port));
                ins->server.start_accept();
                ins->LogSucc(std::format("即将监听端口：{}", ins->port));
                // 阻塞调用
                ins->serverRunning = true;
                ins->server.run();
            }
            catch (const std::exception& e) {
                ins->LogError(std::format("网络功能启动失败！报错：{}", e.what()));
            }
            ins->serverRunning = false;
            ins->LogWarning("网络功能已停止运行！");
            return false;
            });
        });
    
    return true;
}

bool WebSocketManager::Deinit() {
    this->server.stop();
    return true;
}

void WebSocketManager::OnWebMsg(websocketpp::connection_hdl hdl, Server::message_ptr netMsg) {
    std::string error{};
    try {
        // 先假设发了一个json
        auto json = nlohmann::json::parse(netMsg->get_payload());

        auto type = json["type"].get<std::string>();
        auto payload = json["payload"].get<std::string>();

        auto hash = MulNX::HashString(type);

        auto it = this->trans.find(hash);
        if (it == this->trans.end())throw MulNX::Exception(std::format("unregister cmd: {}", type));

        MulNX::Message msg(hash);
        try {
            it->second(msg, payload);
        }
        catch (std::exception& e) {
            throw MulNX::Exception(std::format("trans fail: {}", e.what()));
        }

        this->PublishAsync(std::move(msg));
        this->server.send(hdl, "已投入消息总线" + netMsg->get_payload(), netMsg->get_opcode());
        return;
    }
    catch (const websocketpp::exception& e) {
        error = std::format("error: {} desc: {}", netMsg->get_payload(), e.what());
    }
    catch (const MulNX::Exception& e) {
        error = std::format("error: {} desc: {}", netMsg->get_payload(), e.what());
    }
    catch (const std::exception& e) {
        error = std::format("error: {} desc: {}", netMsg->get_payload(), e.what());
    }
    catch (...) {
        error = std::format("error: {} desc: unknown", netMsg->get_payload());
    }
    this->server.send(hdl, error, netMsg->get_opcode());
    this->LogError(std::move(error));
}

void WebSocketManager::PostWebMsg(std::string& msg) {
    if(!this->serverRunning.load())return;
    auto& ios = this->server.get_io_service();
    ios.post([msg]()mutable {
        // 遍历所有连接并发送
        for (auto hdl : ins->connectionHandles) {
            try {
                ins->server.send(hdl, msg, websocketpp::frame::opcode::text);
            }
            catch (const websocketpp::exception& e) {
                ins->LogError("网络消息发送失败！内容：" + msg);
            }
        }});
}