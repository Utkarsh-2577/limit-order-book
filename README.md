# Limit Order Book (C++20)

A modular, price-time priority (FIFO) limit order book and matching engine written in modern C++20. Supports institutional order types (`LIMIT`, `IOC`, `FOK`, `ICEBERG`), priority-preserving order modifications, `O(1)` arbitrary cancellations, overflow-safe trade accounting, and real-time microstructure analytics.

## Architecture

```text
limit-order-book/
├── include/
│   ├── types.hpp            # Fixed-point helpers, deterministic RNG, CHECK invariants
│   ├── book_side.hpp        # Single-sided price-time book, iceberg replenishment, sweep simulation
│   ├── ledger.hpp           # Trade tape, __int128 notional accumulator, sliding-window VWAP
│   └── matching_engine.hpp  # Crossing engine for LIMIT, IOC, FOK, ICEBERG, MODIFY, and CANCEL
├── src/
│   └── main.cpp             # CLI stream processor
├── tests/
│   └── fuzz_test.cpp        # Randomized invariant fuzzer (FOK atomicity, spread, microprice)
└── bench/
    └── benchmark.cpp        # Single-threaded throughput and latency benchmark