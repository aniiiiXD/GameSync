#!/bin/bash

# Time-Based Game Engine - Build and Run Script
# ==============================================

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}========================================${NC}"
echo -e "${GREEN}  Time-Based Game Engine Builder${NC}"
echo -e "${GREEN}========================================${NC}"
echo ""

# Create build directory
if [ ! -d "build" ]; then
    echo -e "${YELLOW}Creating build directory...${NC}"
    mkdir build
fi

cd build

# Configure with CMake
echo -e "${YELLOW}Configuring with CMake...${NC}"
cmake ..

# Build
echo -e "${YELLOW}Building...${NC}"
make -j$(nproc)

echo ""
echo -e "${GREEN}✓ Build complete!${NC}"
echo ""
echo -e "${GREEN}Executables built:${NC}"
echo -e "  ${YELLOW}server/time-game-server${NC}      - Game server"
echo -e "  ${YELLOW}client-turnbased/turnbased-client${NC} - Turn-based client"
echo -e "  ${YELLOW}client-realtime/realtime-client${NC}   - Real-time client"
echo ""

# Ask user what to run
echo -e "${GREEN}What would you like to do?${NC}"
echo "1) Start server"
echo "2) Start turn-based client"
echo "3) Start real-time client"
echo "4) Demo: Server + 2 turn-based clients"
echo "5) Demo: Server + 2 real-time clients"
echo "6) Exit"
echo ""
read -p "Enter choice [1-6]: " choice

case $choice in
    1)
        echo -e "${GREEN}Starting server on port 8080...${NC}"
        ./server/time-game-server 8080
        ;;
    2)
        echo -e "${GREEN}Starting turn-based client...${NC}"
        ./client-turnbased/turnbased-client 127.0.0.1 8080
        ;;
    3)
        echo -e "${GREEN}Starting real-time client...${NC}"
        ./client-realtime/realtime-client 127.0.0.1 8080
        ;;
    4)
        echo -e "${GREEN}Starting demo: Server + 2 turn-based clients${NC}"
        echo -e "${YELLOW}Server will start in a new terminal${NC}"
        echo -e "${YELLOW}Clients will start in separate terminals${NC}"
        
        # Start server
        gnome-terminal --title="Game Server" -- bash -c "./server/time-game-server 8080; exec bash" 2>/dev/null || \
        xterm -title "Game Server" -e "./server/time-game-server 8080" 2>/dev/null || \
        osascript -e 'tell app "Terminal" to do script "cd '"$PWD"' && ./server/time-game-server 8080"' 2>/dev/null || \
        echo -e "${RED}Could not open new terminal. Please run ./server/time-game-server manually${NC}"
        
        sleep 2
        
        # Start first client
        gnome-terminal --title="Player 1 (Turn-Based)" -- bash -c "./client-turnbased/turnbased-client 127.0.0.1 8080; exec bash" 2>/dev/null || \
        xterm -title "Player 1 (Turn-Based)" -e "./client-turnbased/turnbased-client 127.0.0.1 8080" 2>/dev/null || \
        osascript -e 'tell app "Terminal" to do script "cd '"$PWD"' && ./client-turnbased/turnbased-client 127.0.0.1 8080"' 2>/dev/null || \
        echo -e "${RED}Could not open new terminal. Please run ./client-turnbased/turnbased-client manually${NC}"
        
        sleep 1
        
        # Start second client
        gnome-terminal --title="Player 2 (Turn-Based)" -- bash -c "./client-turnbased/turnbased-client 127.0.0.1 8080; exec bash" 2>/dev/null || \
        xterm -title "Player 2 (Turn-Based)" -e "./client-turnbased/turnbased-client 127.0.0.1 8080" 2>/dev/null || \
        osascript -e 'tell app "Terminal" to do script "cd '"$PWD"' && ./client-turnbased/turnbased-client 127.0.0.1 8080"' 2>/dev/null || \
        echo -e "${RED}Could not open new terminal. Please run ./client-turnbased/turnbased-client manually${NC}"
        
        echo ""
        echo -e "${GREEN}Demo started!${NC}"
        echo -e "${YELLOW}Instructions:${NC}"
        echo "1. In Player 1 terminal: create 180000 (creates 3-minute game)"
        echo "2. Copy the game ID"
        echo "3. In Player 2 terminal: join <game_id>"
        echo "4. Players take turns typing 'move'"
        ;;
    5)
        echo -e "${GREEN}Starting demo: Server + 2 real-time clients${NC}"
        
        # Start server
        gnome-terminal --title="Game Server" -- bash -c "./server/time-game-server 8080; exec bash" 2>/dev/null || \
        xterm -title "Game Server" -e "./server/time-game-server 8080" 2>/dev/null || \
        osascript -e 'tell app "Terminal" to do script "cd '"$PWD"' && ./server/time-game-server 8080"' 2>/dev/null || \
        echo -e "${RED}Could not open new terminal. Please run ./server/time-game-server manually${NC}"
        
        sleep 2
        
        # Start first client
        gnome-terminal --title="Player 1 (Real-Time)" -- bash -c "./client-realtime/realtime-client 127.0.0.1 8080; exec bash" 2>/dev/null || \
        xterm -title "Player 1 (Real-Time)" -e "./client-realtime/realtime-client 127.0.0.1 8080" 2>/dev/null || \
        osascript -e 'tell app "Terminal" to do script "cd '"$PWD"' && ./client-realtime/realtime-client 127.0.0.1 8080"' 2>/dev/null || \
        echo -e "${RED}Could not open new terminal. Please run ./client-realtime/realtime-client manually${NC}"
        
        sleep 1
        
        # Start second client
        gnome-terminal --title="Player 2 (Real-Time)" -- bash -c "./client-realtime/realtime-client 127.0.0.1 8080; exec bash" 2>/dev/null || \
        xterm -title "Player 2 (Real-Time)" -e "./client-realtime/realtime-client 127.0.0.1 8080" 2>/dev/null || \
        osascript -e 'tell app "Terminal" to do script "cd '"$PWD"' && ./client-realtime/realtime-client 127.0.0.1 8080"' 2>/dev/null || \
        echo -e "${RED}Could not open new terminal. Please run ./client-realtime/realtime-client manually${NC}"
        
        echo ""
        echo -e "${GREEN}Demo started!${NC}"
        echo -e "${YELLOW}Instructions:${NC}"
        echo "1. In Player 1 terminal: create 10000 5 (creates game with 10s/round, 5 rounds)"
        echo "2. Copy the game ID"
        echo "3. In Player 2 terminal: join <game_id>"
        echo "4. Both players race to answer math questions!"
        ;;
    6)
        echo -e "${GREEN}Exiting...${NC}"
        exit 0
        ;;
    *)
        echo -e "${RED}Invalid choice${NC}"
        exit 1
        ;;
esac
