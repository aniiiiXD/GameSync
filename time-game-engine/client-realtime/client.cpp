#include "client.h"
#include "../common/time_utils.h"
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

namespace TimeGame {

RealtimeClient::RealtimeClient(const std::string& host, int port)
    : host_(host)
    , port_(port)
    , socket_(-1)
    , running_(false)
{}

RealtimeClient::~RealtimeClient() {
    disconnect();
}

bool RealtimeClient::connect() {
    socket_ = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_ < 0) {
        std::cerr << "[Client] Failed to create socket" << std::endl;
        return false;
    }
    
    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port_);
    
    if (inet_pton(AF_INET, host_.c_str(), &server_addr.sin_addr) <= 0) {
        std::cerr << "[Client] Invalid address" << std::endl;
        close(socket_);
        return false;
    }
    
    if (::connect(socket_, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        std::cerr << "[Client] Failed to connect to server" << std::endl;
        close(socket_);
        return false;
    }
    
    running_ = true;
    receive_thread_ = std::make_unique<std::thread>(&RealtimeClient::receiveMessages, this);
    
    std::cout << "[Client] Connected to server" << std::endl;
    return true;
}

void RealtimeClient::disconnect() {
    running_ = false;
    
    if (socket_ >= 0) {
        close(socket_);
        socket_ = -1;
    }
    
    if (receive_thread_ && receive_thread_->joinable()) {
        receive_thread_->join();
    }
}

void RealtimeClient::createGame(int64_t round_duration_ms, int num_rounds) {
    Message msg;
    msg.type = MessageType::CREATE_GAME;
    msg.timestamp = getCurrentTimeMs();
    msg.payload = "1|" + std::to_string(round_duration_ms) + "|" + std::to_string(num_rounds);
    sendMessage(msg);
}

void RealtimeClient::joinGame(const std::string& game_id) {
    Message msg;
    msg.type = MessageType::JOIN_GAME;
    msg.timestamp = getCurrentTimeMs();
    msg.payload = game_id;
    sendMessage(msg);
}

void RealtimeClient::submitAnswer(const std::string& answer) {
    Message msg;
    msg.type = MessageType::SUBMIT_ANSWER;
    msg.timestamp = getCurrentTimeMs();
    msg.payload = answer;
    sendMessage(msg);
}

void RealtimeClient::sendMessage(const Message& msg) {
    std::string data = serializeMessage(msg);
    send(socket_, data.c_str(), data.length(), 0);
}

void RealtimeClient::receiveMessages() {
    char buffer[4096];
    
    while (running_) {
        ssize_t bytes_received = recv(socket_, buffer, sizeof(buffer) - 1, 0);
        
        if (bytes_received <= 0) {
            std::cout << "[Client] Disconnected from server" << std::endl;
            running_ = false;
            break;
        }
        
        buffer[bytes_received] = '\0';
        std::string data(buffer);
        
        try {
            Message msg = deserializeMessage(data);
            handleMessage(msg);
        } catch (const std::exception& e) {
            std::cerr << "[Client] Error processing message: " << e.what() << std::endl;
        }
    }
}

void RealtimeClient::handleMessage(const Message& msg) {
    switch (msg.type) {
        case MessageType::GAME_CREATED:
            game_id_ = msg.payload;
            std::cout << "\n✓ Game created: " << game_id_ << std::endl;
            std::cout << "Share this ID with another player to join!\n" << std::endl;
            break;
            
        case MessageType::GAME_JOINED:
            if (msg.payload.find("Welcome") != std::string::npos) {
                player_id_ = msg.payload.substr(8);
                std::cout << "✓ Connected as: " << player_id_ << std::endl;
            } else {
                game_id_ = msg.payload;
                std::cout << "\n✓ Joined game: " << game_id_ << std::endl;
            }
            break;
            
        case MessageType::GAME_STATE:
            current_state_ = deserializeGameState(msg.payload);
            displayGameState(current_state_);
            break;
            
        case MessageType::GAME_OVER:
            std::cout << "\n🏁 GAME OVER!" << std::endl;
            std::cout << "Result: " << msg.payload << std::endl;
            break;
            
        case MessageType::ERROR_MSG:
            std::cout << "\n❌ Error: " << msg.payload << std::endl;
            break;
            
        default:
            break;
    }
}

void RealtimeClient::displayGameState(const GameState& state) {
    std::cout << "\n========================================" << std::endl;
    std::cout << "          REAL-TIME GAME STATE" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Game ID: " << state.game_id << std::endl;
    
    if (state.status == GameStatus::IN_PROGRESS) {
        std::cout << "\n🎯 Question: " << state.current_question << std::endl;
        std::cout << "⏱️  Time remaining: " << (state.player_a.remaining_time_ms / 1000.0) << "s" << std::endl;
    }
    
    std::cout << "\n";
    
    // Scores
    std::cout << "Player A (" << state.player_a.id << ")" << std::endl;
    std::cout << "  Score: " << state.player_a.score << " points" << std::endl;
    
    std::cout << "\n";
    
    std::cout << "Player B (" << state.player_b.id << ")" << std::endl;
    std::cout << "  Score: " << state.player_b.score << " points" << std::endl;
    
    std::cout << "\n========================================\n" << std::endl;
    
    if (state.status == GameStatus::IN_PROGRESS) {
        std::cout << "⚡ Type your answer quickly!" << std::endl;
    }
}

void RealtimeClient::run() {
    std::cout << "\n========================================" << std::endl;
    std::cout << "       REAL-TIME GAME CLIENT" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "\nCommands:" << std::endl;
    std::cout << "  create <duration_ms> <rounds>  - Create a new game" << std::endl;
    std::cout << "  join <game_id>                 - Join an existing game" << std::endl;
    std::cout << "  <answer>                       - Submit your answer" << std::endl;
    std::cout << "  quit                           - Exit\n" << std::endl;
    
    std::string line;
    while (running_ && std::getline(std::cin, line)) {
        if (line == "quit") {
            break;
        }
        
        if (line.rfind("create ", 0) == 0) {
            size_t space = line.find(' ', 7);
            int64_t duration = std::stoll(line.substr(7, space - 7));
            int rounds = std::stoi(line.substr(space + 1));
            createGame(duration, rounds);
        } else if (line.rfind("join ", 0) == 0) {
            std::string game_id = line.substr(5);
            joinGame(game_id);
        } else if (!line.empty()) {
            // Treat any other input as an answer
            submitAnswer(line);
        }
    }
}

} // namespace TimeGame
