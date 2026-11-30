#include "effects.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace effects {
namespace {
void validate(const Definition& effect) {
    if (effect.id.empty() || effect.id.size() > 48 || effect.id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") != std::string::npos)
        throw std::invalid_argument("Effect ID must use 1-48 lowercase letters, digits or underscores.");
    if (static_cast<unsigned>(effect.stat) >= 4)
        throw std::invalid_argument("Invalid target stat.");
    if (effect.policy != Policy::Refresh && effect.policy != Policy::Stack && effect.policy != Policy::Replace)
        throw std::invalid_argument("Invalid stacking policy.");
    if (!std::isfinite(effect.flat) || std::abs(effect.flat) > 1000000 ||
        !std::isfinite(effect.percent) || effect.percent < -1 || effect.percent > 10 ||
        !std::isfinite(effect.duration) || effect.duration < .001 || effect.duration > 3600 ||
        effect.max_stacks == 0 || effect.max_stacks > 100 ||
        (effect.policy != Policy::Stack && effect.max_stacks != 1))
        throw std::invalid_argument("Invalid modifier, duration or stack cap.");
}
bool same(const Definition& a, const Definition& b) {
    return a.stat == b.stat && a.flat == b.flat && a.percent == b.percent && a.duration == b.duration && a.policy == b.policy && a.max_stacks == b.max_stacks;
}
} // namespace

ApplyResult Stack::apply(const Definition& effect) {
    validate(effect);
    auto found = active_.find(effect.id);
    if (found == active_.end()) {
        if (active_.size() >= 256) throw std::length_error("At most 256 active effect IDs are supported.");
        active_.emplace(effect.id, Active{effect, 1, effect.duration});
        return ApplyResult::Added;
    }
    if (effect.policy == Policy::Replace) {
        found->second = Active{effect, 1, effect.duration};
        return ApplyResult::Replaced;
    }
    if (!same(found->second.definition, effect))
        throw std::invalid_argument("An active effect ID cannot change meaning without Replace policy.");
    auto& active = found->second;
    active.remaining = effect.duration;
    if (effect.policy == Policy::Stack && active.stacks < effect.max_stacks) {
        ++active.stacks;
        return ApplyResult::Stacked;
    }
    return ApplyResult::Refreshed;
}

std::vector<std::string> Stack::advance(double seconds) {
    if (!std::isfinite(seconds) || seconds < 0 || seconds > 3600)
        throw std::invalid_argument("Advance time must be finite and within [0,3600].");
    std::vector<std::string> expired;
    for (auto iterator = active_.begin(); iterator != active_.end();) {
        iterator->second.remaining = std::max(0.0, iterator->second.remaining - seconds);
        if (iterator->second.remaining <= 1e-9) {
            expired.push_back(iterator->first);
            iterator = active_.erase(iterator);
        } else {
            ++iterator;
        }
    }
    return expired;
}

bool Stack::remove(const std::string& id) {
    return active_.erase(id) != 0;
}

Stats Stack::evaluate(const Stats& base) const {
    Stats flat{}, percent{}, result{};
    for (const double value : base) {
        if (!std::isfinite(value) || value < 0 || value > 1000000)
            throw std::invalid_argument("Base stats must be finite and within [0,1000000].");
    }
    for (const auto& entry : active_) {
        const auto& active = entry.second;
        const auto index = static_cast<unsigned>(active.definition.stat);
        flat[index] += active.definition.flat * active.stacks;
        percent[index] += active.definition.percent * active.stacks;
    }
    for (unsigned index = 0; index < result.size(); ++index)
        result[index] = std::max(0.0, (base[index] + flat[index]) * std::max(0.0, 1 + percent[index]));
    return result;
}

std::vector<Active> Stack::snapshot() const {
    std::vector<Active> result;
    for (const auto& entry : active_) result.push_back(entry.second);
    return result;
}
} // namespace effects
