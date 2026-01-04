import { AreaChart, Area, XAxis, YAxis, Tooltip, ResponsiveContainer, CartesianGrid } from 'recharts'
import type { SpreadPoint } from '../hooks/useArbitrageStream'

interface Props {
  data: SpreadPoint[]
}

function formatTime(ts: number) {
  return new Date(ts).toLocaleTimeString('en-US', {
    hour12: false,
    hour: '2-digit',
    minute: '2-digit',
    second: '2-digit',
  })
}

export default function SpreadChart({ data }: Props) {
  return (
    <div className="bg-card rounded-lg border border-border-subtle p-3 h-full flex flex-col">
      <div className="flex items-baseline justify-between mb-2 shrink-0">
        <div>
          <h2 className="text-[13px] font-semibold text-text-primary">Spread History</h2>
          <p className="text-[11px] text-text-muted mt-0.5">Best cross-exchange profit %</p>
        </div>
        {data.length > 0 && (
          <span className="text-[11px] font-mono text-text-muted">
            {data[data.length - 1].spread.toFixed(4)}%
          </span>
        )}
      </div>

      <div className="flex-1 min-h-0">
        {data.length < 2 ? (
          <div className="flex items-center justify-center h-full text-text-muted text-[12px]">
            Collecting data...
          </div>
        ) : (
          <ResponsiveContainer width="100%" height="100%">
            <AreaChart data={data} margin={{ top: 4, right: 4, left: 0, bottom: 0 }}>
              <defs>
                <linearGradient id="spreadGrad" x1="0" y1="0" x2="0" y2="1">
                  <stop offset="0%" stopColor="#3b82f6" stopOpacity={0.15} />
                  <stop offset="100%" stopColor="#3b82f6" stopOpacity={0} />
                </linearGradient>
              </defs>
              <CartesianGrid stroke="rgba(255,255,255,0.03)" strokeDasharray="none" vertical={false} />
              <XAxis
                dataKey="time"
                tickFormatter={formatTime}
                tick={{ fontSize: 10, fill: '#52525b' }}
                axisLine={false}
                tickLine={false}
                minTickGap={60}
              />
              <YAxis
                tick={{ fontSize: 10, fill: '#52525b' }}
                axisLine={false}
                tickLine={false}
                tickFormatter={(v: number) => `${v.toFixed(2)}%`}
                width={48}
                domain={['dataMin - 0.01', 'dataMax + 0.01']}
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
                labelFormatter={(label) => formatTime(Number(label))}
                formatter={(value) => [`${Number(value).toFixed(4)}%`, 'Spread']}
              />
              <Area
                type="monotone"
                dataKey="spread"
                stroke="#3b82f6"
                strokeWidth={1.5}
                fill="url(#spreadGrad)"
                dot={false}
                activeDot={{ r: 3, fill: '#3b82f6', stroke: '#09090b', strokeWidth: 2 }}
              />
            </AreaChart>
          </ResponsiveContainer>
        )}
      </div>
    </div>
  )
}
