// Página de um mundo: descrição, prévia 3D, criador, visitas, estrelas —
// além de Jogar e Reportar. Layout: thumbnail grande à esquerda + painel de
// informações à direita (estilo catálogo de jogos).
import { useCallback, useEffect, useState } from 'react'
import { AvatarPreview } from '../components/AvatarPreview'
import { RequireLogin } from '../components/RequireLogin'
import { WorldPreview } from '../WorldPreview'
import { api, type MapDetail } from '../lib/api'
import { Link, useRoute } from '../lib/router'
import { useSession } from '../lib/session'
import { Card } from '../components/ui/Card'
import { Button } from '../components/ui/Button'

export function WorldPage() {
  const { user, loading } = useSession()
  const [route] = useRoute()
  const mapId = route.name === 'world' ? route.mapId : ''

  useEffect(() => {
    document.title = 'Mundo · Loomia'
  }, [mapId])

  if (loading) return <main className="page"><p className="muted">Carregando…</p></main>
  if (!user) return <RequireLogin intention="ver este mundo" />
  return <WorldDetail mapId={mapId} />
}

function WorldDetail({ mapId }: { mapId: string }) {
  const [detail, setDetail] = useState<MapDetail | null>(null)
  const [world, setWorld] = useState<import('../lib/api').WorldMap | null>(null)
  const [error, setError] = useState<string | null>(null)
  const [launching, setLaunching] = useState(false)
  const [starring, setStarring] = useState(false)
  const [notice, setNotice] = useState<string | null>(null)
  const [reportOpen, setReportOpen] = useState(false)
  const [reportText, setReportText] = useState('')
  const [busy, setBusy] = useState(false)

  const load = useCallback(async () => {
    try {
      const [detail, world] = await Promise.all([api.mapDetail(mapId), api.map(mapId)])
      setDetail(detail)
      setWorld(world)
      setError(null)
    } catch (problem) {
      setError(problem instanceof Error ? problem.message : 'Mundo não encontrado')
    }
  }, [mapId])

  useEffect(() => {
    void load()
  }, [load])

  const play = async () => {
    setLaunching(true)
    setNotice(null)
    try {
      const result = await api.launch(mapId)
      setNotice(`${result.message}. Abrindo o cliente Loomia…`)
      window.location.href = result.launch_url
    } catch (problem) {
      setNotice(
        problem instanceof Error
          ? `${problem.message} — instale o cliente na página de Download se ainda não tiver.`
          : 'Não foi possível abrir a sala.',
      )
    } finally {
      setLaunching(false)
    }
  }

  const star = async () => {
    setStarring(true)
    try {
      const result = await api.starMap(mapId)
      setDetail((prev) => (prev ? { ...prev, stars: result.stars, starCount: prev.starCount + (result.starred ? 1 : -1) } : prev))
      setNotice(result.starred ? 'Você deu uma estrela a este mundo! ⭐' : 'Estrela removida.')
    } catch (problem) {
      setNotice(problem instanceof Error ? problem.message : 'Não foi possível avaliar.')
    } finally {
      setStarring(false)
    }
  }

  const report = async (event: React.FormEvent<HTMLFormElement>) => {
    event.preventDefault()
    setBusy(true)
    try {
      await api.report({ targetId: detail?.authorId ?? '', description: reportText.trim(), mapId })
      setNotice('Report enviado para a equipe. Obrigado!')
      setReportOpen(false)
      setReportText('')
    } catch (problem) {
      setNotice(problem instanceof Error ? problem.message : 'Não foi possível reportar.')
    } finally {
      setBusy(false)
    }
  }

  if (error && !detail) {
    return (
      <main id="not-found-page" className="page">
        <section id="gate" className="gate">
          <p className="eyebrow">404</p>
          <h1>Mundo não encontrado</h1>
          <p className="lead">{error}</p>
          <Link to="/explore" className="btn--primary btn--medium">
            ⬅ VOLTAR PARA OS MUNDOS
          </Link>
        </section>
      </main>
    )
  }
  if (!detail) return <main className="page"><p className="muted">Carregando mundo…</p></main>

  const updated = new Date(detail.updatedAt).toLocaleDateString('pt-BR')

  return (
    <main id="world-page" className="page world-page">
      <section id="world-hero" className="world-hero-row">
        {/* Thumbnail grande à esquerda */}
        <div className="world-thumb-large">
          <WorldPreview map={world} />
        </div>
        {/* Informações à direita, dentro de um card */}
        <Card id="world-info-card" header={<div className="card__header"><h2>{detail.name}</h2></div>}>
          <div className="card__body">
            <p className="eyebrow">mundo da comunidade</p>

            <div className="world-stats">
              <span className="stat-chip">👁 {detail.visits} visita{detail.visits === 1 ? '' : 's'}</span>
              <span className="stat-chip">⭐ {detail.stars} estrela{detail.stars === 1 ? '' : 's'}</span>
              <span className="stat-chip">👥 até {detail.maxPlayers} jogadores</span>
              <span className="stat-chip">🧱 {detail.blocks} blocos</span>
            </div>

            {detail.room_open && (
              <p className="pill live">● {detail.online} jogadores online agora</p>
            )}

            <div className="form-actions world-actions">
              <Button variant="primary" onClick={() => void play()} disabled={launching}>
                {launching ? 'ABRINDO SALA…' : '▶ JOGAR'}
              </Button>
              <button type="button" className="btn--ghost" onClick={() => void star()} disabled={starring}>
                {starring ? '…' : '⭐ Favoritar'}
              </button>
              <button type="button" className="btn--ghost btn--danger" onClick={() => setReportOpen((open) => !open)}>
                ⚠ Reportar mapa
              </button>
            </div>

            <p className="client-note">
              Ainda não tem o cliente?{' '}
              <Link to="/download" className="btn--subtle">Baixe aqui</Link>
            </p>

            {/* Descrição dentro do card de informações */}
            <p className="description-text">{detail.description || 'Sem descrição — entre e descubra!'}</p>
          </div>
        </Card>
      </section>

      {/* Autor / criador abaixo */}

      {/* Autor / criador abaixo */}
      <Card header={
        <div className="author-header">
          <div className="author-avatar">
            {detail.authorAvatar ? (
              <AvatarPreview look={detail.authorAvatar} size={64} />
            ) : (
              <div className="avatar-placeholder" style={{ width: 64, height: 80 }} />
            )}
          </div>
          <div className="author-meta">
            <p className="eyebrow">criado por</p>
            <h2>
              {detail.authorId ? (
                <Link to={`/jogadores/${detail.authorId}`} className="btn--link">
                  {detail.authorNickname ?? detail.author}
                </Link>
              ) : (
                detail.author
              )}
            </h2>
            <p className="muted">
              atualizado em {updated} · versão {detail.version}
            </p>
          </div>
        </div>
      } />

      {notice && <p className="form-success">{notice}</p>}

      {reportOpen && (
        <Card header={
          <div className="card__header">
            <h2>Reportar "{detail.name}"</h2>
            <Button variant="subtle" onClick={() => setReportOpen(false)}>fechar</Button>
          </div>
        }>
          <p className="muted">Descreva o problema com este mapa. A equipe recebe o report com o seu nome.</p>
          <form onSubmit={report}>
            <label className="field">
              <span>Descrição</span>
              <textarea
                value={reportText}
                minLength={10}
                maxLength={2000}
                required
                placeholder="Ex.: o mapa tem conteúdo ofensivo no spawn."
                onChange={(event) => setReportText(event.target.value)}
                style={{ minHeight: 120 }}
              />
            </label>
            <div className="form-actions">
              <Button variant="primary" size="small" type="submit" disabled={busy || reportText.trim().length < 10}>
                ENVIAR REPORT
              </Button>
            </div>
          </form>
        </Card>
      )}
    </main>
  )
}
