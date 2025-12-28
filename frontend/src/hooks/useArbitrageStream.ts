import { useEffect, useRef, useState, useCallback } from 'react'

export interface PriceData {
  type: 'price'
  exchange: string
  symbol: string
  price: number
  quantity: number
  timestamp: number
  latency_us: number
}

export interface AlertData {
  type: 'alert'
  buy_exchange: string
  sell_exchange: string
  symbol: string
  buy_price: number
  sell_price: number
  spread: number
  profit_pct: number
  timestamp: number
}

export interface LatencyData {
  exchange: string
  latency_us: number
  timestamp: number
}

export type ExchangeName = 'binance' | 'okx' | 'coinbase' | 'kraken'
export type SymbolName = 'BTC_USDT' | 'ETH_USDT'

export interface ExchangePrice {
  price: number
  timestamp: number
  prevPrice: number
}

export type ExchangePrices = Record<string, ExchangePrice>
export type ConnectionState = Record<string, boolean>

const EXCHANGES: ExchangeName[] = ['binance', 'okx', 'coinbase', 'kraken']
const MAX_ALERTS = 100
const MAX_SPREAD_POINTS = 300

export interface SpreadPoint {
  time: number
  spread: number
  buyExchange: string
  sellExchange: string
}

export function useArbitrageStream() {
  const ws = useRef<WebSocket | null>(null)
  const reconnectTimer = useRef<ReturnType<typeof setTimeout>>(undefined)

  const [prices, setPrices] = useState<Record<SymbolName, ExchangePrices>>({
    BTC_USDT: {},
    ETH_USDT: {},
  })

  const [alerts, setAlerts] = useState<AlertData[]>([])
  const [spreadHistory, setSpreadHistory] = useState<SpreadPoint[]>([])
  const [latencies, setLatencies] = useState<Record<string, number[]>>({})
  const [connections, setConnections] = useState<ConnectionState>(
    Object.fromEntries(EXCHANGES.map(e => [e, false]))
  )
  const [wsConnected, setWsConnected] = useState(false)

  const connect = useCallback(() => {
    if (ws.current?.readyState === WebSocket.OPEN) return

    const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:'
    const wsUrl = `${protocol}//${window.location.host}/ws`

    try {
      ws.current = new WebSocket(wsUrl)
    } catch {
      ws.current = new WebSocket('ws://localhost:8000/ws')
    }

    ws.current.onopen = () => {
      setWsConnected(true)
      setConnections(Object.fromEntries(EXCHANGES.map(e => [e, true])))
    }

    ws.current.onclose = () => {
      setWsConnected(false)
      setConnections(Object.fromEntries(EXCHANGES.map(e => [e, false])))
      reconnectTimer.current = setTimeout(connect, 3000)
    }

    ws.current.onerror = () => {
      ws.current?.close()
    }

    ws.current.onmessage = (event) => {
      try {
        const data = JSON.parse(event.data)

        if (data.type === 'price') {
          const msg = data as PriceData
          setPrices(prev => {
            const sym = msg.symbol as SymbolName
            const prevPrice = prev[sym]?.[msg.exchange]?.price ?? msg.price
            return {
              ...prev,
              [sym]: {
                ...prev[sym],
                [msg.exchange]: {
                  price: msg.price,
                  timestamp: msg.timestamp,
                  prevPrice,
                },
              },
            }
          })
          setConnections(prev => ({ ...prev, [msg.exchange]: true }))
        }

        if (data.type === 'alert') {
          const msg = data as AlertData
          setAlerts(prev => [msg, ...prev].slice(0, MAX_ALERTS))
          setSpreadHistory(prev => [
            ...prev,
            {
              time: Date.now(),
              spread: msg.profit_pct,
              buyExchange: msg.buy_exchange,
              sellExchange: msg.sell_exchange,
            },
          ].slice(-MAX_SPREAD_POINTS))
        }

        if (data.type === 'spread') {
          setSpreadHistory(prev => [
            ...prev,
            {
              time: Date.now(),
              spread: data.spread_pct,
              buyExchange: data.buy_exchange,
              sellExchange: data.sell_exchange,
            },
          ].slice(-MAX_SPREAD_POINTS))
        }

        if (data.exchange && data.latency_us !== undefined && !data.type) {
          const msg = data as LatencyData
          setLatencies(prev => ({
            ...prev,
            [msg.exchange]: [
              ...(prev[msg.exchange] || []).slice(-49),
              msg.latency_us,
            ],
          }))
        }
      } catch {
        // Ignore malformed messages
      }
    }
  }, [])

  useEffect(() => {
    connect()
    return () => {
      clearTimeout(reconnectTimer.current)
      ws.current?.close()
    }
  }, [connect])

  return { prices, alerts, spreadHistory, latencies, connections, wsConnected }
}
