#pragma once

#include "../common/protocol.h"
#include <string>
#include <thread>
#include <atomic>

namespace TimeGame {

class RealtimeClient {
public:
    RealtimeClient(const std::string& host, int port);
    ~RealtimeClient();
    
    bool connect();
    void disconnect();
    
    void createGame(int64_t round_duration_ms, int num_rounds);
    void joinGame(const std::string& game_id);
    void submitAnswer(const std::string& answer);
    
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
