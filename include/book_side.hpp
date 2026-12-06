#pragma once

#include "types.hpp"
#include <algorithm>
#include <iterator>
#include <list>
#include <map>
#include <unordered_map>

namespace M1{
    struct Order{
        i64 order_id;
        i64 price;
        i64 qty;
    };

    struct Level{
        std::list<Order> lvl;
        i64 total_qty = 0;
    };

    struct SweepResult{
        i64 filled_qty = 0;
        ld vwap = -1.0L;
        i64 worst_price = -1;
    };

    class BookSide{
        private:
            struct Loc{
                i64 key;
                std::list<Order>::iterator it;
            };

            bool is_bid;
            std::map<i64, Level> levels;
            std::unordered_map<i64, Loc> index;

            i64 to_key(i64 price) const{
                return is_bid ? -price : price;
            }

            i64 from_key(i64 key) const{
                return is_bid ? -key : key;
            }

        public:
            explicit BookSide(bool bid_side) : is_bid(bid_side){}

            void reset(){
                levels.clear();
                index.clear();
            }

            void add_order(i64 id, i64 price, i64 qty){
                CHECK(qty > 0 && price > 0, "Invalid Price or Quantity");
                CHECK(!index.count(id), "Duplicate Order ID");
                i64 key = to_key(price);
                Level& q = levels[key];
                q.lvl.push_back({id, price, qty});
                q.total_qty += qty;
                index[id] = {key, std::prev(q.lvl.end())};
            }

            bool cancel_order(i64 id){
                auto it = index.find(id);
                if(it == index.end()) return false;
                Loc location = it->second;
                auto lvl_it = levels.find(location.key);
                CHECK(lvl_it != levels.end(), "Index out of sync with levels");
                lvl_it->second.total_qty -= location.it->qty;
                CHECK(lvl_it->second.total_qty >= 0, "Negative level total_qty");
                lvl_it->second.lvl.erase(location.it);
                if(lvl_it->second.lvl.empty()) levels.erase(lvl_it);
                index.erase(it);
                return true;
            }

            bool empty() const{
                return levels.empty();
            }

            size_t active_orders() const{
                return index.size();
            }

            i64 best_price() const{
                CHECK(!empty(), "Queried best_price on empty BookSide");
                return from_key(levels.begin()->first);
            }

            i64 best_quantity() const{
                CHECK(!empty(), "Queried best_quantity on empty BookSide");
                return levels.begin()->second.total_qty;
            }

            Order& front_order(){
                CHECK(!empty(), "Accessed front_order on empty BookSide");
                return levels.begin()->second.lvl.front();
            }

            void fill_front_order(i64 traded){
                CHECK(!empty() && traded > 0, "Invalid fill_front_order call");
                auto lvl_it = levels.begin();
                Order& front_ord = lvl_it->second.lvl.front();
                CHECK(traded <= front_ord.qty, "Traded quantity exceeds front_order.qty");
                front_ord.qty -= traded;
                lvl_it->second.total_qty -= traded;
                CHECK(lvl_it->second.total_qty >= 0, "Negative level total_qty");
                if(front_ord.qty == 0){
                    i64 id = front_ord.order_id;
                    index.erase(id);
                    lvl_it->second.lvl.pop_front();
                    if(lvl_it->second.lvl.empty()) levels.erase(lvl_it);
                }
            }

            SweepResult simulate_sweep(i64 target_qty) const{
                CHECK(target_qty > 0, "Sweep target_qty must be positive");
                i64 rem = target_qty;
                i64 filled = 0;
                i64 worst = -1;
                __int128 cost = 0;

                for(const auto& [key, lvls] : levels){
                    if(rem == 0) break;
                    i64 price = from_key(key);
                    i64 take = std::min(rem, lvls.total_qty);
                    if(take > 0){
                        filled += take;
                        rem -= take;
                        cost += static_cast<__int128>(price)*take;
                        worst = price;
                    }
                }

                if(filled == 0) return {0, -1.0L, -1};
                return {filled, static_cast<ld>(cost)/filled, worst};
            }
    };
}