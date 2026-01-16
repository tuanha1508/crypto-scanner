import { useArbitrageStream } from './hooks/useArbitrageStream'
import ConnectionStatus from './components/ConnectionStatus'
import PriceTable from './components/PriceTable'
import AlertFeed from './components/AlertFeed'
import SpreadChart from './components/SpreadChart'
import LatencyMonitor from './components/LatencyMonitor'
import ProfitCalculator from './components/ProfitCalculator'

export default function App() {
  const { prices, alerts, spreadHistory, latencies, connections, wsConnected } = useArbitrageStream()

  const connectedCount = Object.values(connections).filter(Boolean).length
  const bestSpread = alerts.length > 0 ? Math.max(...alerts.map(a => a.profit_pct)) : null
  const btcPrices = Object.values(prices.BTC_USDT).map(p => p.price).filter(p => p > 0)
  const maxBtcSpread = btcPrices.length >= 2 ? Math.max(...btcPrices) - Math.min(...btcPrices) : 0

  return (
    <div className="h-screen flex flex-col bg-bg text-text-primary overflow-hidden">
      {/* Header */}
      <header className="shrink-0 bg-bg/80 backdrop-blur-xl border-b border-border-subtle">
        <div className="max-w-[1440px] mx-auto px-5 h-10 flex items-center justify-between">
          <div className="flex items-center gap-5">
            <h1 className="text-[13px] font-semibold tracking-tight">Arbitrage Scanner</h1>
            <div className="hidden sm:flex items-center gap-3 text-[11px] font-mono text-text-muted">
              <span>{connectedCount}/4 feeds</span>
              <span className="text-border">|</span>
              <span>{alerts.length} signals</span>
              {bestSpread !== null && (
                <>
                  <span className="text-border">|</span>
                  <span className={bestSpread > 0 ? 'text-profit' : ''}>
                    best {bestSpread > 0 ? '+' : ''}{bestSpread.toFixed(3)}%
                  </span>
                </>
              )}
              {maxBtcSpread > 0 && (
                <>
                  <span className="text-border">|</span>
                  <span>BTC spread ${maxBtcSpread.toFixed(2)}</span>
                </>
              )}
            </div>
          </div>
          <ConnectionStatus connections={connections} wsConnected={wsConnected} />
        </div>
      </header>

      {/* Main — fills remaining viewport */}
      <main className="flex-1 min-h-0 max-w-[1440px] w-full mx-auto px-5 py-3 flex flex-col gap-3">
        <div className="shrink-0">
          <PriceTable prices={prices} />
        </div>

        <div className="grid grid-cols-1 lg:grid-cols-5 gap-3 shrink-0" style={{ height: '220px' }}>
          <div className="lg:col-span-3 h-full">
            <SpreadChart data={spreadHistory} />
          </div>
          <div className="lg:col-span-2 h-full">
            <LatencyMonitor latencies={latencies} />
          </div>
        </div>

        <div className="grid grid-cols-1 lg:grid-cols-5 gap-3 flex-1 min-h-0">
          <div className="lg:col-span-3 min-h-0">
            <AlertFeed alerts={alerts} />
          </div>
          <div className="lg:col-span-2 min-h-0">
            <ProfitCalculator prices={prices} />
          </div>
        </div>
      </main>

      {/* Footer */}
      <footer className="shrink-0 border-t border-border-subtle">
        <div className="max-w-[1440px] mx-auto px-5 py-1.5 text-[10px] text-text-muted font-mono">
          C++ Engine + Lock-Free Ring Buffer + Redis Pub/Sub + React
        </div>
      </footer>
    </div>
  )
}
