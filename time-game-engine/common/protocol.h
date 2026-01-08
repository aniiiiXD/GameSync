#pragma once

#include <string>
#include <cstdint>

namespace TimeGame {

// Game modes
enum class GameMode {
    TURN_BASED,  // Chess-style: one player at a time
    REAL_TIME    // Math duel: both players race simultaneously
};

// Message types
enum class MessageType {
    // Client -> Server
    CREATE_GAME,
    JOIN_GAME,
    MAKE_MOVE,
    SUBMIT_ANSWER,  // For real-time mode
    PING,
    
    // Server -> Client
    GAME_CREATED,
    GAME_JOINED,
    GAME_STATE,
    GAME_OVER,
    TIME_SYNC,
    ERROR_MSG
};

// Game status
enum class GameStatus {
    WAITING,
    IN_PROGRESS,
    FINISHED
};

// Message structures (simplified - in practice use JSON or protobuf)
struct Message {
    MessageType type;
    std::string payload;
    int64_t timestamp;
};

struct PlayerState {
    std::string id;
    int64_t remaining_time_ms;
    bool is_active;  // For turn-based
    int score;       // For real-time
};

struct GameState {
    std::string game_id;
    GameMode mode;
    GameStatus status;
    PlayerState player_a;
    PlayerState player_b;
    int64_t turn_start_ts;  // For turn-based
    int64_t round_start_ts; // For real-time
    std::string current_question;  // For real-time
};

// Protocol helpers
std::string serializeMessage(const Message& msg);
Message deserializeMessage(const std::string& data);
std::string serializeGameState(const GameState& state);
GameState deserializeGameState(const std::string& data);

} // namespace TimeGame
