#pragma once

#include "types.hpp"
#include <algorithm>
#include <deque>
#include <string>
#include <vector>

namespace M2{
    struct Fill{
        i64 ts;
        i64 buy_id;
        i64 sell_id;
        i64 price;
        i64 qty;
    };

    class Ledger{
        private:
            std::vector<Fill> fills;
            i64 total_volume = 0;
            __int128 total_notional = 0;
            std::deque<Fill> window;
            i64 win_volume = 0;
            __int128 win_notional = 0;
            i64 window_size;

            void evict_expired(i64 now){
                while(!window.empty() && window.front().ts < now-window_size){
                    const Fill& front = window.front();
                    win_notional -= static_cast<__int128>(front.price)*front.qty;
                    win_volume -= front.qty;
                    window.pop_front();
                }
                CHECK(win_volume >= 0 && win_notional >= 0, "Negative window totals");
            }

        public:
            explicit Ledger(i64 win) : window_size(win){
                CHECK(win >= 0, "Window size must be non-negative");
            }

            void record_fill(i64 ts, i64 buy_id, i64 sell_id, i64 price, i64 qty){
                CHECK(price > 0 && qty > 0, "Invalid fill price or qty");
                fills.push_back({ts, buy_id, sell_id, price, qty});
                total_volume += qty;
                total_notional += static_cast<__int128>(price)*qty;
                window.push_back({ts, buy_id, sell_id, price, qty});
                win_notional += static_cast<__int128>(price)*qty;
                win_volume += qty;
                evict_expired(ts);
            }

            ld rolling_vwap(i64 now){
                evict_expired(now);
                if(win_volume == 0) return -1.0L;
                return static_cast<ld>(win_notional)/win_volume;
            }

            i64 fill_count() const{
                return static_cast<i64>(fills.size());
            }

            i64 volume() const{
                return total_volume;
            }

            std::string notional_str() const{
                __int128 x = total_notional;
                if(x == 0) return "0";
                std::string s;
                while(x > 0){
                    s.push_back(static_cast<char>('0'+(x%10)));
                    x /= 10;
                }
                std::reverse(s.begin(), s.end());
                return s;
            }

            const std::vector<Fill>& all_fills() const{
                return fills;
            }

            void reset(){
                fills.clear();
                total_volume = 0;
                total_notional = 0;
                window.clear();
                win_volume = 0;
                win_notional = 0;
            }
    };
}