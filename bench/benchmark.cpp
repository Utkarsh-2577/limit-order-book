#include "../include/matching_engine.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <vector>

using namespace std;

int main(){
    const int OPS = 1000000;
    Core::RNG rng(42);
    M3::Engine engine(100);
    vector<i64> live_ids;
    live_ids.reserve(OPS);
    i64 next_id = 1;
    i64 ts = 0;

    auto t0 = chrono::high_resolution_clock::now();
    for(int i = 0; i < OPS; ++i){
        ts += rng.next_int(0, 2);
        int action = static_cast<int>(rng.next_int(0, 2));
        if(action == 0){
            i64 id = next_id++;
            engine.limit_order(true, id, rng.next_int(95, 105), rng.next_int(1, 50), ts);
            live_ids.push_back(id);
        }
        else if(action == 1){
            i64 id = next_id++;
            engine.limit_order(false, id, rng.next_int(95, 105), rng.next_int(1, 50), ts);
            live_ids.push_back(id);
        }
        else if(!live_ids.empty()){
            size_t idx = static_cast<size_t>(rng.next_int(0, static_cast<i64>(live_ids.size())-1));
            engine.cancel(live_ids[idx]);
        }
    }
    auto t1 = chrono::high_resolution_clock::now();

    double sec = chrono::duration<double>(t1-t0).count();
    double ops_per_sec = OPS/sec;
    double ns_per_op = (sec*1e9)/OPS;

    cout << fixed << setprecision(2);
    cout << "Total Ops: " << OPS << "\n";
    cout << "Elapsed: " << sec << " s\n";
    cout << "Throughput: " << ops_per_sec << " ops/sec\n";
    cout << "Avg Latency: " << ns_per_op << " ns/op\n";
    cout << "Fills Executed: " << engine.get_ledger().fill_count() << "\n";
    return 0;
}