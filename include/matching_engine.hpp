#pragma once

#include "book_side.hpp"
#include "ledger.hpp"
#include <algorithm>

namespace M3{
    class Engine{
        private:
            M1::BookSide bids{true};
            M1::BookSide asks{false};
            M2::Ledger ledger;

            void submit_order(bool is_buy, i64 id, i64 price, i64 qty, bool rest_remainder, i64 peak_size = 0, i64 ts = 0){
                CHECK(qty > 0 && price > 0 && peak_size >= 0, "Invalid order parameters");
                M1::BookSide& own_side = is_buy ? bids : asks;
                M1::BookSide& opp_side = is_buy ? asks : bids;

                auto crosses = [&](){
                    return is_buy ? (opp_side.best_price() <= price) : (opp_side.best_price() >= price);
                };

                while(qty > 0 && !opp_side.empty() && crosses()){
                    M1::Order& best_opp = opp_side.front_order();
                    i64 exec_price = best_opp.price;
                    i64 traded = std::min(qty, best_opp.qty);
                    i64 buy_id = is_buy ? id : best_opp.order_id;
                    i64 sell_id = is_buy ? best_opp.order_id : id;
                    ledger.record_fill(ts, buy_id, sell_id, exec_price, traded);
                    qty -= traded;
                    opp_side.fill_front_order(traded);
                }

                if(rest_remainder && qty > 0){
                    own_side.add_order(id, price, qty, peak_size);
                }
            }

        public:
            explicit Engine(i64 window_size = 0) : ledger(window_size){}

            void reset(){
                bids.reset();
                asks.reset();
                ledger.reset();
            }

            void limit_order(bool is_buy, i64 id, i64 price, i64 qty, i64 ts = 0){
                submit_order(is_buy, id, price, qty, true, 0, ts);
            }

            void ioc_order(bool is_buy, i64 id, i64 price, i64 qty, i64 ts = 0){
                submit_order(is_buy, id, price, qty, false, 0, ts);
            }

            bool fok_order(bool is_buy, i64 id, i64 price, i64 qty, i64 ts = 0){
                CHECK(qty > 0 && price > 0, "Invalid FOK parameters");
                M1::BookSide& opp_side = is_buy ? asks : bids;
                if(opp_side.available_liquidity(price) < qty) return false;
                submit_order(is_buy, id, price, qty, false, 0, ts);
                return true;
            }

            void iceberg_order(bool is_buy, i64 id, i64 price, i64 total_qty, i64 peak_size, i64 ts = 0){
                CHECK(peak_size > 0, "Iceberg peak_size must be positive");
                submit_order(is_buy, id, price, total_qty, true, peak_size, ts);
            }

            bool modify(i64 id, i64 new_price, i64 new_qty, i64 ts = 0){
                CHECK(new_price > 0 && new_qty > 0, "Invalid modify parameters");
                if(auto ord = bids.get_order(id)){
                    if(ord->price == new_price && bids.reduce_order_qty(id, new_qty)) return true;
                    i64 peak = ord->peak_size;
                    bids.cancel_order(id);
                    submit_order(true, id, new_price, new_qty, true, peak, ts);
                    return true;
                }
                if(auto ord = asks.get_order(id)){
                    if(ord->price == new_price && asks.reduce_order_qty(id, new_qty)) return true;
                    i64 peak = ord->peak_size;
                    asks.cancel_order(id);
                    submit_order(false, id, new_price, new_qty, true, peak, ts);
                    return true;
                }
                return false;
            }

            bool cancel(i64 id){
                return bids.cancel_order(id) || asks.cancel_order(id);
            }

            i64 best_bid() const{
                return bids.empty() ? -1 : bids.best_price();
            }

            i64 best_ask() const{
                return asks.empty() ? -1 : asks.best_price();
            }

            ld mid_price() const{
                if(bids.empty() || asks.empty()) return -1.0L;
                return (static_cast<ld>(best_bid())+static_cast<ld>(best_ask()))/2.0L;
            }

            ld micro_price() const{
                if(bids.empty() || asks.empty()) return -1.0L;
                ld bb = static_cast<ld>(best_bid());
                ld ba = static_cast<ld>(best_ask());
                ld qb = static_cast<ld>(bids.best_quantity());
                ld qa = static_cast<ld>(asks.best_quantity());
                return (bb*qa+ba*qb)/(qb+qa);
            }

            ld rolling_vwap(i64 now){
                return ledger.rolling_vwap(now);
            }

            M1::SweepResult market_impact(bool is_buy, i64 target_qty) const{
                return is_buy ? asks.simulate_sweep(target_qty) : bids.simulate_sweep(target_qty);
            }

            const M2::Ledger& get_ledger() const{
                return ledger;
            }
    };
}