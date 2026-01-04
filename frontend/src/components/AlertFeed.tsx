import { useState } from 'react'
import type { AlertData } from '../hooks/useArbitrageStream'

const PER_PAGE = 6

function capitalizeFirst(s: string) {
  return s.charAt(0).toUpperCase() + s.slice(1)
}

function formatTime(us: number) {
  const d = new Date(us / 1000)
  return d.toLocaleTimeString('en-US', { hour12: false, hour: '2-digit', minute: '2-digit', second: '2-digit' })
    + '.' + String(d.getMilliseconds()).padStart(3, '0')
}

interface Props {
  alerts: AlertData[]
}

export default function AlertFeed({ alerts }: Props) {
  const [page, setPage] = useState(0)
  const profitable = alerts.filter(a => a.profit_pct > 0).length
  const totalPages = Math.max(1, Math.ceil(alerts.length / PER_PAGE))
  const safePage = Math.min(page, totalPages - 1)
  const paged = alerts.slice(safePage * PER_PAGE, (safePage + 1) * PER_PAGE)

  return (
    <div className="bg-card rounded-lg border border-border-subtle flex flex-col h-full">
      {/* Header */}
      <div className="px-3 py-2 border-b border-border-subtle flex items-center justify-between shrink-0">
        <h2 className="text-[13px] font-semibold text-text-primary">Signals</h2>
        <div className="flex gap-2 text-[11px] font-mono">
          {profitable > 0 && <span className="text-profit">{profitable} profit</span>}
          <span className="text-text-muted">{alerts.length} total</span>
        </div>
      </div>

      {/* Alert list — fixed height, no scroll */}
      <div className="flex-1 min-h-0 overflow-hidden p-1.5 flex flex-col justify-center gap-0.5">
        {alerts.length === 0 ? (
          <div className="flex items-center justify-center h-full text-text-muted text-[12px]">
            Scanning...
          </div>
        ) : (
          paged.map((alert, i) => {
            const ok = alert.profit_pct > 0
            return (
              <div
                key={`${alert.timestamp}-${safePage}-${i}`}
                className={`rounded-md px-2.5 py-2 animate-fade-in transition-colors ${
                  ok
                    ? 'bg-profit/[0.04] border border-profit/10'
                    : 'bg-elevated/50 border border-transparent'
                }`}
              >
                <div className="flex items-center justify-between mb-1">
                  <div className="flex items-center gap-2 text-[11px]">
                    <span className={`font-mono px-1 py-px rounded text-[10px] ${
                      ok ? 'bg-profit/10 text-profit' : 'bg-warn/8 text-warn'
                    }`}>
                      {ok ? 'PROFIT' : 'NEAR'}
                    </span>
                    <span className="text-text-muted font-mono">{formatTime(alert.timestamp)}</span>
                    <span className="text-text-secondary font-medium">{alert.symbol.replace('_', '/')}</span>
                  </div>
                  <span className={`font-mono text-[12px] font-medium tabular-nums ${ok ? 'text-profit' : 'text-warn'}`}>
                    {alert.profit_pct > 0 ? '+' : ''}{alert.profit_pct.toFixed(4)}%
                  </span>
                </div>

                <div className="flex items-center gap-1.5 text-[11px] text-text-secondary">
                  <span className="text-text-muted">Buy</span>
                  <span className="font-medium">{capitalizeFirst(alert.buy_exchange)}</span>
                  <span className="font-mono text-text-muted tabular-nums">
                    ${alert.buy_price.toLocaleString('en-US', { minimumFractionDigits: 2 })}
                  </span>
                  <span className="text-text-muted mx-0.5">&rarr;</span>
                  <span className="text-text-muted">Sell</span>
                  <span className="font-medium">{capitalizeFirst(alert.sell_exchange)}</span>
                  <span className="font-mono text-text-muted tabular-nums">
                    ${alert.sell_price.toLocaleString('en-US', { minimumFractionDigits: 2 })}
                  </span>
                </div>
              </div>
            )
          })
        )}
      </div>

      {/* Pagination */}
      {alerts.length > PER_PAGE && (
        <div className="px-3 py-1.5 border-t border-border-subtle flex items-center justify-between shrink-0">
          <button
            onClick={() => setPage(p => Math.max(0, p - 1))}
            disabled={safePage === 0}
            className="text-[11px] font-mono px-2 py-1 rounded-md bg-elevated border border-border text-text-secondary hover:text-text-primary disabled:opacity-30 disabled:cursor-not-allowed transition-colors"
          >
            Prev
          </button>
          <span className="text-[11px] font-mono text-text-muted">
            {safePage + 1} / {totalPages}
          </span>
          <button
            onClick={() => setPage(p => Math.min(totalPages - 1, p + 1))}
            disabled={safePage >= totalPages - 1}
            className="text-[11px] font-mono px-2 py-1 rounded-md bg-elevated border border-border text-text-secondary hover:text-text-primary disabled:opacity-30 disabled:cursor-not-allowed transition-colors"
          >
            Next
          </button>
        </div>
      )}
    </div>
  )
}
