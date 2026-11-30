#include "effects.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
bool near(double a, double b) { return std::abs(a-b) < 1e-8; }

int main() {
    try {
        using namespace effects;
        const Stats base{40, 600, 10, 300};
        Stack stack;
        const Definition focus{"focus", Stat::Damage, 5, 0, 5, Policy::Stack, 3};
        require(stack.apply(focus) == ApplyResult::Added, "New effect must be added.");
        require(stack.apply(focus) == ApplyResult::Stacked, "Stack policy should add a stack.");
        stack.apply(focus); stack.apply(focus);
        require(near(stack.evaluate(base)[0],55), "Stack count must be capped.");
        stack.apply({"bonus",Stat::Damage,0,.2,3,Policy::Refresh});
        require(near(stack.evaluate(base)[0],66), "Flat modifiers must be applied before additive percentages.");
        stack.advance(2);
        stack.apply({"bonus",Stat::Damage,0,.2,3,Policy::Refresh});
        require(stack.snapshot()[0].remaining == 3, "Refresh must reset duration.");
        const auto snapshot = stack.snapshot();
        auto copy = snapshot; copy[0].stacks = 99;
        require(stack.snapshot()[0].stacks == 1, "Snapshots must not expose mutable internal storage.");
        const auto expired = stack.advance(3);
        require(expired.size()==2 && expired[0]=="bonus" && expired[1]=="focus", "Expiration must be deterministic and include exact endpoints.");
        require(stack.evaluate(base)==base, "Expired modifiers must not mutate base stats.");
        stack.apply({"slow",Stat::Speed,0,-.5,1,Policy::Replace});
        stack.apply({"slow",Stat::Speed,0,-.2,3,Policy::Replace});
        require(near(stack.evaluate(base)[1],480), "Replace must use the new definition.");
        require(stack.remove("slow") && !stack.remove("slow"), "Remove must report existing effects.");
        stack.apply({"broken",Stat::Armor,-100,0,1,Policy::Refresh});
        require(stack.evaluate(base)[2]==0, "Negative resulting stats must clamp to zero.");
        stack.clear(); stack.apply(focus);
        auto changed=focus; changed.flat=100;
        bool rejected=false;
        try { stack.apply(changed); } catch(const std::invalid_argument&) { rejected=true; }
        require(rejected && near(stack.evaluate(base)[0],45), "Rejected redefinitions must leave state unchanged.");
        changed=focus; changed.duration=std::numeric_limits<double>::infinity();
        rejected=false;
        try { stack.apply(changed); } catch(const std::invalid_argument&) { rejected=true; }
        require(rejected, "Non-finite duration must be rejected.");
        rejected=false;
        try { stack.advance(-1); } catch(const std::invalid_argument&) { rejected=true; }
        require(rejected, "Negative time must be rejected.");
        stack.clear();
        const Definition timed{"timed",Stat::Damage,1,0,1,Policy::Refresh};
        stack.apply(timed);
        for(unsigned i=0;i<10;++i) stack.advance(.1);
        require(stack.size()==0, "Small floating-point steps must expire effects at the intended endpoint.");
        Stack coarse, fine;
        const Definition long_buff{"steady",Stat::Damage,3,.1,3,Policy::Refresh};
        coarse.apply(long_buff); fine.apply(long_buff);
        coarse.advance(1.3);
        for(unsigned i=0;i<13;++i) fine.advance(.1);
        require(near(coarse.snapshot()[0].remaining,fine.snapshot()[0].remaining), "Splitting a time step should preserve remaining duration.");
        require(coarse.evaluate(base)==fine.evaluate(base), "Split ticks must preserve evaluated modifiers.");
        rejected=false;
        try { fine.advance(std::numeric_limits<double>::quiet_NaN()); } catch(const std::invalid_argument&) { rejected=true; }
        require(rejected && fine.size()==1, "Invalid clock input must not mutate effects.");
        Stack capped;
        for(unsigned i=0;i<256;++i) capped.apply({"effect_"+std::to_string(i),Stat::Damage,1,0,1,Policy::Refresh});
        rejected=false;
        try { capped.apply({"one_too_many",Stat::Damage,1,0,1,Policy::Refresh}); } catch(const std::length_error&) { rejected=true; }
        require(rejected && capped.size()==256, "Active-ID capacity must be bounded.");
        std::cout << "PASS: stacking, caps, refresh, replacement, expiration, ordering, snapshots, validation and base-stat preservation\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr << error.what() << '\n'; return 1;
    }
}
