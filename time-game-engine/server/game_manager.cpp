#include "game_manager.h"
#include <iostream>

namespace TimeGame {

GameManager::GameManager() : next_game_id_(1000) {}

std::string GameManager::generateGameId() {
    return "GAME" + std::to_string(next_game_id_++);
}

std::string GameManager::createTurnBasedGame(const std::string& player_id, int64_t initial_time_ms) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::string game_id = generateGameId();
    auto game = std::make_shared<TurnBasedGame>(game_id, player_id, initial_time_ms);
    turn_based_games_[game_id] = game;
    
    std::cout << "[GameManager] Created turn-based game " << game_id << " by " << player_id << std::endl;
    
    return game_id;
}

std::string GameManager::createRealtimeGame(const std::string& player_id,
                                            int64_t round_duration_ms,
                                            int num_rounds) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::string game_id = generateGameId();
    auto game = std::make_shared<RealtimeGame>(game_id, player_id, round_duration_ms, num_rounds);
    realtime_games_[game_id] = game;
    
    std::cout << "[GameManager] Created real-time game " << game_id << " by " << player_id << std::endl;
    
    return game_id;
}

bool GameManager::joinGame(const std::string& game_id, const std::string& player_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Try turn-based first
    auto tb_it = turn_based_games_.find(game_id);
    if (tb_it != turn_based_games_.end()) {
        bool success = tb_it->second->addPlayerB(player_id);
        if (success) {
            tb_it->second->start();
            std::cout << "[GameManager] Player " << player_id << " joined turn-based game " << game_id << std::endl;
        }
        return success;
    }
    
    // Try real-time
    auto rt_it = realtime_games_.find(game_id);
    if (rt_it != realtime_games_.end()) {
        bool success = rt_it->second->addPlayerB(player_id);
        if (success) {
            rt_it->second->start();
            std::cout << "[GameManager] Player " << player_id << " joined real-time game " << game_id << std::endl;
        }
        return success;
    }
    
    return false;
}

bool GameManager::makeMove(const std::string& game_id,
                          const std::string& player_id,
                          const std::string& move) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = turn_based_games_.find(game_id);
    if (it == turn_based_games_.end()) {
        return false;
    }
    
    return it->second->makeMove(player_id, move);
}

bool GameManager::submitAnswer(const std::string& game_id,
                               const std::string& player_id,
                               const std::string& answer) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = realtime_games_.find(game_id);
    if (it == realtime_games_.end()) {
        return false;
    }
    
    return it->second->submitAnswer(player_id, answer);
}

GameState GameManager::getGameState(const std::string& game_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Try turn-based
    auto tb_it = turn_based_games_.find(game_id);
    if (tb_it != turn_based_games_.end()) {
        return tb_it->second->getState();
    }
    
    // Try real-time
    auto rt_it = realtime_games_.find(game_id);
    if (rt_it != realtime_games_.end()) {
        return rt_it->second->getState();
    }
    
    // Return empty state if not found
    return GameState{};
}

bool GameManager::gameExists(const std::string& game_id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    return turn_based_games_.find(game_id) != turn_based_games_.end() ||
           realtime_games_.find(game_id) != realtime_games_.end();
}

void GameManager::checkTimeouts() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Check turn-based timeouts
    for (auto& [id, game] : turn_based_games_) {
        if (game->isTimedOut()) {
            std::cout << "[GameManager] Turn-based game " << id << " timed out" << std::endl;
        }
    }
    
    // Check real-time round timeouts
    for (auto& [id, game] : realtime_games_) {
        if (game->isRoundTimeout()) {
            std::cout << "[GameManager] Real-time game " << id << " round timed out" << std::endl;
            game->nextRound();
        }
    }
}

void GameManager::removeFinishedGames() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Remove finished turn-based games
    for (auto it = turn_based_games_.begin(); it != turn_based_games_.end();) {
        if (it->second->getState().status == GameStatus::FINISHED) {
            std::cout << "[GameManager] Removing finished turn-based game " << it->first << std::endl;
            it = turn_based_games_.erase(it);
        } else {
            ++it;
        }
    }
    
    // Remove finished real-time games
    for (auto it = realtime_games_.begin(); it != realtime_games_.end();) {
        if (it->second->isGameOver()) {
            std::cout << "[GameManager] Removing finished real-time game " << it->first << std::endl;
            it = realtime_games_.erase(it);
        } else {
            ++it;
        }
    }
}

} // namespace TimeGame
