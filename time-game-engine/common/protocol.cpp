#include "protocol.h"
#include <sstream>

namespace TimeGame {

// Simple serialization (in production, use JSON library like nlohmann/json)
std::string serializeMessage(const Message& msg) {
    std::ostringstream oss;
    oss << static_cast<int>(msg.type) << "|"
        << msg.timestamp << "|"
        << msg.payload;
    return oss.str();
}

Message deserializeMessage(const std::string& data) {
    Message msg;
    std::istringstream iss(data);
    std::string token;
    
    // Parse type
    std::getline(iss, token, '|');
    msg.type = static_cast<MessageType>(std::stoi(token));
    
    // Parse timestamp
    std::getline(iss, token, '|');
    msg.timestamp = std::stoll(token);
    
    // Parse payload (rest of string)
    std::getline(iss, msg.payload);
    
    return msg;
}

std::string serializeGameState(const GameState& state) {
    std::ostringstream oss;
    oss << state.game_id << "|"
        << static_cast<int>(state.mode) << "|"
        << static_cast<int>(state.status) << "|"
        << state.player_a.id << "|"
        << state.player_a.remaining_time_ms << "|"
        << (state.player_a.is_active ? "1" : "0") << "|"
        << state.player_a.score << "|"
        << state.player_b.id << "|"
        << state.player_b.remaining_time_ms << "|"
        << (state.player_b.is_active ? "1" : "0") << "|"
        << state.player_b.score << "|"
        << state.turn_start_ts << "|"
        << state.round_start_ts << "|"
        << state.current_question;
    return oss.str();
}

GameState deserializeGameState(const std::string& data) {
    GameState state;
    std::istringstream iss(data);
    std::string token;
    
    std::getline(iss, state.game_id, '|');
    
    std::getline(iss, token, '|');
    state.mode = static_cast<GameMode>(std::stoi(token));
    
    std::getline(iss, token, '|');
    state.status = static_cast<GameStatus>(std::stoi(token));
    
    std::getline(iss, state.player_a.id, '|');
    std::getline(iss, token, '|');
    state.player_a.remaining_time_ms = std::stoll(token);
    std::getline(iss, token, '|');
    state.player_a.is_active = (token == "1");
    std::getline(iss, token, '|');
    state.player_a.score = std::stoi(token);
    
    std::getline(iss, state.player_b.id, '|');
    std::getline(iss, token, '|');
    state.player_b.remaining_time_ms = std::stoll(token);
    std::getline(iss, token, '|');
    state.player_b.is_active = (token == "1");
    std::getline(iss, token, '|');
    state.player_b.score = std::stoi(token);
    
    std::getline(iss, token, '|');
    state.turn_start_ts = std::stoll(token);
    std::getline(iss, token, '|');
    state.round_start_ts = std::stoll(token);
    
    std::getline(iss, state.current_question);
    
    return state;
}

} // namespace TimeGame
