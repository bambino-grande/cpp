#include "player.h"
#include <fstream>
#include <algorithm>
#include <random>
#include <iostream>
#include <ctime>

Player::Player() 
    : role(PlayerRole::Slave), strategy(StrategyType::Custom) {}

void Player::setRole(PlayerRole r) {
    role = r;
}

bool Player::setFieldSize(uint64_t w, uint64_t h) {
    if (gameStarted)
        return false;
    width = w;
    height = h;
    shotsFired.clear();
    shotsFired.reserve(height);
    for (int i = 0; i < height; ++i) {
        shotsFired.emplace_back(width, false);
    }
    return true;
}

uint64_t Player::getWidth() {
    return width;
}

uint64_t Player::getHeight() {
    return height;
}

bool Player::setShipCount(uint8_t shipSize, uint64_t count) {
    if (gameStarted || shipSize < 1 || shipSize > 4 || count == 0)
        return false;
    shipCounts[shipSize-1] = count;
    return true;
}

uint64_t Player::getShipCount(uint8_t shipSize) {
    return shipCounts[shipSize - 1]; 
}


bool Player::canStartGame() {
    if (width == 0 || height == 0)
        return false;
    uint64_t totalShips = 0;
    for (int i = 0; i < 4; ++i)
        totalShips += shipCounts[i];
    if(totalShips > 0)
        return true;
    return false;
}

bool Player::startGame() {
    if (canStartGame() && !gameStarted) {
        if (arrangeShips()) {
            gameStarted = true;
            return true;
        }
    }
    return false;
}

bool Player::stopGame() {
    if (gameStarted) {
        gameStarted = false;
        ships.clear();
        resetTargeting();
        return true;
    }
    return false;
}

bool Player::isGameStarted() {
    return gameStarted;
}

std::string Player::shotAt(uint64_t x, uint64_t y) {
    if (!gameStarted)
        return "failed";
    if (x >= width || y >= height)
        return "miss";

    for (auto it = ships.begin(); it != ships.end(); ++it) {
        uint64_t hitIndex = isHit(*it, x, y);
        if (hitIndex != -1) {
            if (it->hitMask[hitIndex])
                return "hit";
            it->hitMask[hitIndex] = true;
            it->hits++;
            if (it->hits == it->size) {
                uint8_t shipSize = it->size;
                ships.erase(it);
                shipCounts[shipSize - 1]--;
                return "kill";
            }
            return "hit";
        }
    }
    return "miss";
}

bool Player::dumpToFile(std::string path) {
    std::ofstream fileOut(path);
    if (!fileOut.is_open())
        return false;
    fileOut << width << " " << height << "\n";
    for (const auto &ship : ships) {
        fileOut << static_cast<int>(ship.size) << " " << ship.orientation << " " << ship.x << " " << ship.y << "\n";
    }
    return true;
}

bool Player::loadFromFile(std::string path) {
    if (gameStarted)
        return false;
    std::ifstream fileIn(path);
    if (!fileIn.is_open())
        return false;
    uint64_t w, h;
    fileIn >> w >> h;
    if (fileIn.fail() || w == 0 || h == 0)
        return false;
    if (!setFieldSize(w, h))
        return false;
    ships.clear();
    for(int i = 0; i < 4; ++i)
        shipCounts[i] = 0;
    char orient;
    uint8_t sz;
    uint64_t X, Y;
    while (fileIn >> sz) {
        fileIn >> orient >> X >> Y;
        if (fileIn.fail())
            return false;
        if (!canPlaceShip(sz, orient, X, Y))
            return false;
        Ship s(sz, orient, X, Y);
        ships.push_back(s);
        shipCounts[sz - 1]++;
    }
    gameStarted = true;
    return true;
}

bool Player::setStrategy(std::string strat) {
    if (strat == "ordered") {
        strategy = StrategyType::Ordered;
        currentX = 0;
        currentY = 0;
        resetTargeting();
        return true;
    }
    else if (strat == "custom") {
        strategy = StrategyType::Custom;
        resetTargeting();
        return true;
    }
    return false;
}

