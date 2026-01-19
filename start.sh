#!/bin/bash
set -e

ROOT="$(cd "$(dirname "$0")" && pwd)"
PIDS=()

cleanup() {
    echo ""
    echo "Shutting down..."
    for pid in "${PIDS[@]}"; do
        kill "$pid" 2>/dev/null || true
    done
    wait 2>/dev/null
    echo "All services stopped."
}
trap cleanup EXIT INT TERM

# 1. Redis
if ! redis-cli ping &>/dev/null; then
    echo "[1/4] Starting Redis..."
    redis-server --daemonize yes --loglevel warning
    sleep 0.5
else
    echo "[1/4] Redis already running"
fi

# 2. C++ Engine
echo "[2/4] Starting C++ engine..."
"$ROOT/engine/build/arbitrage-engine" &
PIDS+=($!)
sleep 1

# 3. Python Bridge
echo "[3/4] Starting FastAPI bridge on :8000..."
cd "$ROOT/bridge"
uvicorn main:app --host 0.0.0.0 --port 8000 --log-level warning &
PIDS+=($!)
sleep 0.5

# 4. React Dashboard
echo "[4/4] Starting React dashboard on :3000..."
cd "$ROOT/frontend"
pnpm dev --host &
PIDS+=($!)

echo ""
echo "=== All services running ==="
echo "  Dashboard: http://localhost:3000"
echo "  Bridge:    http://localhost:8000"
echo "  Press Ctrl+C to stop all"
echo ""

wait
