// Suporte: tickets para problemas da plataforma, do cliente, do jogo ou
// sugestões. O jogador acompanha o status e a resposta da equipe.

import { useCallback, useEffect, useState } from 'react'
import { RequireLogin } from '../components/RequireLogin'
import { api, type Ticket } from '../lib/api'
import { useSession } from '../lib/session'
import { PageHead } from '../components/ui/PageHead'
import { Card } from '../components/ui/Card'
import { Button } from '../components/ui/Button'

const CATEGORIES = [
  { id: 'client', label: 'Cliente / instalação' },
  { id: 'account', label: 'Minha conta' },
  { id: 'gameplay', label: 'Problema no jogo' },
  { id: 'suggestion', label: 'Sugestão' },
  { id: 'other', label: 'Outro assunto' },
]

const STATUS_LABEL: Record<Ticket['status'], string> = {
  open: 'aberto',
  reviewing: 'em análise',
  resolved: 'respondido',
  closed: 'fechado',
}

export function TicketsPage() {
  const { user, loading } = useSession()
  if (loading) return <main className="page"><p className="muted">Carregando…</p></main>
  if (!user) return <RequireLogin intention="abrir um chamado" />
  return <TicketsContent />
}

function TicketsContent() {
  const [tickets, setTickets] = useState<Ticket[]>([])
  const [category, setCategory] = useState('client')
  const [subject, setSubject] = useState('')
  const [body, setBody] = useState('')
  const [busy, setBusy] = useState(false)
  const [message, setMessage] = useState<{ kind: 'ok' | 'error'; text: string } | null>(null)

  const load = useCallback(async () => {
    try {
      setTickets((await api.myTickets()).tickets)
    } catch {
      setMessage({ kind: 'error', text: 'Não foi possível carregar seus chamados.' })
    }
  }, [])

  useEffect(() => {
    void load()
  }, [load])

  const submit = async (event: React.FormEvent) => {
    event.preventDefault()
    setBusy(true)
    setMessage(null)
    try {
      await api.createTicket({ category, subject: subject.trim(), body: body.trim() })
      setSubject('')
      setBody('')
      setMessage({ kind: 'ok', text: 'Chamado aberto! A equipe responde por aqui.' })
      await load()
    } catch (problem) {
      setMessage({ kind: 'error', text: problem instanceof Error ? problem.message : 'Falha ao enviar' })
    } finally {
      setBusy(false)
    }
  }

  return (
    <main id="tickets-page" className="page">
      <PageHead
        eyebrow="ajuda e sugestões"
        title="Suporte"
        lead="Problemas com o cliente, com a conta, com um mundo — ou ideias para o Loomia. A equipe responde aqui."
      />

      <div className="split-columns">
        <Card header={<h2>Abrir chamado</h2>}>
          <form onSubmit={(event) => void submit(event)}>
            <label className="field">
              <span>Assunto do chamado</span>
              <select value={category} onChange={(event) => setCategory(event.target.value)}>
                {CATEGORIES.map((option) => (
                  <option key={option.id} value={option.id}>
                    {option.label}
                  </option>
                ))}
              </select>
            </label>
            <label className="field">
              <span>Título</span>
              <input
                value={subject}
                maxLength={120}
                placeholder="Resuma o que aconteceu"
                onChange={(event) => setSubject(event.target.value)}
                required
                minLength={3}
              />
            </label>
            <label className="field">
              <span>Descrição</span>
              <textarea
                value={body}
                maxLength={4000}
                placeholder="Conte com detalhes: o que tentou fazer, o que apareceu na tela..."
                onChange={(event) => setBody(event.target.value)}
                required
                minLength={10}
              />
            </label>
            {message && (
              <p className={`form-${message.kind === 'ok' ? 'success' : 'error'}`}>{message.text}</p>
            )}
            <Button type="submit" disabled={busy} variant="primary">
              {busy ? 'ENVIANDO…' : 'ENVIAR CHAMADO'}
            </Button>
          </form>
        </Card>

        <Card header={<h2>Meus chamados ({tickets.length})</h2>}>
          {tickets.length === 0 && <p className="muted">Nenhum chamado ainda.</p>}
          <ul className="item-list">
            {tickets.map((ticket) => (
              <li key={ticket.id} className="card">
                <header>
                  <strong>{ticket.subject}</strong>
                  <span className={`pill ${ticket.status === 'resolved' ? 'live' : ''}`}>{STATUS_LABEL[ticket.status]}</span>
                </header>
                <p>{ticket.body}</p>
                {ticket.resolution && (
                  <div className="ticket-answer">
                    <span>Resposta da equipe</span>
                    <p>{ticket.resolution}</p>
                  </div>
                )}
                <small className="muted">{new Date(ticket.createdAt).toLocaleString('pt-BR')}</small>
              </li>
            ))}
          </ul>
        </Card>
      </div>
    </main>
  )
}
