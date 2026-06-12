#include <vector>
#include <cstdint>

struct Ship {
    uint8_t hits;          
    uint8_t size;             
    char orientation;         
    uint64_t x;               
    uint64_t y;               
    std::vector<bool> hitMask;

    Ship(uint8_t sz, char orient, uint64_t X, uint64_t Y)
        : hits(0), size(sz), orientation(orient), x(X), y(Y), hitMask(sz, false) {}
};
