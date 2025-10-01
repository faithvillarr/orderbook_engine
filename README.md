# Order Book Engine (C++20) with Python API

Low-latency matching engine maintaining a live order book (bids/asks) and processing thousands of orders per second. Built in C++20 with a lock-free SPSC ring buffer and a Python ctypes API for simulation and stress testing.

## Features
- Single-threaded matching engine for determinism and minimal latency
- Lock-free SPSC inbound queue
- Price-time priority with FIFO per price level
- Metrics: average and p99 latency, throughput (orders/s), live orders, memory bytes
- Benchmark executable and Python CSV stress runner

## Build

```bash
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . --parallel
```

Artifacts:
- `src/liborderbook_core.dylib` (macOS) library exposing C ABI
- `src/ob_benchmark` benchmark executable

## Run Benchmark
```bash
./src/ob_benchmark
```
Outputs orders processed, trades matched, latency stats, throughput, and memory usage.

## Python API
```bash
python3 -m pip install -r requirements.txt  # none strictly required; stdlib ctypes used
python3 python/api.py  # uses built library from build/src
```
Optional: provide CSV orders via `ORDERS_CSV=path/to/orders.csv` with columns: `id,side,price,qty`.

## Design Notes
- Queue is single-producer/single-consumer; engine thread consumes via `run_once()`/`drain()` for tight control.
- Matching is price-time FIFO; map of price levels to deques; index supports cancellations.
- Metrics collected via atomic counters with a small reservoir for rough p99.

## Why it works
This mirrors exchange connectivity and OMS: ingestion queue, deterministic matching loop, and explicit metrics. It’s simple yet realistic for simulations and performance exploration.


