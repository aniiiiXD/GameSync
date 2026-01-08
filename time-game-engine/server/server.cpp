#include "server.h"
#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

namespace TimeGame {

Server::Server(int port)
    : port_(port)
    , server_socket_(-1)
    , running_(false)
    , game_manager_(std::make_shared<GameManager>())
{}

Server::~Server() {
    stop();
}

void Server::start() {
    // Create socket
    server_socket_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket_ < 0) {
        std::cerr << "[Server] Failed to create socket" << std::endl;
        return;
    }
    
    // Set socket options
    int opt = 1;
    setsockopt(server_socket_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    // Bind socket
    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port_);
    
    if (bind(server_socket_, (struct sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "[Server] Failed to bind socket" << std::endl;
        close(server_socket_);
        return;
    }
    
    // Listen
    if (listen(server_socket_, 10) < 0) {
        std::cerr << "[Server] Failed to listen on socket" << std::endl;
        close(server_socket_);
        return;
    }
    
    running_ = true;
    
    std::cout << "========================================" << std::endl;
    std::cout << "   Time-Based Game Server Started" << std::endl;
    std::cout << "   Port: " << port_ << std::endl;
    std::cout << "   Modes: Turn-Based & Real-Time" << std::endl;
    std::cout << "========================================" << std::endl;
    
    // Start timeout checker thread
    timeout_thread_ = std::make_unique<std::thread>(&Server::timeoutChecker, this);
    
    // Start accepting connections
    acceptConnections();
}

void Server::acceptConnections() {
    while (running_) {
        sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        int client_socket = accept(server_socket_, (struct sockaddr*)&client_addr, &client_len);
        
        if (client_socket < 0) {
            if (running_) {
                std::cerr << "[Server] Failed to accept connection" << std::endl;
            }
            continue;
        }
        
        std::cout << "[Server] New client connected" << std::endl;
        
        auto handler = std::make_unique<ConnectionHandler>(client_socket, game_manager_);
        handler->start();
        connections_.push_back(std::move(handler));
    }
}

void Server::timeoutChecker() {
    while (running_) {
        sleepMs(100);  // Check every 100ms
        game_manager_->checkTimeouts();
        
        // Cleanup finished games every 5 seconds
        static int counter = 0;
        if (++counter >= 50) {  // 50 * 100ms = 5 seconds
            game_manager_->removeFinishedGames();
            counter = 0;
        }
    }
}

void Server::stop() {
    if (!running_) {
        return;
    }
    
    running_ = false;
    
    std::cout << "[Server] Shutting down..." << std::endl;
    
    // Close server socket
    if (server_socket_ >= 0) {
        close(server_socket_);
        server_socket_ = -1;
    }
    
    // Wait for threads
    if (accept_thread_ && accept_thread_->joinable()) {
        accept_thread_->join();
    }
    
    if (timeout_thread_ && timeout_thread_->joinable()) {
        timeout_thread_->join();
    }
    
    // Clear connections
    connections_.clear();
    
    std::cout << "[Server] Shutdown complete" << std::endl;
}

} // namespace TimeGame
