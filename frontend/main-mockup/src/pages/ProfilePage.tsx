// Perfil: dados da conta + coleção de avatares (criar, editar, ativar, remover).

import { useEffect, useState } from 'react'
import { AvatarEditor, type AvatarEditorValue } from '../components/AvatarEditor'
import { AvatarPreview } from '../components/AvatarPreview'
import { api, type Avatar, type AvatarOptions, type User } from '../lib/api'
import { Link } from '../lib/router'
import { PageHead } from '../components/ui/PageHead'
import { Card } from '../components/ui/Card'
import { EmptyState } from '../components/ui/EmptyState'
import { Button } from '../components/ui/Button'
import { TextArea } from '../components/ui/Field'

// Usuário de exemplo para o mockup (não exige login real).
const MOCK_USER: User = {
  id: 'mock-1',
  firstName: 'Jogador',
  lastName: 'Loomia',
  nickname: 'jogador',
  email: 'jogador@loomia.mock',
  bio: '',
  role: 'player',
  status: 'online',
  createdAt: new Date().toISOString(),
  lastLoginAt: null,
  lastSeenAt: null,
}

export function ProfilePage({ onNavigate }: { onNavigate: (path: string) => void }) {
  const user = MOCK_USER
  const avatars: Avatar[] = []
  const refresh = async () => {}
  const setSession = () => {}

  return (
    <ProfileContent
      user={user}
      avatars={avatars}
      refresh={refresh}
      setSession={setSession}
      onNavigate={onNavigate}
    />
  )
}

