#pragma once

#include "turn_based_game.h"
#include "realtime_game.h"
#include <map>
#include <memory>
#include <mutex>
#include <string>

namespace TimeGame {

class GameManager {
public:
    GameManager();
    
    // Game creation
    std::string createTurnBasedGame(const std::string& player_id, int64_t initial_time_ms);
    std::string createRealtimeGame(const std::string& player_id, int64_t round_duration_ms, int num_rounds);
    
    // Game joining
    bool joinGame(const std::string& game_id, const std::string& player_id);
    
    // Game operations
    bool makeMove(const std::string& game_id, const std::string& player_id, const std::string& move);
    bool submitAnswer(const std::string& game_id, const std::string& player_id, const std::string& answer);
    
    // State queries
    GameState getGameState(const std::string& game_id);
    bool gameExists(const std::string& game_id) const;
    
    // Cleanup
    void checkTimeouts();
    void removeFinishedGames();
    
private:
    std::string generateGameId();
    
    mutable std::mutex mutex_;
    std::map<std::string, std::shared_ptr<TurnBasedGame>> turn_based_games_;
    std::map<std::string, std::shared_ptr<RealtimeGame>> realtime_games_;
    int next_game_id_;
};

} // namespace TimeGame
