#include "realtime_game.h"
#include <iostream>
#include <random>

namespace TimeGame {

RealtimeGame::RealtimeGame(const std::string& game_id,
                           const std::string& player_a_id,
                           int64_t round_duration_ms,
                           int num_rounds)
    : game_id_(game_id)
    , player_a_id_(player_a_id)
    , player_a_score_(0)
    , player_b_score_(0)
    , round_duration_ms_(round_duration_ms)
    , round_start_ts_(0)
    , current_round_(0)
    , total_rounds_(num_rounds)
    , status_(GameStatus::WAITING)
{}

bool RealtimeGame::addPlayerB(const std::string& player_b_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (status_ != GameStatus::WAITING) {
        return false;
    }
    
    player_b_id_ = player_b_id;
    return true;
}

void RealtimeGame::start() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (status_ != GameStatus::WAITING || player_b_id_.empty()) {
        return;
    }
    
    status_ = GameStatus::IN_PROGRESS;
    current_round_ = 1;
    round_start_ts_ = getCurrentTimeMs();
    
    // Generate first question
    current_question_ = generateQuestion();
    
    std::cout << "[Realtime] Game " << game_id_ << " started" << std::endl;
    std::cout << "[Realtime] Round 1 Question: " << current_question_ << std::endl;
}

std::string RealtimeGame::generateQuestion() {
    // Simple math question generator (for demo)
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1, 20);
    
    int a = dis(gen);
    int b = dis(gen);
    int answer = a + b;
    
    correct_answer_ = std::to_string(answer);
    return std::to_string(a) + " + " + std::to_string(b) + " = ?";
}

bool RealtimeGame::submitAnswer(const std::string& player_id, const std::string& answer) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (status_ != GameStatus::IN_PROGRESS) {
        return false;
    }
    
    if (player_id == player_a_id_) {
        player_a_answer_ = answer;
        std::cout << "[Realtime] Player A answered: " << answer << std::endl;
    } else if (player_id == player_b_id_) {
        player_b_answer_ = answer;
        std::cout << "[Realtime] Player B answered: " << answer << std::endl;
    } else {
        return false;
    }
    
    // Check if both players answered or timeout
    if (!player_a_answer_.empty() && !player_b_answer_.empty()) {
        checkAnswers();
        nextRound();
    }
    
    return true;
}

void RealtimeGame::checkAnswers() {
    // Award points for correct answers
    if (player_a_answer_ == correct_answer_) {
        player_a_score_++;
        std::cout << "[Realtime] Player A correct!" << std::endl;
    }
    if (player_b_answer_ == correct_answer_) {
        player_b_score_++;
        std::cout << "[Realtime] Player B correct!" << std::endl;
    }
    
    std::cout << "[Realtime] Score: A=" << player_a_score_ << " B=" << player_b_score_ << std::endl;
}

void RealtimeGame::nextRound() {
    current_round_++;
    
    if (current_round_ > total_rounds_) {
        // Game over
        status_ = GameStatus::FINISHED;
        
        if (player_a_score_ > player_b_score_) {
            winner_ = player_a_id_;
        } else if (player_b_score_ > player_a_score_) {
            winner_ = player_b_id_;
        } else {
            winner_ = "TIE";
        }
        
        std::cout << "[Realtime] Game " << game_id_ << " finished. Winner: " << winner_ << std::endl;
        return;
    }
    
    // Reset for next round
    player_a_answer_.clear();
    player_b_answer_.clear();
    round_start_ts_ = getCurrentTimeMs();
    current_question_ = generateQuestion();
    
    std::cout << "[Realtime] Round " << current_round_ << " Question: " << current_question_ << std::endl;
}

bool RealtimeGame::isRoundTimeout() const {
    if (status_ != GameStatus::IN_PROGRESS) {
        return false;
    }
    
    int64_t elapsed = getCurrentTimeMs() - round_start_ts_;
    return elapsed >= round_duration_ms_;
}

bool RealtimeGame::isGameOver() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return status_ == GameStatus::FINISHED;
}

int64_t RealtimeGame::getRoundTimeRemaining() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (status_ != GameStatus::IN_PROGRESS) {
        return 0;
    }
    
    return calculateRemainingTime(round_duration_ms_, round_start_ts_, getCurrentTimeMs());
}

GameState RealtimeGame::getState() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    GameState state;
    state.game_id = game_id_;
    state.mode = GameMode::REAL_TIME;
    state.status = status_;
    
    state.player_a.id = player_a_id_;
    state.player_a.remaining_time_ms = getRoundTimeRemaining();
    state.player_a.is_active = true;  // Both active in real-time
    state.player_a.score = player_a_score_;
    
    state.player_b.id = player_b_id_;
    state.player_b.remaining_time_ms = getRoundTimeRemaining();
    state.player_b.is_active = true;
    state.player_b.score = player_b_score_;
    
    state.turn_start_ts = 0;
    state.round_start_ts = round_start_ts_;
    state.current_question = current_question_;
    
    return state;
}

std::string RealtimeGame::getWinner() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return winner_;
}

void RealtimeGame::forfeit(const std::string& player_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (status_ != GameStatus::IN_PROGRESS) {
        return;
    }
    
    status_ = GameStatus::FINISHED;
    winner_ = (player_id == player_a_id_) ? player_b_id_ : player_a_id_;
    
    std::cout << "[Realtime] Game " << game_id_ << " - Forfeit by " << player_id << std::endl;
}

} // namespace TimeGame
