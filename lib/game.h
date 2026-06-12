#include "player.h"

class Game {
public:
    Game();
    std::string createGame(std::string mode);
    std::string start();
    std::string stop();
    std::string setWidth(uint64_t w);
    std::string getWidth();
    std::string setHeight(uint64_t h);
    std::string getHeight();
    std::string setCount(uint8_t sizeType, uint64_t count);
    std::string getCount(uint8_t sizeType);
    std::string setStrategy(std::string strat);
    std::string shot(uint64_t x, uint64_t y);
    std::string shotQuery();
    std::string setResult(std::string res);
    std::string finished();
    std::string win();
    std::string lose();
    std::string dump(std::string path);
    std::string load(std::string path);
    std::string ping();
    std::string exitGame();

private:
    Player player;
};