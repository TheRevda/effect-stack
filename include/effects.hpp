#pragma once
#include <array>
#include <map>
#include <string>
#include <vector>

namespace effects {
enum class Stat : unsigned { Damage, Speed, Armor, MaxHealth };
enum class Policy { Refresh, Stack, Replace };
enum class ApplyResult { Added, Refreshed, Stacked, Replaced };
using Stats = std::array<double, 4>;

struct Definition {
    std::string id;
    Stat stat;
    double flat;
    double percent;
    double duration;
    Policy policy;
    unsigned max_stacks = 1;
};
struct Active {
    Definition definition;
    unsigned stacks;
    double remaining;
};

// One owner per stack. The caller owns the simulation clock.
class Stack {
public:
    ApplyResult apply(const Definition& effect);
    std::vector<std::string> advance(double seconds);
    bool remove(const std::string& id);
    void clear() { active_.clear(); }
    Stats evaluate(const Stats& base) const;
    std::vector<Active> snapshot() const;
    std::size_t size() const { return active_.size(); }
private:
    std::map<std::string, Active> active_;
};
} // namespace effects