function ProfileContent({
  user,
  avatars,
  refresh,
  setSession,
  onNavigate,
}: {
  user: User
  avatars: Avatar[]
  refresh: () => Promise<void>
  setSession: (user: User | null, avatars?: Avatar[]) => void
  onNavigate: (path: string) => void
}) {
  const [options, setOptions] = useState<AvatarOptions | undefined>(undefined)
  const [editing, setEditing] = useState<Avatar | 'new' | null>(null)
  const [busy, setBusy] = useState(false)
  const [error, setError] = useState<string | null>(null)
  const [notice, setNotice] = useState<string | null>(null)
  const [bio, setBio] = useState(user.bio ?? '')
  const [savingBio, setSavingBio] = useState(false)
  const [unread, setUnread] = useState(0)
  const [requests, setRequests] = useState(0)

  useEffect(() => {
    api.avatarOptions().then(setOptions).catch(() => setOptions(undefined))
    api.unread().then((result) => setUnread(result.unread)).catch(() => setUnread(0))
    api.friends().then((result) => setRequests(result.requests.filter((entry) => entry.direction === 'incoming' && entry.status === 'pending').length)).catch(() => setRequests(0))
  }, [])

  const active = avatars.find((avatar) => avatar.isActive) ?? avatars[0] ?? null

  const run = async (action: () => Promise<void>, successMessage: string) => {
    setBusy(true)
    setError(null)
    setNotice(null)
    try {
      await action()
      await refresh()
      setNotice(successMessage)
    } catch (problem) {
      setError(problem instanceof Error ? problem.message : 'Algo deu errado.')
    } finally {
      setBusy(false)
    }
  }

  const saveAvatar = async (value: AvatarEditorValue) => {
    if (editing === 'new') {
      await run(async () => {
        await api.createAvatar(value)
      }, 'Avatar criado.')
    } else if (editing) {
      await run(async () => {
        await api.updateAvatar(editing.id, value)
      }, 'Avatar atualizado.')
    }
    setEditing(null)
  }

  const logout = async () => {
    await api.logout().catch(() => undefined)
    setSession(null, [])
    onNavigate('/')
  }

  return (
    <main id="profile-page" className="page">
      <PageHead eyebrow="minha conta" title={`${user.firstName} ${user.lastName}`} />

      <section id="profile-head">
        <div id="profile-identity">
          {active && <AvatarPreview look={active} size={120} />}
          <div>
            <h1>{user.firstName} {user.lastName}</h1>
            <p className="muted"><strong>@{user.nickname}</strong> · {user.email}</p>
            <p className="muted small">
              Conta criada em {new Date(user.createdAt).toLocaleDateString('pt-BR')}
              {active ? ` · avatar ativo: ${active.name}` : ''}
            </p>
          </div>
        </div>
        <div id="profile-actions">
          <Link to="/explorar" className="btn--primary btn--medium">▶ EXPLORAR MUNDOS</Link>
          <Link to="/club" className="btn--ghost">Loomier's Corner</Link>
          <button type="button" className="btn--ghost btn--danger" onClick={() => void logout()}>Sair da conta</button>
        </div>
      </section>

      <Card id="avatars-card" header={<div><h2>Meus avatares</h2><p className="muted">Você pode salvar vários e escolher qual usar ao entrar nos mundos.</p></div>}>
        {notice && <p className="form-success">{notice}</p>}
        {error && <p className="form-error">{error}</p>}
        <div className="form-actions">
          <Button type="button" onClick={() => setEditing('new')} disabled={busy} variant="primary" size="small">+ NOVO AVATAR</Button>
        </div>

        <ul id="avatar-grid" role="list">
          {avatars.map((avatar) => (
            <li key={avatar.id} className={`avatar-card ${avatar.isActive ? 'active' : ''}`} aria-selected={avatar.isActive}>
              <AvatarPreview look={avatar} size={110} />
              <h3>{avatar.name}</h3>
              {avatar.isActive ? (
                <span className="pill live">em uso</span>
              ) : (
                <button type="button" className="btn--ghost btn--small" disabled={busy} onClick={() => void run(async () => {
                  await api.activateAvatar(avatar.id)
                }, `"${avatar.name}" agora é o seu avatar ativo.`)}>
                  Usar este
                </button>
              )}
              <div className="avatar-card-actions">
                <button type="button" className="btn--subtle" onClick={() => setEditing(avatar)} disabled={busy}>Editar</button>
                <button type="button" className="btn--subtle" style={{ color: 'var(--danger)' }} disabled={busy || avatars.length <= 1} title={avatars.length <= 1 ? 'Você precisa de pelo menos um avatar' : 'Remover avatar'} onClick={() => void run(async () => {
                  await api.deleteAvatar(avatar.id)
                }, `"${avatar.name}" foi removido.`)}>
                  Remover
                </button>
              </div>
            </li>
          ))}
          {avatars.length === 0 && (
            <EmptyState title="Nenhum avatar salvo" message="Crie o primeiro para poder entrar nos mundos." />
          )}
        </ul>
      </Card>

      {editing && (
        <Card id="editor-card" header={<h2>{editing === 'new' ? 'Novo avatar' : `Editando "${editing.name}"`}</h2>}>
          <AvatarEditor
            options={options}
            initial={editing === 'new' ? null : editing}
            defaultName={editing === 'new' ? `Avatar ${avatars.length + 1}` : editing.name}
            submitLabel={editing === 'new' ? 'CRIAR AVATAR' : 'SALVAR ALTERAÇÕES'}
            busy={busy}
            error={error}
            onSubmit={saveAvatar}
            onCancel={() => setEditing(null)}
          />
        </Card>
      )}

      <div className="split-columns" aria-label="Informações adicionais">
        <Card header={<h2>Sobre você</h2>}>
          <TextArea
            id="bio-field"
            label="Bio (aparece no seu perfil público)"
            value={bio}
            maxLength={500}
            placeholder="Conte um pouco sobre você e seus mundos…"
            onChange={(event) => setBio(event.target.value)}
            style={{ minHeight: 90 }}
          />
          <div className="form-actions">
            <Button disabled={savingBio || bio === (user.bio ?? '')} onClick={() => {
              setSavingBio(true)
              api.setBio(bio.trim()).then(() => setNotice('Bio atualizada.')).catch((problem) => setError(problem instanceof Error ? problem.message : 'Falha ao salvar a bio')).finally(() => setSavingBio(false))
            }}>
              {savingBio ? 'SALVANDO…' : 'SALVAR BIO'}
            </Button>
          </div>
        </Card>

        <Card header={<h2>Social</h2>}>
          <ul className="people-list">
            <li>
              <Button asAnchor href="/amigos" variant="link">Amigos e pedidos</Button>
              <small>{requests > 0 ? `${requests} pedido(s) esperando` : 'tudo em dia'}</small>
            </li>
            <li>
              <Button asAnchor href="/amigos" variant="link">Mensagens não lidas</Button>
              <small>{unread}</small>
            </li>
            <li>
              <Button asAnchor href="/tickets" variant="link">Suporte e sugestões</Button>
              <small>abrir chamado</small>
            </li>
          </ul>
        </Card>
      </div>

      <Card header={<h2>Meus mundos</h2>} footer={<p className="muted">Veja o que você publicou no Loomier's Club.</p>}>
        <Button asAnchor href="/club" variant="ghost">Abrir o Club</Button>
      </Card>
    </main>
  )
}
