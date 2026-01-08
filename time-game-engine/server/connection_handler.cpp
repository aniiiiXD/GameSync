#include "connection_handler.h"
#include <iostream>
#include <unistd.h>
#include <cstring>

namespace TimeGame {

ConnectionHandler::ConnectionHandler(int client_socket, std::shared_ptr<GameManager> game_manager)
    : client_socket_(client_socket)
    , game_manager_(game_manager)
    , running_(true)
{
    // Generate unique player ID
    static int player_counter = 1;
    player_id_ = "PLAYER" + std::to_string(player_counter++);
}

ConnectionHandler::~ConnectionHandler() {
    running_ = false;
    if (handler_thread_ && handler_thread_->joinable()) {
        handler_thread_->join();
    }
    close(client_socket_);
}

void ConnectionHandler::start() {
    handler_thread_ = std::make_unique<std::thread>(&ConnectionHandler::handleClient, this);
}

void ConnectionHandler::handleClient() {
    std::cout << "[Connection] Player " << player_id_ << " connected" << std::endl;
    
    // Send welcome message
    Message welcome;
    welcome.type = MessageType::GAME_JOINED;
    welcome.timestamp = getCurrentTimeMs();
    welcome.payload = "Welcome " + player_id_;
    sendMessage(welcome);
    
    char buffer[4096];
    while (running_) {
        ssize_t bytes_received = recv(client_socket_, buffer, sizeof(buffer) - 1, 0);
        
        if (bytes_received <= 0) {
            std::cout << "[Connection] Player " << player_id_ << " disconnected" << std::endl;
            break;
        }
        
        buffer[bytes_received] = '\0';
        std::string data(buffer);
        
        try {
            Message msg = deserializeMessage(data);
            processMessage(msg);
        } catch (const std::exception& e) {
            std::cerr << "[Connection] Error processing message: " << e.what() << std::endl;
        }
    }
}

void ConnectionHandler::processMessage(const Message& msg) {
    switch (msg.type) {
        case MessageType::CREATE_GAME: {
            // Format: "mode|time_ms|rounds"
            // Example: "0|180000|0" for turn-based 3min
            // Example: "1|10000|5" for real-time 10sec/round, 5 rounds
            
            size_t pos1 = msg.payload.find('|');
            size_t pos2 = msg.payload.find('|', pos1 + 1);
            
            int mode = std::stoi(msg.payload.substr(0, pos1));
            int64_t time_param = std::stoll(msg.payload.substr(pos1 + 1, pos2 - pos1 - 1));
            int rounds = std::stoi(msg.payload.substr(pos2 + 1));
            
            if (mode == 0) {
                // Turn-based
                current_game_id_ = game_manager_->createTurnBasedGame(player_id_, time_param);
            } else {
                // Real-time
                current_game_id_ = game_manager_->createRealtimeGame(player_id_, time_param, rounds);
            }
            
            Message response;
            response.type = MessageType::GAME_CREATED;
            response.timestamp = getCurrentTimeMs();
            response.payload = current_game_id_;
            sendMessage(response);
            
            sendGameState(current_game_id_);
            break;
        }
        
        case MessageType::JOIN_GAME: {
            std::string game_id = msg.payload;
            bool success = game_manager_->joinGame(game_id, player_id_);
            
            if (success) {
                current_game_id_ = game_id;
                Message response;
                response.type = MessageType::GAME_JOINED;
                response.timestamp = getCurrentTimeMs();
                response.payload = game_id;
                sendMessage(response);
                
                sendGameState(game_id);
            } else {
                Message error;
                error.type = MessageType::ERROR_MSG;
                error.timestamp = getCurrentTimeMs();
                error.payload = "Failed to join game";
                sendMessage(error);
            }
            break;
        }
        
        case MessageType::MAKE_MOVE: {
            // For turn-based games
            bool success = game_manager_->makeMove(current_game_id_, player_id_, msg.payload);
            
            if (success) {
                sendGameState(current_game_id_);
            }
            break;
        }
        
        case MessageType::SUBMIT_ANSWER: {
            // For real-time games
            bool success = game_manager_->submitAnswer(current_game_id_, player_id_, msg.payload);
            
            if (success) {
                sendGameState(current_game_id_);
            }
            break;
        }
        
        case MessageType::PING: {
            Message pong;
            pong.type = MessageType::TIME_SYNC;
            pong.timestamp = getCurrentTimeMs();
            pong.payload = msg.payload;  // Echo back client timestamp
            sendMessage(pong);
            break;
        }
        
        default:
            std::cout << "[Connection] Unknown message type from " << player_id_ << std::endl;
            break;
    }
}

void ConnectionHandler::sendMessage(const Message& msg) {
    std::string data = serializeMessage(msg);
    send(client_socket_, data.c_str(), data.length(), 0);
}

void ConnectionHandler::sendGameState(const std::string& game_id) {
    if (!game_manager_->gameExists(game_id)) {
        return;
    }
    
    GameState state = game_manager_->getGameState(game_id);
    
    Message msg;
    msg.type = MessageType::GAME_STATE;
    msg.timestamp = getCurrentTimeMs();
    msg.payload = serializeGameState(state);
    
    sendMessage(msg);
}

} // namespace TimeGame
