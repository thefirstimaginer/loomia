// Login: email OU apelido + senha. A sessão fica em cookie HttpOnly.

import { useState } from 'react'
import { api } from '../lib/api'
import { useSession } from '../lib/session'
import { AuthForm } from '../components/auth/AuthForm'
import { Field } from '../components/ui/Field'

export function LoginPage({ onDone }: { onDone: (path: string) => void }) {
  const { setSession } = useSession()
  const [login, setLogin] = useState('')
  const [password, setPassword] = useState('')
  const [busy, setBusy] = useState(false)
  const [error, setError] = useState<string | null>(null)

  const submit = async (event: React.FormEvent) => {
    event.preventDefault()
    setBusy(true)
    setError(null)
    try {
      const result = await api.login({ login: login.trim(), password })
      setSession(result.user, result.avatars)
      onDone(result.hasAvatar ? '/explorar' : '/boas-vindas')
    } catch (problem) {
      setError(problem instanceof Error ? problem.message : 'Não foi possível entrar.')
    } finally {
      setBusy(false)
    }
  }

  return (
    <AuthForm
      title="Entrar"
      eyebrow="bem-vindo de volta"
      muted="Use seu email ou apelido."
      fields={
        <>
          <Field
            label="Email ou apelido"
            id="login-field"
            value={login}
            onChange={(event) => setLogin(event.target.value)}
            autoComplete="username"
            autoFocus
            required
          />
          <Field
            label="Senha"
            id="password-field"
            type="password"
            value={password}
            onChange={(event) => setPassword(event.target.value)}
            autoComplete="current-password"
            required
          />
        </>
      }
      submitLabel="ENTRAR"
      submitting={busy}
      error={error}
      altText="Não tem conta?"
      altLinkLabel="Criar uma agora"
      altLinkHref="/registrar"
      onSubmit={submit}
    />
  )
}
