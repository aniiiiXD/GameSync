#pragma once

#include "../common/protocol.h"
#include "../common/time_utils.h"
#include <memory>
#include <mutex>

namespace TimeGame {

class TurnBasedGame {
public:
    TurnBasedGame(const std::string& game_id, 
                  const std::string& player_a_id,
                  int64_t initial_time_ms);
    
    // Core game operations
    bool addPlayerB(const std::string& player_b_id);
    bool makeMove(const std::string& player_id, const std::string& move_data);
    bool isTimedOut() const;
    std::string getWinner() const;
    
    // State queries
    GameState getState() const;
    int64_t getRemainingTime(const std::string& player_id) const;
    
    // Game lifecycle
    void start();
    void forfeit(const std::string& player_id);
    
private:
    void switchTurn();
    void deductTime();
    bool isPlayerTurn(const std::string& player_id) const;
    
    mutable std::mutex mutex_;
    std::string game_id_;
    std::string player_a_id_;
    std::string player_b_id_;
    std::string active_player_id_;
    
    int64_t player_a_time_ms_;
    int64_t player_b_time_ms_;
    int64_t turn_start_ts_;
    
    GameStatus status_;
    std::string winner_;
};

} // namespace TimeGame
