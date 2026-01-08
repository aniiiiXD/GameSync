#pragma once

#include "../common/protocol.h"
#include <string>
#include <thread>
#include <atomic>

namespace TimeGame {

class TurnBasedClient {
public:
    TurnBasedClient(const std::string& host, int port);
    ~TurnBasedClient();
    
    bool connect();
    void disconnect();
    
    void createGame(int64_t time_ms);
    void joinGame(const std::string& game_id);
    void makeMove(const std::string& move);
    
    void run();
    
private:
    void receiveMessages();
    void sendMessage(const Message& msg);
    void handleMessage(const Message& msg);
    void displayGameState(const GameState& state);
    
    std::string host_;
    int port_;
    int socket_;
    std::atomic<bool> running_;
    std::unique_ptr<std::thread> receive_thread_;
    
    std::string player_id_;
    std::string game_id_;
    GameState current_state_;
};

} // namespace TimeGame
