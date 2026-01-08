#pragma once

#include "../common/protocol.h"
#include "game_manager.h"
#include <memory>
#include <string>
#include <thread>
#include <sys/socket.h>

namespace TimeGame {

class ConnectionHandler {
public:
    ConnectionHandler(int client_socket, std::shared_ptr<GameManager> game_manager);
    ~ConnectionHandler();
    
    void start();
    
private:
    void handleClient();
    void processMessage(const Message& msg);
    void sendMessage(const Message& msg);
    void sendGameState(const std::string& game_id);
    
    int client_socket_;
    std::shared_ptr<GameManager> game_manager_;
    std::unique_ptr<std::thread> handler_thread_;
    std::string player_id_;
    std::string current_game_id_;
    bool running_;
};

} // namespace TimeGame
