## Benchmark

Measured over `1,000,000` mixed `BUY`, `SELL`, and `CANCEL` operations with prices clustered in `[95, 105]` (11 active tick levels, keeping the price tree L1-cache resident):

* **Throughput:** `9,509,554 ops/sec` (~9.51M ops/sec)
* **Average Latency:** `105.16 ns/op`
* **Executions:** `533,860` matched fills (`0.11s` total wall time)
* **Build Flags:** `g++ -std=c++20 -O3` (single-threaded)