std::pair<uint64_t, uint64_t> Player::getNextShot() {
    if (!gameStarted)
        return {0, 0};

    if (strategy == StrategyType::Ordered) {
        uint64_t x = currentX;
        uint64_t y = currentY;
        lastShotX = x;
        lastShotY = y;

        currentX++;
        if (currentX >= width) {
            currentX = 0;
            currentY++;
        }

        if (currentY >= height)
            return {0, 0};

        shotsFired[y][x] = true;
        return {x, y};
    }
    else if (strategy == StrategyType::Custom) {
        if (targeting) {
            if (orientationDetermined) {
                int xMas[4] = {0, 1, 0, -1};
                int yMas[4] = {-1, 0, 1, 0};
                
                int64_t tempX = (lastShotX) + xMas[directionIndex];
                int64_t tempY = (lastShotY) + yMas[directionIndex];

                if (tempX < 0 || tempX >= static_cast<int64_t>(width) || tempY < 0 || tempY >= static_cast<int64_t>(height)) {
                    switchDirection();
                    return getNextShot();
                }

                if (shotsFired[tempY][tempX]) {
                    switchDirection();
                    return getNextShot();
                }

                shotsFired[tempY][tempX] = true;
                lastShotX = tempX;
                lastShotY = tempY;
                return {tempX, tempY};
            }
            else if (searchingOrientation) {
                int xMas[4] = {0, 1, 0, -1};
                int yMas[4] = {-1, 0, 1, 0};

                while (directionIndex < 4) {
                    int64_t tempX = initialHitX + xMas[directionIndex];
                    int64_t tempY = initialHitY + yMas[directionIndex];

                    if (tempX < 0 || tempX >= static_cast<int64_t>(width) || tempY < 0 || tempY >= static_cast<int64_t>(height)) {
                        directionIndex++;
                        continue;
                    }
                    if (shotsFired[tempY][tempX]) {
                        directionIndex++;
                        continue;
                    }

                    shotsFired[tempY][tempX] = true;
                    lastShotX = tempX;
                    lastShotY = tempY;
                    return {tempX, tempY};
                }
                resetTargeting();
            }
        }

        bool allFired = true;
        for (const auto& row : shotsFired) {
            for (bool fired : row) {
                if (!fired) {
                    allFired = false;
                    break;
                }
            }
            if (allFired == false)
                break;
        }
        if (allFired)
            return {0, 0};

        static std::mt19937 rng(std::random_device{}());
        std::uniform_int_distribution<int64_t> xDist(0, width - 1);
        std::uniform_int_distribution<int64_t> yDist(0, height - 1);
        uint64_t X, Y;
        X = xDist(rng);
        Y = yDist(rng);
        while (shotsFired[Y][X]){
            X = xDist(rng);
            Y = yDist(rng);
        }

        shotsFired[Y][X] = true;
        lastShotX = X;
        lastShotY = Y;
        return {X, Y};
    }

    return {0, 0};
}

uint64_t Player::getLastShotX() {
    return static_cast<uint64_t>(lastShotX);
}

uint64_t Player::getLastShotY() {
    return static_cast<uint64_t>(lastShotY);
}

bool Player::hasShips() {
    uint64_t totalShips = 0;
    for (int i = 0; i < 4; ++i)
        totalShips += shipCounts[i];
    return totalShips > 0;
}

void Player::processShotResult(std::string res, uint64_t x, uint64_t y) {
    if (strategy == StrategyType::Ordered) {
        return;
    }
    else if (strategy == StrategyType::Custom) {
        if (res == "kill") {
            resetTargeting();
        }
        else if (res == "miss") {
            if (targeting) {
                if (!orientationDetermined) {
                    directionIndex++;
                    if (directionIndex >= 4) {
                        resetTargeting();
                    }
                }
                else {
                    lastShotX = initialHitX;
                    lastShotY = initialHitY;
                    switchDirection();
                }
            }
        }
        else if (res == "hit") {
            if (!targeting) {
                targeting = true;
                initialHitX = static_cast<int64_t>(x);
                initialHitY = static_cast<int64_t>(y);
                orientationDetermined = false;
                searchingOrientation = true;
                directionIndex = 0;
            }
            else {
                if (searchingOrientation) {
                    if (x > initialHitX) {
                        shipOrientation = 'h';
                        orientationDetermined = true;
                        searchingOrientation = false;
                        directionIndex = 1;
                    }
                    else if (x < initialHitX) {
                        shipOrientation = 'h';
                        orientationDetermined = true;
                        searchingOrientation = false;
                        directionIndex = 3;
                    }
                    else if (y > initialHitY) {
                        shipOrientation = 'v';
                        orientationDetermined = true;
                        searchingOrientation = false;
                        directionIndex = 2;
                    }
                    else if (y < initialHitY) {
                        shipOrientation = 'v';
                        orientationDetermined = true;
                        searchingOrientation = false;
                        directionIndex = 0;
                    }
                }
            }
        }
    }
}

