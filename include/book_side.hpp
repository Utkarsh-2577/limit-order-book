#pragma once

#include "types.hpp"
#include <algorithm>
#include <iterator>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>

namespace M1{
    struct Order{
        i64 order_id;
        i64 price;
        i64 qty;
        i64 hidden_qty = 0;
        i64 peak_size = 0;
    };

    struct Level{
        std::list<Order> lvl;
        i64 total_qty = 0;
        i64 hidden_qty = 0;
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

            void add_order(i64 id, i64 price, i64 total_qty, i64 peak_size = 0){
                CHECK(total_qty > 0 && price > 0 && peak_size >= 0, "Invalid order params");
                CHECK(!index.count(id), "Duplicate Order ID");
                i64 vis = (peak_size > 0) ? std::min(total_qty, peak_size) : total_qty;
                i64 hid = total_qty-vis;
                i64 key = to_key(price);
                Level& q = levels[key];
                q.lvl.push_back({id, price, vis, hid, peak_size});
                q.total_qty += vis;
                q.hidden_qty += hid;
                index[id] = {key, std::prev(q.lvl.end())};
            }

            bool cancel_order(i64 id){
                auto it = index.find(id);
                if(it == index.end()) return false;
                Loc location = it->second;
                auto lvl_it = levels.find(location.key);
                CHECK(lvl_it != levels.end(), "Index out of sync with levels");
                lvl_it->second.total_qty -= location.it->qty;
                lvl_it->second.hidden_qty -= location.it->hidden_qty;
                CHECK(lvl_it->second.total_qty >= 0 && lvl_it->second.hidden_qty >= 0, "Negative level qty");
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
                Level& lvl = lvl_it->second;
                CHECK(traded <= front_ord.qty, "Traded quantity exceeds front_order.qty");
                front_ord.qty -= traded;
                lvl.total_qty -= traded;
                CHECK(lvl.total_qty >= 0, "Negative level total_qty");
                if(front_ord.qty == 0){
                    if(front_ord.hidden_qty > 0){
                        i64 replenish = std::min(front_ord.hidden_qty, front_ord.peak_size);
                        front_ord.qty = replenish;
                        front_ord.hidden_qty -= replenish;
                        lvl.total_qty += replenish;
                        lvl.hidden_qty -= replenish;
                        CHECK(lvl.hidden_qty >= 0, "Negative level hidden_qty");
                        if(lvl.lvl.size() > 1){
                            lvl.lvl.splice(lvl.lvl.end(), lvl.lvl, lvl.lvl.begin());
                        }
                    }
                    else{
                        i64 id = front_ord.order_id;
                        index.erase(id);
                        lvl.lvl.pop_front();
                        if(lvl.lvl.empty()) levels.erase(lvl_it);
                    }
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

            std::optional<Order> get_order(i64 id) const{
                auto it = index.find(id);
                if(it == index.end()) return std::nullopt;
                return *(it->second.it);
            }

            bool reduce_order_qty(i64 id, i64 new_qty){
                auto it = index.find(id);
                if(it == index.end()) return false;
                Order& ord = *(it->second.it);
                i64 total_rem = ord.qty+ord.hidden_qty;
                if(!(new_qty > 0 && new_qty <= total_rem)) return false;

                i64 old_vis = ord.qty;
                i64 old_hid = ord.hidden_qty;
                i64 new_vis = std::min(old_vis, new_qty);
                i64 new_hid = new_qty-new_vis;

                ord.qty = new_vis;
                ord.hidden_qty = new_hid;
                Level& lvl = levels[it->second.key];
                lvl.total_qty -= (old_vis-new_vis);
                lvl.hidden_qty -= (old_hid-new_hid);
                CHECK(lvl.total_qty >= 0 && lvl.hidden_qty >= 0, "Negative level qty");
                return true;
            }

            i64 available_liquidity(i64 limit_price) const{
                i64 limit_key = to_key(limit_price);
                i64 total = 0;
                for(const auto& [key, lvl] : levels){
                    if(key > limit_key) break;
                    total += lvl.total_qty+lvl.hidden_qty;
                }
                return total;
            }
    };
}