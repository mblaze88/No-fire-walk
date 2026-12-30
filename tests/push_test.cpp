#include "../src/Push.h"
#include <cassert>
#include <cstdio>
int main()
{
    std::vector<Fire> f{ { 0, 0, 0, 50 }, { 80, 0, 0, 50 } };
    float x = 10, y = 0;
    assert(PushOut({ f[0] }, x, y, 0) && std::abs(x - 50) < .01f && y == 0);
    x = 0; y = 0; assert(PushOut({ f[0] }, x, y, 0) && std::abs(x - 50) < .01f);
    x = 10; assert(!PushOut(f, x, y, 500) && x == 10);       // upper floor
    x = 60; y = 0; assert(!PushOut({ f[0] }, x, y, 0));      // outside
    x = 40; y = 1; PushOut(f, x, y, 0);                      // between two fires
    for (auto& c : f) std::printf("dist %.2f\n", std::hypot(x - c.x, y - c.y));
    std::puts("ok");
}
