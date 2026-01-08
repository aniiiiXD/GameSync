#include "client.h"
#include "../common/time_utils.h"
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

namespace TimeGame {

TurnBasedClient::TurnBasedClient(const std::string& host, int port)
    : host_(host)
    , port_(port)
    , socket_(-1)
    , running_(false)
{}

TurnBasedClient::~TurnBasedClient() {
    disconnect();
}

bool TurnBasedClient::connect() {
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
    receive_thread_ = std::make_unique<std::thread>(&TurnBasedClient::receiveMessages, this);
    
    std::cout << "[Client] Connected to server" << std::endl;
    return true;
}

void TurnBasedClient::disconnect() {
    running_ = false;
    
    if (socket_ >= 0) {
        close(socket_);
        socket_ = -1;
    }
    
    if (receive_thread_ && receive_thread_->joinable()) {
        receive_thread_->join();
    }
}

void TurnBasedClient::createGame(int64_t time_ms) {
    Message msg;
    msg.type = MessageType::CREATE_GAME;
    msg.timestamp = getCurrentTimeMs();
    msg.payload = "0|" + std::to_string(time_ms) + "|0";  // Turn-based mode
    sendMessage(msg);
}

void TurnBasedClient::joinGame(const std::string& game_id) {
    Message msg;
    msg.type = MessageType::JOIN_GAME;
    msg.timestamp = getCurrentTimeMs();
    msg.payload = game_id;
    sendMessage(msg);
}

void TurnBasedClient::makeMove(const std::string& move) {
    Message msg;
    msg.type = MessageType::MAKE_MOVE;
    msg.timestamp = getCurrentTimeMs();
    msg.payload = move;
    sendMessage(msg);
}

void TurnBasedClient::sendMessage(const Message& msg) {
    std::string data = serializeMessage(msg);
    send(socket_, data.c_str(), data.length(), 0);
}

void TurnBasedClient::receiveMessages() {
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

void TurnBasedClient::handleMessage(const Message& msg) {
    switch (msg.type) {
        case MessageType::GAME_CREATED:
            game_id_ = msg.payload;
            std::cout << "\n✓ Game created: " << game_id_ << std::endl;
            std::cout << "Share this ID with another player to join!\n" << std::endl;
            break;
            
        case MessageType::GAME_JOINED:
            if (msg.payload.find("Welcome") != std::string::npos) {
                player_id_ = msg.payload.substr(8);  // Extract player ID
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

void TurnBasedClient::displayGameState(const GameState& state) {
    std::cout << "\n========================================" << std::endl;
    std::cout << "         TURN-BASED GAME STATE" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Game ID: " << state.game_id << std::endl;
    std::cout << "\n";
    
    // Player A
    std::cout << "Player A (" << state.player_a.id << ")" << std::endl;
    std::cout << "  Time: " << (state.player_a.remaining_time_ms / 1000.0) << "s" << std::endl;
    std::cout << "  Status: " << (state.player_a.is_active ? "⏱️  ACTIVE" : "⏸️  WAITING") << std::endl;
    
    std::cout << "\n";
    
    // Player B
    std::cout << "Player B (" << state.player_b.id << ")" << std::endl;
    std::cout << "  Time: " << (state.player_b.remaining_time_ms / 1000.0) << "s" << std::endl;
    std::cout << "  Status: " << (state.player_b.is_active ? "⏱️  ACTIVE" : "⏸️  WAITING") << std::endl;
    
    std::cout << "\n========================================\n" << std::endl;
    
    // Show whose turn it is
    if (player_id_ == state.player_a.id && state.player_a.is_active) {
        std::cout << "🎯 YOUR TURN! Type 'move' to make a move" << std::endl;
    } else if (player_id_ == state.player_b.id && state.player_b.is_active) {
        std::cout << "🎯 YOUR TURN! Type 'move' to make a move" << std::endl;
    } else {
        std::cout << "⏳ Waiting for opponent..." << std::endl;
    }
}

void TurnBasedClient::run() {
    std::cout << "\n========================================" << std::endl;
    std::cout << "     TURN-BASED GAME CLIENT" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "\nCommands:" << std::endl;
    std::cout << "  create <time_ms>  - Create a new game" << std::endl;
    std::cout << "  join <game_id>    - Join an existing game" << std::endl;
    std::cout << "  move              - Make a move (when it's your turn)" << std::endl;
    std::cout << "  quit              - Exit\n" << std::endl;
    
    std::string line;
    while (running_ && std::getline(std::cin, line)) {
        if (line == "quit") {
            break;
        }
        
        if (line.rfind("create ", 0) == 0) {
            int64_t time_ms = std::stoll(line.substr(7));
            createGame(time_ms);
        } else if (line.rfind("join ", 0) == 0) {
            std::string game_id = line.substr(5);
            joinGame(game_id);
        } else if (line == "move") {
            makeMove("move_data");
        }
    }
}

} // namespace TimeGame
