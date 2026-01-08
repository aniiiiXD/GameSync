#pragma once

#include "../common/protocol.h"
#include "../common/time_utils.h"
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace TimeGame {

class RealtimeGame {
public:
    RealtimeGame(const std::string& game_id,
                 const std::string& player_a_id,
                 int64_t round_duration_ms,
                 int num_rounds);
    
    // Core game operations
    bool addPlayerB(const std::string& player_b_id);
    bool submitAnswer(const std::string& player_id, const std::string& answer);
    bool isRoundTimeout() const;
    bool isGameOver() const;
    std::string getWinner() const;
    
    // State queries
    GameState getState() const;
    int64_t getRoundTimeRemaining() const;
    
    // Game lifecycle
    void start();
    void nextRound();
    void forfeit(const std::string& player_id);
    
private:
    std::string generateQuestion();
    void checkAnswers();
    
    mutable std::mutex mutex_;
    std::string game_id_;
    std::string player_a_id_;
    std::string player_b_id_;
    
    int player_a_score_;
    int player_b_score_;
    
    int64_t round_duration_ms_;
    int64_t round_start_ts_;
    int current_round_;
    int total_rounds_;
    
    std::string current_question_;
    std::string correct_answer_;
    std::string player_a_answer_;
    std::string player_b_answer_;
    
    GameStatus status_;
    std::string winner_;
};

} // namespace TimeGame
