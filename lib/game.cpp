#include "game.h"

Game::Game() : player() {}

std::string Game::createGame(std::string mode) {
    if (mode == "slave") {
        player.setRole(PlayerRole::Master);
        player.setStrategy("custom"); 
        return "ok";
    }
    else if (mode == "master") {
        player.setRole(PlayerRole::Slave);
        player.setFieldSize(10, 10);
        player.setShipCount(1, 4); 
        player.setShipCount(2, 3); 
        player.setShipCount(3, 2); 
        player.setShipCount(4, 1); 
        if (player.startGame())
            return "ok";
        else 
            return "failed";
    }
    else 
        return "failed";
}

std::string Game::start() {
    return player.startGame() ? "ok" : "failed";
}

std::string Game::stop() {
    return player.stopGame() ? "ok" : "failed";
}

std::string Game::setWidth(uint64_t w) {
    bool res = player.setFieldSize(w, player.getHeight());
    return res ? "ok" : "failed";
}

std::string Game::getWidth() {
    return std::to_string(player.getWidth());
}

std::string Game::setHeight(uint64_t h) {
    bool res = player.setFieldSize(player.getWidth(), h);
    return res ? "ok" : "failed";
}

std::string Game::getHeight() {
    return std::to_string(player.getHeight());
}

std::string Game::setCount(uint8_t sizeType, uint64_t count) {
    if (sizeType < 1 || sizeType > 4)
        return "failed";
    bool res = player.setShipCount(sizeType, count);
    return res ? "ok" : "failed";
}

std::string Game::getCount(uint8_t sizeType) {
    if (sizeType < 1 || sizeType > 4)
        return "0";
    return std::to_string(player.getShipCount(sizeType));
}

std::string Game::setStrategy(std::string strat) {
    bool res = player.setStrategy(strat);
    return res ? "ok" : "failed";
}

std::string Game::shot(uint64_t x, uint64_t y) {
    return player.shotAt(x, y);
}

std::string Game::shotQuery() {
    auto shot = player.getNextShot();
    return std::to_string(shot.first) + " " + std::to_string(shot.second);
}

std::string Game::setResult(std::string res) {
    player.processShotResult(res, player.getLastShotX(), player.getLastShotY());
    return "ok";
}

std::string Game::finished() {
    if (!player.isGameStarted()) {
        return "yes";
    }
    return "no";
}

std::string Game::win() {
    if (!player.isGameStarted() && !player.hasShips()) {
        return "yes";
    }
    return "no";
}

std::string Game::lose() {
    if (!player.isGameStarted() && player.hasShips()) {
        return "yes";
    }
    return "no";
}

std::string Game::dump(std::string path) {
    bool res = player.dumpToFile(path);
    return res ? "ok" : "failed";
}

std::string Game::load(std::string path) {
    bool res = player.loadFromFile(path);
    return res ? "ok" : "failed";
}

std::string Game::ping() {
    return "pong";
}

std::string Game::exitGame() {
    return "ok";
}
