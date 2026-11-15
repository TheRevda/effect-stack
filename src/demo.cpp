#include "effects.hpp"
#include <iomanip>
#include <iostream>

int main() {
    using namespace effects;
    const Stats base{40, 600, 10, 300};
    Stack stack;
    double time = 0;
    const auto row = [&](const char* phase) {
        const auto values = stack.evaluate(base);
        std::cout << phase << ',' << time;
        for (const auto value : values) std::cout << ',' << value;
        std::cout << ',' << stack.size() << '\n';
    };
    std::cout << "phase,time,damage,speed,armor,max_health,active_ids\n" << std::fixed << std::setprecision(3);
    row("base");
    const Definition focus{"battle_focus", Stat::Damage, 5, 0, 5, Policy::Stack, 3};
    stack.apply(focus); stack.apply(focus);
    stack.apply({"haste", Stat::Speed, 0, .2, 2, Policy::Refresh});
    stack.apply({"exposed", Stat::Armor, -4, 0, 3, Policy::Replace});
    row("applied");
    for (unsigned tick = 1; tick <= 5; ++tick) {
        stack.advance(1); time += 1;
        row(tick == 5 ? "expired" : "tick");
    }
}
