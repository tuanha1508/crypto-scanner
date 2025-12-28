import type { ConnectionState } from '../hooks/useArbitrageStream'

interface Props {
  connections: ConnectionState
  wsConnected: boolean
}

export default function ConnectionStatus({ connections, wsConnected }: Props) {
  return (
    <div className="flex items-center gap-3">
      {Object.entries(connections).map(([key, connected]) => (
        <div key={key} className="flex items-center gap-1.5">
          <span
            className={`h-1.5 w-1.5 rounded-full ${
              connected ? 'bg-profit animate-pulse-dot' : 'bg-text-muted/30'
            }`}
          />
          <span className="text-[11px] text-text-muted capitalize">{key}</span>
        </div>
      ))}
      <div className="ml-1 flex items-center gap-1.5">
        <span className={`h-1.5 w-1.5 rounded-full ${wsConnected ? 'bg-accent' : 'bg-loss'}`} />
        <span className="text-[11px] text-text-muted">{wsConnected ? 'WS' : 'off'}</span>
      </div>
    </div>
  )
}
