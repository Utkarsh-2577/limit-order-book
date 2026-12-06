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

        public:
            explicit Engine(i64 window_size) : ledger(window_size){}

            void reset(){
                bids.reset();
                asks.reset();
                ledger.reset();
            }

            void buy(i64 id, i64 price, i64 qty, i64 ts){
                CHECK(qty > 0 && price > 0, "Quantity and Price must be positive");
                while(qty > 0 && !asks.empty() && asks.best_price() <= price){
                    M1::Order& best_ask = asks.front_order();
                    i64 exec_price = best_ask.price;
                    i64 traded = std::min(qty, best_ask.qty);
                    ledger.record_fill(ts, id, best_ask.order_id, exec_price, traded);
                    qty -= traded;
                    asks.fill_front_order(traded);
                }
                if(qty > 0){
                    bids.add_order(id, price, qty);
                }
            }

            void sell(i64 id, i64 price, i64 qty, i64 ts){
                CHECK(qty > 0 && price > 0, "Quantity and Price must be positive");
                while(qty > 0 && !bids.empty() && bids.best_price() >= price){
                    M1::Order& best_bid = bids.front_order();
                    i64 exec_price = best_bid.price;
                    i64 traded = std::min(qty, best_bid.qty);
                    ledger.record_fill(ts, best_bid.order_id, id, exec_price, traded);
                    qty -= traded;
                    bids.fill_front_order(traded);
                }
                if(qty > 0){
                    asks.add_order(id, price, qty);
                }
            }

            M1::SweepResult market_impact(bool is_buy, i64 target_qty) const{
                return is_buy ? asks.simulate_sweep(target_qty) : bids.simulate_sweep(target_qty);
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

            const M2::Ledger& get_ledger() const{
                return ledger;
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
    };
}