int Player::isHit(const Ship &ship, uint64_t X, uint64_t Y) {
    if (ship.orientation == 'h') {
        if (Y == ship.y && X >= ship.x && X < ship.x + ship.size)
            return static_cast<int>(X - ship.x);
    }
    else if (ship.orientation == 'v') {
        if (X == ship.x && Y >= ship.y - ship.size + 1 && Y <= ship.y)
            return static_cast<int>(ship.y - Y);
    }
    return -1;
}

std::vector<std::pair<uint64_t, uint64_t>> Player::getShipCells(const Ship &ship) {
    std::vector<std::pair<uint64_t, uint64_t>> cells;
    for (uint64_t i = 0; i < ship.size; i++) {
        if (ship.orientation == 'h') {
            cells.emplace_back(ship.x + i, ship.y);
        }
        else {
            cells.emplace_back(ship.x, ship.y - i);
        }
    }
    return cells;
}

bool Player::canPlaceShip(uint64_t size, char orientation, uint64_t x, uint64_t y) {
    if (size == 0)
        return false;

    if (orientation == 'h') {
        if (x + size > width)
            return false;
    }
    else {
        if (y < size - 1)
            return false;
    }

    std::vector<std::pair<uint64_t, uint64_t>> newShipCells;
    for (uint64_t i = 0; i < size; i++) {
        if (orientation == 'h') {
            newShipCells.emplace_back(x + i, y);
        } else {
            newShipCells.emplace_back(x, y - i);
        }
    }

    for (const auto &existingShip : ships) {
        auto existingCells = getShipCells(existingShip);
        for (const auto &nc : newShipCells) {
            for (int dx = -1; dx <= 1; dx++) {
                for (int dy = -1; dy <= 1; dy++) {
                    int64_t nx = static_cast<int64_t>(nc.first) + dx;
                    int64_t ny = static_cast<int64_t>(nc.second) + dy;
                    if (nx < 0 || ny < 0 || nx >= static_cast<int64_t>(width) || ny >= static_cast<int64_t>(height))
                        continue;
                    for (const auto &ec : existingCells) {
                        if (static_cast<uint64_t>(nx) == ec.first && static_cast<uint64_t>(ny) == ec.second)
                            return false;
                    }
                }
            }
        }
    }

    return true;
}

void Player::placeShip(uint64_t size, char orientation, uint64_t x, uint64_t y) {
    ships.emplace_back(size, orientation, x, y);
}

bool Player::arrangeShips() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<uint64_t> xDist(0, width - 1);
    std::uniform_int_distribution<uint64_t> yDist(0, height - 1);
    for (int s = 3; s >= 0; --s) {
        uint64_t count = shipCounts[s];
        uint64_t shipSize = s + 1;     
        for (uint64_t i = 0; i < count; ++i) {
            bool placed = false;
            for (int attempts = 0; attempts < 100000 && !placed; ++attempts) {
                int zeroOne = std::rand() % 2;
                char orientation = zeroOne ? 'h' : 'v';
                uint64_t X = xDist(rng);
                uint64_t Y = yDist(rng);
                if (canPlaceShip(shipSize, orientation, X, Y)) {
                    placeShip(shipSize, orientation, X, Y);
                    placed = true;
                }
            }
            if (!placed) {
                return false;
            }
        }
    }

    return true;
}

void Player::resetTargeting() {
    targeting = false;
    orientationDetermined = false;
    searchingOrientation = false;
    initialHitX = -1;
    initialHitY = -1;
    lastShotX = -1;
    lastShotY = -1;
    directionIndex = 0;
    shipOrientation = 'h';
}

void Player::switchDirection() {
    if (shipOrientation == 'h') {
        if (directionIndex == 1)
            directionIndex = 3;
        else if (directionIndex == 3)
            directionIndex = 1;
    }
    else if (shipOrientation == 'v') {
        if (directionIndex == 0)
            directionIndex = 2;
        else if (directionIndex == 2)
            directionIndex = 0;
    }
}