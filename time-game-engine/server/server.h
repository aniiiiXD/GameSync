#pragma once

#include "game_manager.h"
#include "connection_handler.h"
#include <memory>
#include <vector>
#include <thread>

namespace TimeGame {

class Server {
public:
    Server(int port);
    ~Server();
    
    void start();
    void stop();
    
private:
    void acceptConnections();
    void timeoutChecker();
    
    int port_;
    int server_socket_;
    bool running_;
    
    std::shared_ptr<GameManager> game_manager_;
    std::vector<std::unique_ptr<ConnectionHandler>> connections_;
    std::unique_ptr<std::thread> accept_thread_;
    std::unique_ptr<std::thread> timeout_thread_;
};

} // namespace TimeGame
