// Card de mundo com layout: thumbnail à esquerda + dados à direita.
// Cada card é um link para a página do mundo.
import { Link, worldPath } from '../../lib/router'
import type { MapInfo } from '../../lib/api'

interface MapCardProps {
  map: MapInfo
}

export function MapCard({ map }: MapCardProps) {
  const isLive = !!map.room_open
  return (
    <Link to={worldPath(map.id, map.name)} className="map-card" aria-label={`Abrir o mundo ${map.name}`}>
      <article className={`map-card__article ${isLive ? 'map-card--live' : ''}`}>
        <div className="map-card__thumbnail">
          <div className="map-thumb">
            {map.name[0]}
          </div>
        </div>
        <div className="map-card__body">
          <header className="map-card__header">
            <h3>{map.name}</h3>
            <span className="pill">{isLive ? `${map.online} online` : 'sala fechada'}</span>
          </header>
          <p className="map-card__meta">
            <span>Atualizado: {new Date(map.updatedAt).toLocaleDateString('pt-BR')}</span>
            <span>Criador: {map.author}</span>
            <span>{map.blocks} blocos</span>
          </p>
          <p className="map-card__desc">{map.description || 'Sem descrição.'}</p>
          <footer className="map-card__footer">
            <span>{map.blocks} blocos · até {map.maxPlayers} jogadores</span>
            <span className="players-online">{map.online ?? 0} jogadores online</span>
          </footer>
        </div>
      </article>
    </Link>
  )
}
