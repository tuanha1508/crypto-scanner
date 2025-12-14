"""
FastAPI WebSocket bridge: Redis pub/sub → Browser WebSocket.

Subscribes to all Redis channels published by the C++ engine and
forwards messages to connected React dashboard clients.
"""

import asyncio
import json
import logging
from contextlib import asynccontextmanager
from typing import Set

import redis.asyncio as aioredis
from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.middleware.cors import CORSMiddleware

logging.basicConfig(level=logging.INFO)
logger = logging.getLogger("bridge")

# Active WebSocket connections
connections: Set[WebSocket] = set()

REDIS_URL = "redis://localhost:6379"
CHANNELS = [
    "prices:BTC_USDT",
    "prices:ETH_USDT",
    "arbitrage:alerts",
    "spreads:BTC_USDT",
    "spreads:ETH_USDT",
    "latency:binance",
    "latency:okx",
    "latency:coinbase",
    "latency:kraken",
]


async def redis_listener():
    """Subscribe to Redis channels and broadcast to all WebSocket clients."""
    while True:
        try:
            redis = aioredis.from_url(REDIS_URL, decode_responses=True)
            pubsub = redis.pubsub()
            await pubsub.subscribe(*CHANNELS)
            logger.info(f"Subscribed to Redis channels: {CHANNELS}")

            async for message in pubsub.listen():
                if message["type"] == "message":
                    data = message["data"]
                    # Broadcast to all connected clients
                    disconnected = set()
                    for ws in connections:
                        try:
                            await ws.send_text(data)
                        except Exception:
                            disconnected.add(ws)
                    connections.difference_update(disconnected)

        except Exception as e:
            logger.error(f"Redis listener error: {e}. Reconnecting in 3s...")
            await asyncio.sleep(3)


@asynccontextmanager
async def lifespan(app: FastAPI):
    """Start Redis listener on app startup."""
    task = asyncio.create_task(redis_listener())
    logger.info("Bridge started. Waiting for Redis messages...")
    yield
    task.cancel()


app = FastAPI(title="Crypto Arbitrage Bridge", lifespan=lifespan)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)


@app.websocket("/ws")
async def websocket_endpoint(websocket: WebSocket):
    """Accept WebSocket connections from React dashboard."""
    await websocket.accept()
    connections.add(websocket)
    logger.info(f"Client connected. Total: {len(connections)}")

    try:
        # Keep connection alive; client doesn't send much
        while True:
            data = await websocket.receive_text()
            # Could handle client commands here (e.g., subscribe to specific pairs)
            logger.debug(f"Received from client: {data}")
    except WebSocketDisconnect:
        pass
    finally:
        connections.discard(websocket)
        logger.info(f"Client disconnected. Total: {len(connections)}")


@app.get("/api/health")
async def health():
    return {"status": "ok", "connections": len(connections)}


@app.get("/api/history")
async def get_alert_history():
    """Fetch recent arbitrage alert history from Redis."""
    try:
        redis = aioredis.from_url(REDIS_URL, decode_responses=True)
        alerts = await redis.lrange("alerts:history", 0, 99)
        return [json.loads(a) for a in alerts]
    except Exception as e:
        logger.error(f"Failed to fetch history: {e}")
        return []
