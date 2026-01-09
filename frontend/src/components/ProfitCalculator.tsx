import { useState } from 'react'
import type { ExchangePrices, SymbolName } from '../hooks/useArbitrageStream'

const EXCHANGES = ['binance', 'okx', 'coinbase', 'kraken'] as const
const FEES: Record<string, number> = {
  binance: 0.001,
  okx: 0.001,
  coinbase: 0.006,
  kraken: 0.0026,
}

function cap(s: string) {
  return s.charAt(0).toUpperCase() + s.slice(1)
}

interface Props {
  prices: Record<SymbolName, ExchangePrices>
}

interface Opp {
  buyEx: string
  sellEx: string
  profitPct: number
  profitUsd: number
}

export default function ProfitCalculator({ prices }: Props) {
  const [amount, setAmount] = useState('10000')
  const [symbol, setSymbol] = useState<SymbolName>('BTC_USDT')

  const amountNum = parseFloat(amount) || 0
  const sp = prices[symbol]

  const opps: Opp[] = []
  for (const buyEx of EXCHANGES) {
    for (const sellEx of EXCHANGES) {
      if (buyEx === sellEx) continue
      const bp = sp[buyEx]?.price ?? 0
      const spp = sp[sellEx]?.price ?? 0
      if (bp <= 0 || spp <= 0) continue

      const cost = bp * (1 + FEES[buyEx])
      const revenue = spp * (1 - FEES[sellEx])
      const profitPct = (revenue - cost) / cost * 100
      const qty = amountNum / cost
      const profitUsd = qty * (revenue - cost)

      opps.push({ buyEx, sellEx, profitPct, profitUsd })
    }
  }
  opps.sort((a, b) => b.profitPct - a.profitPct)

  return (
    <div className="bg-card rounded-lg border border-border-subtle p-3 h-full flex flex-col">
      <h2 className="text-[13px] font-semibold text-text-primary mb-2 shrink-0">Profit Calculator</h2>

      <div className="flex gap-2 mb-2 shrink-0">
        <div className="flex-1">
          <label className="text-[10px] uppercase tracking-wider text-text-muted block mb-1">Amount (USD)</label>
          <input
            type="number"
            value={amount}
            onChange={e => setAmount(e.target.value)}
            className="w-full rounded-md bg-elevated border border-border px-2.5 py-1.5 text-[13px] font-mono text-text-primary outline-none focus:border-accent/40 transition-colors"
            placeholder="10000"
          />
        </div>
        <div className="w-28">
          <label className="text-[10px] uppercase tracking-wider text-text-muted block mb-1">Pair</label>
          <select
            value={symbol}
            onChange={e => setSymbol(e.target.value as SymbolName)}
            className="w-full rounded-md bg-elevated border border-border px-2.5 py-1.5 text-[13px] text-text-primary outline-none focus:border-accent/40 transition-colors"
          >
            <option value="BTC_USDT">BTC/USDT</option>
            <option value="ETH_USDT">ETH/USDT</option>
          </select>
        </div>
      </div>

      <div className="flex flex-col flex-1 min-h-0 overflow-hidden">
        {opps.length === 0 ? (
          <div className="flex items-center justify-center flex-1 text-text-muted text-[12px]">Waiting for data...</div>
        ) : (
          <div className="flex flex-col justify-between flex-1 py-1">
            {opps.slice(0, 8).map((opp, i) => (
              <div
                key={`${opp.buyEx}-${opp.sellEx}`}
                className="flex items-center justify-between rounded-md bg-elevated/40 px-2.5 py-1.5 text-[11px]"
              >
                <div className="flex items-center gap-1.5">
                  <span className="text-text-muted w-4 font-mono">{i + 1}.</span>
                  <span className="font-medium text-text-secondary">{cap(opp.buyEx)}</span>
                  <span className="text-text-muted">&rarr;</span>
                  <span className="font-medium text-text-secondary">{cap(opp.sellEx)}</span>
                </div>
                <div className="flex items-center gap-3 font-mono tabular-nums">
                  <span className={opp.profitPct > 0 ? 'text-profit' : 'text-loss'}>
                    {opp.profitPct > 0 ? '+' : ''}{opp.profitPct.toFixed(4)}%
                  </span>
                  <span className={`w-20 text-right ${opp.profitUsd > 0 ? 'text-profit' : 'text-loss'}`}>
                    {opp.profitUsd > 0 ? '+' : ''}${opp.profitUsd.toFixed(2)}
                  </span>
                </div>
              </div>
            ))}
          </div>
        )}
      </div>

      <p className="pt-1.5 pb-0.5 text-[10px] text-text-muted font-mono text-center shrink-0 border-t border-border-subtle">
        Fees: Binance 0.1% &middot; OKX 0.1% &middot; Coinbase 0.6% &middot; Kraken 0.26%
      </p>
    </div>
  )
}
