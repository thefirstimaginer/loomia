// Amigos: pedidos recebidos (com a mensagem de apresentação), enviados,
// lista de amigos e busca de jogadores para adicionar.

import { useCallback, useEffect, useState } from 'react'
import { AvatarPreview } from '../components/AvatarPreview'
import { RequireLogin } from '../components/RequireLogin'
import { api, type Avatar, type Friend, type FriendRequest, type PlayerSummary } from '../lib/api'
import { Link, useRoute } from '../lib/router'
import { useSession } from '../lib/session'
import { PageHead } from '../components/ui/PageHead'
import { Card } from '../components/ui/Card'
import { Button } from '../components/ui/Button'

export function FriendsPage() {
  const { user, loading } = useSession()
  if (loading) return <main className="page"><p className="muted">Carregando…</p></main>
  if (!user) return <RequireLogin intention="ver seus amigos" />
  return <FriendsContent />
}

function FriendsContent() {
  const [, navigate] = useRoute()
  const [friends, setFriends] = useState<Friend[]>([])
  const [requests, setRequests] = useState<FriendRequest[]>([])
  const [favorites, setFavorites] = useState<PlayerSummary[]>([])
  const [term, setTerm] = useState('')
  const [results, setResults] = useState<PlayerSummary[]>([])
  const [network, setNetwork] = useState<(PlayerSummary & { avatar: Avatar | null })[]>([])
  const [busy, setBusy] = useState(false)
  const [message, setMessage] = useState<string | null>(null)

  const load = useCallback(async () => {
    const [friendData, favoriteData, networkData] = await Promise.all([
      api.friends(),
      api.favorites(),
      api.networkPlayers().catch(() => ({ players: [] as (PlayerSummary & { avatar: Avatar | null })[] })),
    ])
    setFriends(friendData.friends)
    setRequests(friendData.requests)
    setFavorites(favoriteData.favorites)
    setNetwork(networkData.players)
  }, [])

  useEffect(() => {
    void load().catch(() => setMessage('Não foi possível carregar seus amigos.'))
  }, [load])

  useEffect(() => {
    if (!term.trim()) {
      setResults([])
      return
    }
    const timer = setTimeout(() => {
      api
        .searchPlayers(term.trim())
        .then((result) => setResults(result.players))
        .catch(() => setResults([]))
    }, 250)
    return () => clearTimeout(timer)
  }, [term])

  const respond = async (request: FriendRequest, action: 'accept' | 'decline' | 'cancel') => {
    setBusy(true)
    try {
      if (action === 'accept') await api.acceptFriend(request.id)
      if (action === 'decline') await api.declineFriend(request.id)
      if (action === 'cancel') await api.cancelFriend(request.id)
      await load()
      setMessage(
        action === 'accept'
          ? `Agora você é amigo de ${request.fromName}.`
          : action === 'decline'
            ? 'Pedido recusado.'
            : 'Pedido cancelado.',
      )
    } catch (problem) {
      setMessage(problem instanceof Error ? problem.message : 'Falha ao responder')
    } finally {
      setBusy(false)
    }
  }

  const incoming = requests.filter((request) => request.direction === 'incoming' && request.status === 'pending')
  const outgoing = requests.filter((request) => request.direction === 'outgoing' && request.status === 'pending')

  return (
    <main id="friends-page" className="page">
      <PageHead
        eyebrow="sua rede"
        title="Amigos"
        lead="Pedidos, favoritos e a rede inteira do Loomia — descubra pessoas navegando pelos perfis."
      />
      <div id="friends-search-box">
        <input
          type="search"
          placeholder="Buscar jogador pelo apelido…"
          value={term}
          onChange={(event) => setTerm(event.target.value)}
          aria-label="Buscar jogadores"
        />
      </div>

      {message && <p className="form-success">{message}</p>}

      {results.length > 0 && (
        <Card header={<h2>Resultados</h2>}>
          <ul className="item-list">
            {results.map((player) => (
              <li key={player.id}>
                <span className={`player-dot ${player.online ? 'online' : ''}`} />
                <Button asAnchor href={`/jogadores/${player.id}`} variant="link" onClick={() => navigate(`/jogadores/${player.id}`)}>
                  {player.nickname}
                </Button>
                <small>{player.bio || 'sem bio'}</small>
              </li>
            ))}
          </ul>
        </Card>
      )}

      <Card header={<h2>Jogadores da rede ({network.length})</h2>}>
        <p className="muted small">Abra um perfil para conhecer a pessoa antes de enviar o pedido de amizade.</p>
        {network.length === 0 ? (
          <p className="muted">Ninguém na rede ainda.</p>
        ) : (
          <ul className="item-list">
            {network
              .filter((player) => !term.trim() || (player.nickname ?? '').toLowerCase().includes(term.trim().toLowerCase()))
              .map((player) => (
                <li key={player.id}>
                  <Button variant="ghost" onClick={() => navigate(`/jogadores/${player.id}`)}>
                    <span className="network-avatar">
                      {player.avatar ? <AvatarPreview look={player.avatar} size={72} /> : <div className="avatar-placeholder" style={{ width: 72, height: 90 }} />}
                      <span className={`player-dot ${player.online ? 'online' : ''}`} />
                    </span>
                    <strong>{player.nickname}</strong>
                    <small>{player.bio ? player.bio.slice(0, 60) : 'sem bio'}</small>
                  </Button>
                </li>
              ))}
          </ul>
        )}
      </Card>

      <div className="split-columns">
        <Card header={<h2>Pedidos recebidos ({incoming.length})</h2>}>
          {incoming.length === 0 && <p className="muted">Nenhum pedido pendente.</p>}
          <ul className="item-list">
            {incoming.map((request) => (
              <li key={request.id} className="card">
                <div>
                  <Link to={`/jogadores/${request.fromId}`} className="btn--link">
                    {request.fromName}
                  </Link>
                  {request.message && <p className="request-message">“{request.message}”</p>}
                </div>
                <div className="form-actions">
                  <Button variant="primary" size="small" onClick={() => void respond(request, 'accept')} disabled={busy}>
                    ACEITAR
                  </Button>
                  <Button variant="ghost" size="small" onClick={() => void respond(request, 'decline')} disabled={busy}>
                    Recusar
                  </Button>
                </div>
              </li>
            ))}
          </ul>
        </Card>

        <Card header={<h2>Pedidos enviados ({outgoing.length})</h2>}>
          {outgoing.length === 0 && <p className="muted">Nenhum pedido aguardando resposta.</p>}
          <ul className="item-list">
            {outgoing.map((request) => (
              <li key={request.id} className="card">
                <div>
                  <Link to={`/jogadores/${request.toId}`} className="btn--link">
                    {request.toName}
                  </Link>
                  {request.message && <p className="request-message">“{request.message}”</p>}
                  <small className="muted">aguardando resposta</small>
                </div>
                <Button variant="ghost" size="small" onClick={() => void respond(request, 'cancel')} disabled={busy}>
                  Cancelar
                </Button>
              </li>
            ))}
          </ul>
        </Card>
      </div>

      <Card header={<h2>Seus amigos ({friends.length})</h2>}>
        {friends.length === 0 ? (
          <p className="muted">Sem amigos ainda — conheça alguém na lista da rede acima.</p>
        ) : (
          <ul className="item-list">
            {friends.map((friend) => (
              <li key={friend.id}>
                <span className="player-dot" />
                <Link to={`/jogadores/${friend.id}`} className="btn--link">
                  {friend.nickname}
                </Link>
                <small>{friend.bio || 'sem bio'}</small>
              </li>
            ))}
          </ul>
        )}
      </Card>

      <Card header={<h2>Favoritos ({favorites.length})</h2>}>
        {favorites.length === 0 ? (
          <p className="muted">Você ainda não favoritou ninguém.</p>
        ) : (
          <ul className="item-list">
            {favorites.map((player) => (
              <li key={player.id}>
                <span className={`player-dot ${player.online ? 'online' : ''}`} />
                <Link to={`/jogadores/${player.id}`} className="btn--link">
                  {player.nickname}
                </Link>
                <small>{player.online ? 'online' : 'offline'}</small>
              </li>
            ))}
          </ul>
        )}
      </Card>
    </main>
  )
}
