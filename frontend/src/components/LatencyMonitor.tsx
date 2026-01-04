import { BarChart, Bar, XAxis, YAxis, Tooltip, ResponsiveContainer, Cell } from 'recharts'

const EXCHANGES: Record<string, string> = {
  binance: '#f0b90b',
  okx: '#a1a1aa',
  coinbase: '#0052ff',
  kraken: '#7b61ff',
}

function percentile(arr: number[], p: number): number {
  if (arr.length === 0) return 0
  const sorted = [...arr].sort((a, b) => a - b)
  const idx = Math.ceil(sorted.length * p / 100) - 1
  return sorted[Math.max(0, idx)]
}

interface Props {
  latencies: Record<string, number[]>
}

export default function LatencyMonitor({ latencies }: Props) {
  const chartData = Object.keys(EXCHANGES).map(exchange => {
    const values = latencies[exchange] || []
    return {
      name: exchange.charAt(0).toUpperCase() + exchange.slice(1),
      key: exchange,
      p50: Math.round(percentile(values, 50) / 1000),
      p95: Math.round(percentile(values, 95) / 1000),
      p99: Math.round(percentile(values, 99) / 1000),
    }
  })

  const hasData = Object.keys(latencies).length > 0

  return (
    <div className="bg-card rounded-lg border border-border-subtle p-3 h-full flex flex-col">
      <div className="flex items-baseline justify-between mb-2 shrink-0">
        <div>
          <h2 className="text-[13px] font-semibold text-text-primary">Latency</h2>
          <p className="text-[11px] text-text-muted mt-0.5">WebSocket round-trip (ms)</p>
        </div>
        <div className="flex gap-3 text-[10px] text-text-muted">
          <span className="flex items-center gap-1"><span className="h-1.5 w-1.5 rounded-full bg-text-muted/30" /> p50</span>
          <span className="flex items-center gap-1"><span className="h-1.5 w-1.5 rounded-full bg-text-muted/60" /> p95</span>
          <span className="flex items-center gap-1"><span className="h-1.5 w-1.5 rounded-full bg-text-muted" /> p99</span>
        </div>
      </div>

      <div className="flex-1 min-h-0">
        {!hasData ? (
          <div className="flex items-center justify-center h-full text-text-muted text-[12px]">
            Measuring...
          </div>
        ) : (
          <ResponsiveContainer width="100%" height="100%">
            <BarChart data={chartData} margin={{ top: 4, right: 4, left: 0, bottom: 0 }}>
              <XAxis
                dataKey="name"
                tick={{ fontSize: 10, fill: '#52525b' }}
                axisLine={false}
                tickLine={false}
              />
              <YAxis
                tick={{ fontSize: 10, fill: '#52525b' }}
                axisLine={false}
                tickLine={false}
                tickFormatter={(v: number) => `${v}ms`}
                width={42}
              />
              <Tooltip
                contentStyle={{
                  backgroundColor: '#18181b',
                  border: '1px solid #27272a',
                  borderRadius: '6px',
                  fontSize: '11px',
                  color: '#fafafa',
                  boxShadow: '0 4px 12px rgba(0,0,0,0.3)',
                }}
                formatter={(value, name) => [`${Number(value)}ms`, String(name).toUpperCase()]}
              />
              <Bar dataKey="p50" name="p50" radius={[2, 2, 0, 0]} maxBarSize={20}>
                {chartData.map(e => (
                  <Cell key={e.key} fill={EXCHANGES[e.key]} fillOpacity={0.25} />
                ))}
              </Bar>
              <Bar dataKey="p95" name="p95" radius={[2, 2, 0, 0]} maxBarSize={20}>
                {chartData.map(e => (
                  <Cell key={e.key} fill={EXCHANGES[e.key]} fillOpacity={0.55} />
                ))}
              </Bar>
              <Bar dataKey="p99" name="p99" radius={[2, 2, 0, 0]} maxBarSize={20}>
                {chartData.map(e => (
                  <Cell key={e.key} fill={EXCHANGES[e.key]} fillOpacity={0.9} />
                ))}
              </Bar>
            </BarChart>
          </ResponsiveContainer>
        )}
      </div>
    </div>
  )
}
