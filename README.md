# Real-Time Crypto Arbitrage Scanner

A low-latency arbitrage detection system that connects to 4 cryptocurrency exchange WebSocket feeds simultaneously, detects cross-exchange price discrepancies in sub-millisecond time, and streams results to a live React dashboard.

![Dashboard Demo](docs/demo.png)

## Architecture

```
┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐
│ Binance  │  │   OKX    │  │ Coinbase │  │  Kraken  │
│    WS    │  │    WS    │  │    WS    │  │    WS    │
└────┬─────┘  └────┬─────┘  └────┬─────┘  └────┬─────┘
     │              │              │              │
     v              v              v              v
┌───────────────────────────────────────────────────────┐
│              C++ Feed Handler (Boost.Beast)            │
│         Lock-Free SPSC Ring Buffer per Exchange        │
├───────────────────────────────────────────────────────┤
│              Arbitrage Detection Engine                 │
│    Cross-exchange comparison · Fee-adjusted profit     │
│         Latency tracking · Spread monitoring           │
├───────────────────────────────────────────────────────┤
│                 Redis Pub/Sub                          │
│   prices:* · arbitrage:alerts · spreads:* · latency:* │
├───────────────────────────────────────────────────────┤
│           Python FastAPI WebSocket Bridge               │
├───────────────────────────────────────────────────────┤
│               React Dashboard (Vite)                   │
│  Price Table · Spread Chart · Latency Monitor          │
│  Signal Feed · Profit Calculator                       │
└───────────────────────────────────────────────────────┘
```

## Tech Stack

| Layer | Technology | Why |
|---|---|---|
| Feed Handler | C++ 17, Boost.Beast, OpenSSL | Sub-ms WebSocket processing |
| Ring Buffer | Custom lock-free SPSC | Zero-contention inter-thread data flow |
| Detection | C++ | Minimal latency for cross-exchange comparison |
| Messaging | Redis Pub/Sub | Decouples engine from dashboard |
| Bridge | Python, FastAPI | WebSocket proxy with history endpoints |
| Frontend | React 19, TypeScript, Tailwind CSS 4 | Real-time streaming UI |
| Charts | Recharts | Spread history and latency visualization |

## Features

- **4 Exchange Feeds** — Binance, OKX, Coinbase, and Kraken streaming simultaneously via WebSocket
- **Lock-Free Ring Buffer** — Cache-line-aligned SPSC buffer with atomic acquire/release semantics, zero mutex contention
- **Sub-Millisecond Detection** — Cross-exchange price comparison on every tick with fee-adjusted profit calculation
- **Live Price Table** — Side-by-side prices across all exchanges with animated flash on update
- **Spread History Chart** — Rolling area chart of best cross-exchange spread percentage over time
- **Exchange Latency Monitor** — Per-exchange p50/p95/p99 WebSocket round-trip latency
- **Signal Feed** — Paginated feed of arbitrage opportunities and near-miss signals
- **Profit Calculator** — Interactive calculator with real-time estimates based on live prices and exchange fees

## Project Structure

