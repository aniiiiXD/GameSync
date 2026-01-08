#include "turn_based_game.h"
#include <iostream>

namespace TimeGame {

TurnBasedGame::TurnBasedGame(const std::string& game_id,
                             const std::string& player_a_id,
                             int64_t initial_time_ms)
    : game_id_(game_id)
    , player_a_id_(player_a_id)
    , active_player_id_(player_a_id)
    , player_a_time_ms_(initial_time_ms)
    , player_b_time_ms_(initial_time_ms)
    , turn_start_ts_(0)
    , status_(GameStatus::WAITING)
{}

bool TurnBasedGame::addPlayerB(const std::string& player_b_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (status_ != GameStatus::WAITING) {
        return false;
    }
    
    player_b_id_ = player_b_id;
    return true;
}

void TurnBasedGame::start() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (status_ != GameStatus::WAITING || player_b_id_.empty()) {
        return;
    }
    
    status_ = GameStatus::IN_PROGRESS;
    turn_start_ts_ = getCurrentTimeMs();
    
    std::cout << "[TurnBased] Game " << game_id_ << " started" << std::endl;
}

bool TurnBasedGame::makeMove(const std::string& player_id, const std::string& move_data) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (status_ != GameStatus::IN_PROGRESS) {
        return false;
    }
    
    if (!isPlayerTurn(player_id)) {
        return false;
    }
    
    // Deduct time from current player
    deductTime();
    
    // Check for timeout
    if (isTimedOut()) {
        status_ = GameStatus::FINISHED;
        winner_ = (player_id == player_a_id_) ? player_b_id_ : player_a_id_;
        std::cout << "[TurnBased] Game " << game_id_ << " - Timeout! Winner: " << winner_ << std::endl;
        return false;
    }
    
    std::cout << "[TurnBased] Game " << game_id_ << " - Move by " << player_id << std::endl;
    
    // Switch turn
    switchTurn();
    
    return true;
}

void TurnBasedGame::deductTime() {
    int64_t now = getCurrentTimeMs();
    int64_t elapsed = now - turn_start_ts_;
    
    if (active_player_id_ == player_a_id_) {
        player_a_time_ms_ -= elapsed;
    } else {
        player_b_time_ms_ -= elapsed;
    }
}

void TurnBasedGame::switchTurn() {
    active_player_id_ = (active_player_id_ == player_a_id_) ? player_b_id_ : player_a_id_;
    turn_start_ts_ = getCurrentTimeMs();
}

bool TurnBasedGame::isPlayerTurn(const std::string& player_id) const {
    return active_player_id_ == player_id;
}

bool TurnBasedGame::isTimedOut() const {
    if (active_player_id_ == player_a_id_) {
        return player_a_time_ms_ <= 0;
    } else {
        return player_b_time_ms_ <= 0;
    }
}

int64_t TurnBasedGame::getRemainingTime(const std::string& player_id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (player_id == player_a_id_) {
        if (active_player_id_ == player_a_id_ && status_ == GameStatus::IN_PROGRESS) {
            return calculateRemainingTime(player_a_time_ms_, turn_start_ts_, getCurrentTimeMs());
        }
        return player_a_time_ms_;
    } else {
        if (active_player_id_ == player_b_id_ && status_ == GameStatus::IN_PROGRESS) {
            return calculateRemainingTime(player_b_time_ms_, turn_start_ts_, getCurrentTimeMs());
        }
        return player_b_time_ms_;
    }
}

GameState TurnBasedGame::getState() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    GameState state;
    state.game_id = game_id_;
    state.mode = GameMode::TURN_BASED;
    state.status = status_;
    
    state.player_a.id = player_a_id_;
    state.player_a.remaining_time_ms = getRemainingTime(player_a_id_);
    state.player_a.is_active = (active_player_id_ == player_a_id_);
    state.player_a.score = 0;
    
    state.player_b.id = player_b_id_;
    state.player_b.remaining_time_ms = getRemainingTime(player_b_id_);
    state.player_b.is_active = (active_player_id_ == player_b_id_);
    state.player_b.score = 0;
    
    state.turn_start_ts = turn_start_ts_;
    state.round_start_ts = 0;
    
    return state;
}

std::string TurnBasedGame::getWinner() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return winner_;
}

void TurnBasedGame::forfeit(const std::string& player_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (status_ != GameStatus::IN_PROGRESS) {
        return;
    }
    
    status_ = GameStatus::FINISHED;
    winner_ = (player_id == player_a_id_) ? player_b_id_ : player_a_id_;
    
    std::cout << "[TurnBased] Game " << game_id_ << " - Forfeit by " << player_id << std::endl;
}

} // namespace TimeGame
