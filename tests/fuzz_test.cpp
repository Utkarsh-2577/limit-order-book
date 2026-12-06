#include "../include/matching_engine.hpp"
#include <iostream>
#include <vector>

using namespace std;

void run_tests(){
    Core::RNG rng(1337);
    M3::Engine engine(15);
    vector<i64> active_ids;
    i64 next_id = 1;
    i64 ts = 0;

    for(int step = 0; step < 3000; ++step){
        ts += rng.next_int(0, 3);
        int action = static_cast<int>(rng.next_int(0, 3));
        if(action == 0){
            i64 id = next_id++;
            engine.buy(id, rng.next_int(97, 103), rng.next_int(1, 15), ts);
            active_ids.push_back(id);
        }
        else if(action == 1){
            i64 id = next_id++;
            engine.sell(id, rng.next_int(97, 103), rng.next_int(1, 15), ts);
            active_ids.push_back(id);
        }
        else if(action == 2 && !active_ids.empty()){
            size_t idx = static_cast<size_t>(rng.next_int(0, static_cast<i64>(active_ids.size())-1));
            engine.cancel(active_ids[idx]);
        }
        else{
            auto imp = engine.market_impact(rng.next_int(0, 1) == 1, rng.next_int(1, 50));
            if(imp.filled_qty > 0){
                CHECK(imp.vwap > 0.0L && imp.worst_price > 0, "Invalid sweep result");
            }
            ld mp = engine.micro_price();
            if(engine.best_bid() != -1 && engine.best_ask() != -1){
                CHECK(mp >= engine.best_bid() && mp <= engine.best_ask(), "Microprice outside spread");
            }
        }

        i64 bb = engine.best_bid();
        i64 ba = engine.best_ask();
        if(bb != -1 && ba != -1){
            CHECK(bb < ba, "Crossed book invariant violated");
        }
    }
    cerr << "[OK] All local invariant & fuzz tests passed.\n";
}

int main(){
    run_tests();
    return 0;
}