```
├── engine/                  # C++ arbitrage engine
│   ├── CMakeLists.txt
│   ├── src/
│   │   ├── main.cpp                # Entry point, feed initialization
│   │   ├── types.h                 # Core data types (PriceUpdate, ExchangePrice, ArbitrageAlert)
│   │   ├── ring_buffer.h           # Lock-free SPSC ring buffer
│   │   ├── feed_handler.h          # Boost.Beast WebSocket manager
│   │   ├── arbitrage_detector.h    # Detection logic with fee model
│   │   ├── redis_publisher.h       # Redis pub/sub interface
│   │   └── parsers/
│   │       ├── parse_util.h        # JSON helpers, ISO 8601 parser
│   │       ├── binance_parser.h    # Binance trade stream parser
│   │       ├── okx_parser.h        # OKX ticker parser
│   │       ├── coinbase_parser.h   # Coinbase Advanced Trade parser
│   │       └── kraken_parser.h     # Kraken v2 ticker parser
│   └── tests/
│       ├── test_ring_buffer.cpp    # Concurrency and correctness tests
│       ├── test_parsers.cpp        # Exchange parser unit tests
│       └── test_detector.cpp       # Detection logic tests
├── bridge/                  # Python FastAPI bridge
│   ├── main.py
│   ├── requirements.txt
│   └── Dockerfile
├── frontend/                # React dashboard
│   ├── src/
│   │   ├── App.tsx
│   │   ├── index.css
│   │   ├── hooks/
│   │   │   └── useArbitrageStream.ts
│   │   └── components/
│   │       ├── PriceTable.tsx
│   │       ├── SpreadChart.tsx
│   │       ├── LatencyMonitor.tsx
│   │       ├── AlertFeed.tsx
│   │       ├── ProfitCalculator.tsx
│   │       └── ConnectionStatus.tsx
│   ├── package.json
│   ├── vite.config.ts
│   └── Dockerfile
├── docker-compose.yml
├── start.sh
└── docs/
    └── demo.png
```

## Getting Started

### Prerequisites

- **C++ Compiler** with C++17 support (GCC 9+ / Clang 11+)
- **CMake** 3.14+
- **Boost** 1.75+ (Beast, ASIO, JSON)
- **OpenSSL** 1.1+
- **RapidJSON**
- **hiredis**
- **Redis** 7+
- **Python** 3.10+
- **Node.js** 18+ with pnpm

### Quick Start

```bash
# 1. Start Redis
redis-server --daemonize yes

# 2. Build and run the C++ engine
cd engine
mkdir -p build && cd build
cmake .. && make -j$(nproc)
./arbitrage-engine

# 3. Start the FastAPI bridge (new terminal)
cd bridge
pip install -r requirements.txt
uvicorn main:app --host 0.0.0.0 --port 8000

# 4. Start the React dashboard (new terminal)
cd frontend
pnpm install
pnpm dev
```

Or use the startup script:

```bash
chmod +x start.sh
./start.sh
```

Or with Docker:

```bash
docker-compose up
```

The dashboard will be available at **http://localhost:3000**.

### Running Tests

```bash
cd engine/build
ctest --output-on-failure
```

## Exchange Fee Model

| Exchange | Taker Fee | Source |
|---|---|---|
| Binance | 0.10% | Standard spot tier |
| OKX | 0.10% | Standard spot tier |
| Coinbase | 0.60% | Advanced Trade tier |
| Kraken | 0.26% | Intermediate tier |

Profit calculations are fee-adjusted: `profit = (sell_price × (1 - sell_fee)) - (buy_price × (1 + buy_fee))`

## How It Works

1. **Feed Handlers** connect to each exchange's public WebSocket API and parse incoming price ticks into a normalized `PriceUpdate` struct
2. Each handler writes to its own **lock-free SPSC ring buffer** — no mutex, no blocking, just atomic compare-and-swap
3. The **detection loop** polls all 8 ring buffers (4 exchanges × 2 symbols) round-robin and feeds updates to the arbitrage detector
4. The detector maintains best bid/ask per exchange and runs **cross-exchange comparison** on every update, calculating fee-adjusted profit for all 12 exchange pairs
5. Alerts, prices, spreads, and latency metrics are published to **Redis channels**
6. The **FastAPI bridge** subscribes to Redis and broadcasts to connected WebSocket clients
7. The **React dashboard** consumes the WebSocket stream and renders everything in real time

## Key Implementation Details

- **`system_clock`** for timestamps (not `high_resolution_clock`) to ensure Unix epoch compatibility across the pipeline
- **Cache-line alignment** (`alignas(64)`) on ring buffer positions to prevent false sharing between producer and consumer threads
- **Power-of-2 capacity** constraint on ring buffers enables fast modulo via bitmask (`index & (capacity - 1)`)
- **Exponential backoff** on WebSocket reconnection to avoid thundering herd on exchange outages
- **Throttled spread publishing** (~2 updates/sec per symbol) to prevent Redis flooding while maintaining responsiveness
