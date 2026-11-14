// Explorar Mundos: catálogo com busca. Cada card leva à página do mundo.
// Layout em grid de cards com thumbnail à esquerda e dados à direita.

import { useCallback, useEffect, useState } from 'react'
import { api, type MapInfo } from '../lib/api'
import { useSession } from '../lib/session'
import { PageHead } from '../components/ui/PageHead'
import { EmptyState } from '../components/ui/EmptyState'
import { MapCard } from '../components/world/MapCard'

export function ExplorePage() {
  const { loading } = useSession()

  useEffect(() => {
    document.title = 'Mundos · Loomia'
  }, [])

  if (loading) return <main className="page"><p className="muted">Carregando…</p></main>

  return <ExploreCatalog />
}

function ExploreCatalog() {
  const [search, setSearch] = useState('')
  const [maps, setMaps] = useState<MapInfo[]>([])
  const [loading, setLoading] = useState(true)

  const load = useCallback(async (term: string) => {
    setLoading(true)
    try {
      setMaps(await api.maps(term))
    } catch {
      setMaps([])
    } finally {
      setLoading(false)
    }
  }, [])

  useEffect(() => {
    const timer = setTimeout(() => void load(search), 250)
    return () => clearTimeout(timer)
  }, [search, load])

  return (
    <main id="explore-page" className="page">
      <PageHead
        eyebrow="catálogo da comunidade"
        title="Mundos"
        lead="Encontre um mundo e abra a página dele para ver a prévia, o criador e entrar na sala."
      />
      <div id="search-box" role="search" aria-label="Pesquisar mapas">
        <input
          type="search"
          value={search}
          placeholder="Pesquisar por nome, autor ou descrição…"
          onChange={(event) => setSearch(event.target.value)}
          aria-label="Pesquisar mapas"
        />
        <span id="search-count">{loading ? '…' : `${maps.length} mundos`}</span>
      </div>
      <ul id="map-grid" role="list">
        {!loading && maps.length === 0 && (
          <EmptyState
            title="Nenhum mundo encontrado"
            message="Tente outra busca ou publique o primeiro mundo no Loomier's Club."
            action={{ label: 'Ir para o Club', href: '/club' }}
          />
        )}
        {maps.map((map) => (
          <li key={map.id} className="map-grid-item">
            <MapCard map={map} />
          </li>
        ))}
      </ul>
    </main>
  )
}
