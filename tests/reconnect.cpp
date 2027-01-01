#include "../src/reconnect.h"
#include <cassert>
#include <cstdio>
using reconnect::Wired;

int main() {
    Wired r;
    auto can=[&](unsigned t) { return r.mayAsk(t,true,false,false,false); };
    r.observe(0,false,false,true);
    assert(!can(10000));                         // First connection uses the existing policy.
    r.observe(10000,true,true,true);
    assert(!r.mayAsk(20000,true,true,true,false));
    r.observe(11000,false,false,true);
    assert(!can(13999));
    assert(can(14000));
    assert(!r.mayAsk(14000,true,false,false,true)); // Manual Stop wins.
    assert(!r.mayAsk(14000,false,false,false,false));
    r.attempted(14000,true);
    assert(r.tries==1 && r.delay==8000);
    assert(!can(21999) && can(22000));
    r.observe(22000,false,true,true);            // Incomplete transport.
    assert(!r.mayAsk(34000,true,true,false,false));
    r.observe(23000,false,false,true);
    assert(r.tries==1 && !can(25999) && can(26000));
    r.attempted(26000,false);
    assert(r.delay==8000);                        // A refusal does not shorten an accepted wait.

    unsigned t=26000;
    while(r.tries<Wired::BackoffSteps) {
        t+=r.delay;
        assert(can(t));
        r.attempted(t,false);
        assert(r.delay<=Wired::Ceiling);
    }
    // Keep asking indefinitely at the capped delay; saturation avoids overflow.
    assert(r.delay==Wired::Ceiling);
    for(unsigned i=0;i<10000;i++) {
        assert(!can(t+Wired::Ceiling-1) && can(t+Wired::Ceiling));
        t+=Wired::Ceiling;
        r.attempted(t,true);
        assert(r.tries==Wired::BackoffSteps && r.delay==Wired::Ceiling);
    }
    assert(!r.mayAsk(t+Wired::Ceiling,true,false,false,true)); // Stop even at the ceiling.
    r.observe(t+1000,true,true,true);            // Short-lived RECORD does not reset the backoff.
    r.observe(t+2000,false,false,true);
    assert(r.tries==Wired::BackoffSteps && !can(t+6000) && can(t+Wired::Ceiling));
    r.observe(t+7000,false,false,false);
    r.observe(t+9000,false,false,true);           // Brief DNS disappearance does not reset.
    assert(r.tries==Wired::BackoffSteps);
    r.observe(t+10000,false,false,false);
    r.observe(t+20000,false,false,true);          // Sustained disappearance permits a new round.
    assert(r.tries==0 && !can(t+22999) && can(t+23000));
    r.attempted(t+23000,false);
    r.observe(t+24000,true,true,true);
    r.observe(t+53999,true,true,true);
    assert(r.tries==1);
    r.observe(t+54000,true,true,true);
    assert(r.tries==0);
    r.observe(t+55000,false,false,true);
    assert(can(t+58000));

    Wired wrap;
    wrap.observe(0xfffff000u,true,true,true);
    wrap.observe(0xffffff00u,false,false,true);
    assert(!wrap.mayAsk(0x00000000u,true,false,false,false));
    assert(wrap.mayAsk(0xffffff00u+Wired::Settle,true,false,false,false));
    std::puts("wired reconnect policy: passed");
}
