#pragma once
#include <tks/Framework/Framework.hpp>
#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>
#include <set>

class WebSocketManager final :public tks::Module<WebSocketManager> {
    using Server = websocketpp::server<websocketpp::config::asio>;
    using ConnectionHandle = websocketpp::connection_hdl;
    Server server;
    uint16_t port = 55203;
    std::set<ConnectionHandle, std::owner_less<ConnectionHandle>>connectionHandles;
    std::atomic<bool> serverRunning = false;

    std::unordered_map<tks::MsgType, std::function<void(tks::Message&, std::string_view)>>trans{};
    bool Init()override;
    bool Deinit()override;

    void OnWebMsg(websocketpp::connection_hdl hdl, Server::message_ptr netMsg);
public:
    void PostWebMsg(std::string& msg);
};