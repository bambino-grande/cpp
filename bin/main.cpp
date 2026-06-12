#include "lib/game.h"  
#include <iostream>
#include <string>
#include <sstream>

int main() {
    Game game;

    while (true) {
        std::string line;
        std::getline(std::cin, line);
        if (line.empty()) 
            continue;

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "ping") {
            std::cout << "pong\n";
        }
        else if (cmd == "exit") {
            std::cout << "ok\n";
            break;
        }
        else if (cmd == "create") {
            std::string mode;
            iss >> mode;
            if (mode == "master" || mode == "slave") {
                std::cout << game.createGame(mode) << "\n";
            } 
            else {
                std::cout << "failed\n";
            }
        }
        else if (cmd == "start") {
            std::cout << game.start() << "\n";
        }
        else if (cmd == "stop") {
            std::cout << game.stop() << "\n";
        }
        else if (cmd == "set") {
            std::string param;
            iss >> param;
            if (param == "width") {
                uint64_t w;
                iss >> w;
                std::cout << (iss ? game.setWidth(w) : "failed") << "\n";
            }
            else if (param == "height") {
                uint64_t h;
                iss >> h;
                std::cout << (iss ? game.setHeight(h) : "failed") << "\n";
            }
            else if (param == "count") {
                uint64_t s, c;
                iss >> s >> c;
                if (s >=1 && s <=4 && iss) {
                    std::cout << game.setCount(static_cast<uint8_t>(s), c) << "\n";
                } 
                else {
                    std::cout << "failed\n";
                }
            }
            else if (param == "strategy") {
                std::string strat;
                iss >> strat;
                if (strat == "ordered" || strat == "custom") {
                    std::cout << game.setStrategy(strat) << "\n";
                } 
                else {
                    std::cout << "failed\n";
                }
            }
            else if (param == "result") {
                std::string res;
                iss >> res;
                if (res == "miss" || res == "hit" || res == "kill") {
                    std::cout << game.setResult(res) << "\n";
                } 
                else {
                    std::cout << "failed\n";
                }
            }
            else {
                std::cout << "failed\n";
            }
        }
        else if (cmd == "get") {
            std::string param;
            iss >> param;

            if (param == "width") {
                std::cout << game.getWidth() << "\n";
            }
            else if (param == "height") {
                std::cout << game.getHeight() << "\n";
            }
            else if (param == "count") {
                uint64_t s;
                iss >> s;
                if (s >=1 && s <=4 && iss) {
                    std::cout << game.getCount(static_cast<uint8_t>(s)) << "\n";
                } 
                else {
                    std::cout << "0\n";
                }
            }
            else {
                std::cout << "failed\n";
            }
        }
        else if (cmd == "shot") {
            uint64_t x, y;
            if (iss >> x >> y) {
                std::cout << game.shot(x, y) << "\n";
            }
            else if (!(iss >> x)) {
                auto shot = game.shotQuery();
                std::cout << shot << "\n";
            }
            else {
                std::cout << "failed\n";
            }
        }
        else if (cmd == "finished") {
            std::cout << game.finished() << "\n";
        }
        else if (cmd == "win") {
            std::cout << game.win() << "\n";
        }
        else if (cmd == "lose") {
            std::cout << game.lose() << "\n";
        }
        else if (cmd == "dump") {
            std::string path;
            iss >> path;
            std::cout << (path.empty() ? "failed\n" : game.dump(path)) << "\n";
        }
        else if (cmd == "load") {
            std::string path;
            iss >> path;
            std::cout << (path.empty() ? "failed\n" : game.load(path)) << "\n";
        }
        else {
            std::cout << "failed\n";
        }
    }

    return 0;
}