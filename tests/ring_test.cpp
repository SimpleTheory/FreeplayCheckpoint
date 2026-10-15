#include "../HistoryRing.h"
#include <cassert>
struct Item { int number = 0; double time = 0; };
int main() {
    HistoryRing<Item> r;
    r.setCapacity(3);
    for (int i = 0; i < 6; ++i) r.push_back(Item{i, i * .008333333});
    assert(r.size() == 3 && r.front().number == 3 && r.back().number == 5);
    assert(r.at(1).number == 4);
    r.truncate(2);
    r.push_back(Item{8, 1});
    assert(r.back().number == 8 && r.front().number == 3);
    r.setCapacity(2);
    assert(r.size() == 2 && r.front().number == 4 && r.back().number == 8);
    r.pop_front();
    assert(r.size() == 1 && r.front().number == 8);
    r.clear();
    assert(r.empty());
    return 0;
}
