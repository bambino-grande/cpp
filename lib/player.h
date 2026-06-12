#include "ship.h"
#include <cstdint>
#include <vector>
#include <map>
#include <string>

enum class PlayerRole { 
    Master, 
    Slave 
};
enum class StrategyType { 
    Ordered, 
    Custom 
};

class Player {
public:
    Player();

    void setRole(PlayerRole r);

    bool setFieldSize(uint64_t w, uint64_t h);
    uint64_t getWidth();
    uint64_t getHeight();

    bool setShipCount(uint8_t shipSize, uint64_t count);
    uint64_t getShipCount(uint8_t shipSize);

    bool canStartGame();
    bool startGame();
    bool stopGame();
    bool isGameStarted();
    std::string shotAt(uint64_t x, uint64_t y);
    bool dumpToFile(std::string path);
    bool loadFromFile(std::string path);
    bool setStrategy(std::string strat);
    std::pair<uint64_t, uint64_t> getNextShot();
    uint64_t getLastShotX();
    uint64_t getLastShotY();
    bool hasShips();
    void processShotResult(std::string res, uint64_t x, uint64_t y);

private:
    PlayerRole role;
    uint64_t width = 0;
    uint64_t height = 0;
    bool gameStarted = false;
    StrategyType strategy;
    uint64_t currentX = 0;
    uint64_t currentY = 0;
    bool targeting = false;
    int64_t lastShotX = -1;
    int64_t lastShotY = -1;
    bool orientationDetermined = false;
    char shipOrientation = 'h';
    int64_t initialHitX = -1;
    int64_t initialHitY = -1;
    int directionIndex = 0;
    bool searchingOrientation = false;

    std::vector<Ship> ships;
    uint64_t shipCounts[4] {0};
    std::vector<std::vector<bool>> shotsFired;

    bool arrangeShips();
    bool canPlaceShip(uint64_t size, char orientation, uint64_t x, uint64_t y);
    void placeShip(uint64_t size, char orientation, uint64_t x, uint64_t y);
    void resetTargeting();
    void switchDirection();

    int isHit(const Ship &ship, uint64_t X, uint64_t Y);
    std::vector<std::pair<uint64_t, uint64_t>> getShipCells(const Ship &ship);
};