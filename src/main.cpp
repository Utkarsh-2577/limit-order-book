#include "../include/matching_engine.hpp"
#include <iomanip>
#include <iostream>
#include <string>

using namespace std;

void solve(){
    int q;
    i64 w;
    if(!(cin >> q >> w)) return;

    M3::Engine engine(w);
    cout << fixed << setprecision(4);

    while(q--){
        string op;
        cin >> op;
        if(op == "BUY"){
            i64 id, price, qty, ts;
            cin >> id >> price >> qty >> ts;
            engine.buy(id, price, qty, ts);
        }
        else if(op == "SELL"){
            i64 id, price, qty, ts;
            cin >> id >> price >> qty >> ts;
            engine.sell(id, price, qty, ts);
        }
        else if(op == "CANCEL"){
            i64 id, ts;
            cin >> id >> ts;
            engine.cancel(id);
        }
        else if(op == "QUOTE"){
            i64 ts;
            cin >> ts;
            cout << engine.micro_price() << " " << engine.rolling_vwap(ts) << "\n";
        }
        else if(op == "IMPACT"){
            string side;
            i64 target_qty, ts;
            cin >> side >> target_qty >> ts;
            auto res = engine.market_impact(side == "BUY", target_qty);
            cout << res.filled_qty << " " << res.vwap << " " << res.worst_price << "\n";
        }
    }
}

int main(){
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);
    solve();
    return 0;
}