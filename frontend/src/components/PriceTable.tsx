import { useRef, useEffect, memo } from 'react'
import type { ExchangePrices, SymbolName } from '../hooks/useArbitrageStream'

const EXCHANGES = ['binance', 'okx', 'coinbase', 'kraken'] as const
const SYMBOLS: SymbolName[] = ['BTC_USDT', 'ETH_USDT']

const EXCHANGE_META: Record<string, { label: string; color: string }> = {
  binance: { label: 'Binance', color: 'text-ex-binance' },
  okx: { label: 'OKX', color: 'text-ex-okx' },
  coinbase: { label: 'Coinbase', color: 'text-ex-coinbase' },
  kraken: { label: 'Kraken', color: 'text-ex-kraken' },
}

interface Props {
  prices: Record<SymbolName, ExchangePrices>
}

const PriceCell = memo(function PriceCell({
  price,
  prevPrice,
}: {
  price: number
  prevPrice: number
}) {
  const ref = useRef<HTMLTableCellElement>(null)
  const prev = useRef(prevPrice)

  useEffect(() => {
    if (!ref.current || price === prev.current) return
    const cls = price > prev.current ? 'flash-up' : 'flash-down'
    ref.current.classList.remove('flash-up', 'flash-down')
    void ref.current.offsetWidth
    ref.current.classList.add(cls)
    prev.current = price
  }, [price])

  const color = price > prevPrice ? 'text-profit' : price < prevPrice ? 'text-loss' : 'text-text-primary'

  return (
    <td ref={ref} className="px-3 py-3.5 text-right rounded-sm">
      <span className={`font-mono text-[13px] font-medium tabular-nums ${color}`}>
        {price > 0
          ? `$${price.toLocaleString('en-US', { minimumFractionDigits: 2, maximumFractionDigits: 2 })}`
          : '\u2014'}
      </span>
    </td>
  )
})

export default function PriceTable({ prices }: Props) {
  return (
    <div className="bg-card rounded-lg border border-border-subtle overflow-hidden">
      <table className="w-full">
        <thead>
          <tr className="border-b border-border-subtle">
            <th className="px-3 py-2.5 text-left text-[11px] font-medium uppercase tracking-wider text-text-muted">
              Pair
            </th>
            {EXCHANGES.map(ex => (
              <th key={ex} className="px-3 py-2.5 text-right text-[11px] font-medium uppercase tracking-wider text-text-muted">
                {EXCHANGE_META[ex].label}
              </th>
            ))}
            <th className="px-3 py-2.5 text-right text-[11px] font-medium uppercase tracking-wider text-text-muted">
              Spread
            </th>
          </tr>
        </thead>
        <tbody>
          {SYMBOLS.map(sym => {
            const sp = prices[sym]
            const vals = EXCHANGES.map(ex => sp[ex]?.price ?? 0).filter(p => p > 0)
            const spread = vals.length >= 2 ? Math.max(...vals) - Math.min(...vals) : 0

            return (
              <tr key={sym} className="border-b border-border-subtle last:border-b-0">
                <td className="px-3 py-3.5">
                  <span className="text-[13px] font-medium">{sym.replace('_', '/')}</span>
                </td>
                {EXCHANGES.map(ex => (
                  <PriceCell
                    key={ex}
                    price={sp[ex]?.price ?? 0}
                    prevPrice={sp[ex]?.prevPrice ?? 0}
                  />
                ))}
                <td className="px-3 py-3.5 text-right">
                  <span className={`font-mono text-[13px] tabular-nums ${spread > 0 ? 'text-accent' : 'text-text-muted'}`}>
                    {spread > 0 ? `$${spread.toFixed(2)}` : '\u2014'}
                  </span>
                </td>
              </tr>
            )
          })}
        </tbody>
      </table>
    </div>
  )
}
