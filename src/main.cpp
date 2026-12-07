#include "../include/matching_engine.hpp"
#include <iostream>
#include <string>

using namespace std;

void solve(){
    int q;
    if(!(cin >> q)) return;

    M3::Engine engine;
    while(q--){
        string op;
        cin >> op;
        if(op == "LIMIT"){
            string side;
            i64 id, price, qty;
            cin >> side >> id >> price >> qty;
            engine.limit_order(side == "BUY", id, price, qty);
        }
        else if(op == "IOC"){
            string side;
            i64 id, price, qty;
            cin >> side >> id >> price >> qty;
            engine.ioc_order(side == "BUY", id, price, qty);
        }
        else if(op == "FOK"){
            string side;
            i64 id, price, qty;
            cin >> side >> id >> price >> qty;
            engine.fok_order(side == "BUY", id, price, qty);
        }
        else if(op == "ICEBERG"){
            string side;
            i64 id, price, total_qty, peak_size;
            cin >> side >> id >> price >> total_qty >> peak_size;
            engine.iceberg_order(side == "BUY", id, price, total_qty, peak_size);
        }
        else if(op == "MODIFY"){
            i64 id, new_price, new_qty;
            cin >> id >> new_price >> new_qty;
            engine.modify(id, new_price, new_qty);
        }
        else if(op == "CANCEL"){
            i64 id;
            cin >> id;
            engine.cancel(id);
        }
    }

    const auto& led = engine.get_ledger();
    cout << led.fill_count() << " " << led.volume() << " " << led.notional_str() << "\n";
    cout << engine.best_bid() << " " << engine.best_ask() << "\n";
}

int main(){
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);
    solve();
    return 0;
}