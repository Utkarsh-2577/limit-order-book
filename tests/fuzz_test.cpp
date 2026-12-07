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

    for(int step = 0; step < 5000; ++step){
        ts += rng.next_int(0, 3);
        int action = static_cast<int>(rng.next_int(0, 5));
        bool is_buy = (rng.next_int(0, 1) == 1);
        i64 price = rng.next_int(97, 103);
        i64 qty = rng.next_int(1, 20);

        if(action == 0){
            i64 id = next_id++;
            engine.limit_order(is_buy, id, price, qty, ts);
            active_ids.push_back(id);
        }
        else if(action == 1){
            i64 id = next_id++;
            engine.ioc_order(is_buy, id, price, qty, ts);
        }
        else if(action == 2){
            i64 id = next_id++;
            i64 prev_vol = engine.get_ledger().volume();
            bool ok = engine.fok_order(is_buy, id, price, qty, ts);
            if(!ok){
                CHECK(engine.get_ledger().volume() == prev_vol, "Failed FOK executed partial volume");
            }
            else{
                CHECK(engine.get_ledger().volume() == prev_vol+qty, "Succeeded FOK did not fill full qty");
            }
        }
        else if(action == 3){
            i64 id = next_id++;
            i64 peak = rng.next_int(1, 6);
            engine.iceberg_order(is_buy, id, price, qty, peak, ts);
            active_ids.push_back(id);
        }
        else if(action == 4 && !active_ids.empty()){
            size_t idx = static_cast<size_t>(rng.next_int(0, static_cast<i64>(active_ids.size())-1));
            engine.modify(active_ids[idx], rng.next_int(97, 103), rng.next_int(1, 20), ts);
        }
        else if(!active_ids.empty()){
            size_t idx = static_cast<size_t>(rng.next_int(0, static_cast<i64>(active_ids.size())-1));
            engine.cancel(active_ids[idx]);
        }

        i64 bb = engine.best_bid();
        i64 ba = engine.best_ask();
        if(bb != -1 && ba != -1){
            CHECK(bb < ba, "Crossed book invariant violated");
            ld mp = engine.micro_price();
            CHECK(mp >= bb && mp <= ba, "Micro-price outside spread");
        }
    }
    cerr << "[OK] All local invariant & fuzz tests passed.\n";
}

int main(){
    run_tests();
    return 0;
}