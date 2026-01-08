#include "server.h"
#include <iostream>
#include <csignal>
#include <memory>

std::unique_ptr<TimeGame::Server> g_server;

void signalHandler(int signal) {
    std::cout << "\n[Main] Received signal " << signal << std::endl;
    if (g_server) {
        g_server->stop();
    }
    exit(0);
}

int main(int argc, char* argv[]) {
    // Parse port from command line
    int port = 8080;
    if (argc > 1) {
        port = std::atoi(argv[1]);
    }
    
    // Setup signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    // Create and start server
    g_server = std::make_unique<TimeGame::Server>(port);
    g_server->start();
    
    return 0;
}
