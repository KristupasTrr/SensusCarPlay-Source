#pragma once
// Wired recovery policy, independent of sockets and the IHU. Keep retrying at the ceiling.
// Tick arithmetic is wrap-safe and the backoff counter saturates.
namespace reconnect {
struct Wired {
    enum : unsigned { Settle=3000, Stable=30000, Rediscover=10000, BackoffSteps=5, Ceiling=30000 };
    bool started=false, wasLive=false, wasBusy=false, absent=false;
    unsigned liveAt=0, absentAt=0, quietAt=0, lastAsk=0, delay=0, tries=0;

    void observe(unsigned now,bool live,bool joined,bool discovered) {
        const bool busy=live || joined;
        if(live) {
            if(!wasLive) liveAt=now;
            started=true;
            if(now-liveAt>=Stable) { tries=0; delay=0; }
        }
        if(busy || wasBusy) quietAt=now;
        if(started && !busy) {
            if(absent && now-absentAt>=Rediscover) {
                tries=0; delay=0; quietAt=now;
            }
            if(!discovered && !absent) { absent=true; absentAt=now; }
            if(discovered) absent=false;
        } else absent=false;
        wasLive=live; wasBusy=busy;
    }

    bool mayAsk(unsigned now,bool ready,bool joined,bool live,bool stopping) const {
        return started && ready && !joined && !live && !stopping &&
            now-quietAt>=Settle && (!tries || now-lastAsk>=delay);
    }

    void attempted(unsigned now,bool accepted) {
        if(tries<BackoffSteps) ++tries;
        lastAsk=now;
        unsigned next=Settle<<(tries-1);
        if(next>Ceiling) next=Ceiling;
        // An HTTP acknowledgement is not a completed session. Give the phone time to join.
        if(accepted && next<8000) next=8000;
        if(next>delay) delay=next;
    }
};
}
