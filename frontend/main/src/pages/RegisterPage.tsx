// Registrar: Nome, Sobrenome, Apelido, Email, Senha, Repetir Senha.
//
// O editor do PRIMEIRO avatar não fica aqui: depois do cadastro o jogador vai
// para a página de boas-vindas, que mostra o editor e então leva aos mundos.

import { useState } from 'react'
import { api } from '../lib/api'
import { useSession } from '../lib/session'
import { AuthForm } from '../components/auth/AuthForm'
import { Field } from '../components/ui/Field'

interface Fields {
  firstName: string
  lastName: string
  nickname: string
  email: string
  password: string
  passwordConfirm: string
}

const EMPTY: Fields = { firstName: '', lastName: '', nickname: '', email: '', password: '', passwordConfirm: '' }

export function RegisterPage({ onDone }: { onDone: (path: string) => void }) {
  const { setSession } = useSession()
  const [fields, setFields] = useState<Fields>(EMPTY)
  const [busy, setBusy] = useState(false)
  const [error, setError] = useState<string | null>(null)

  const update = (key: keyof Fields) => (event: React.ChangeEvent<HTMLInputElement>) =>
    setFields((current) => ({ ...current, [key]: event.target.value }))

  const submit = async (event: React.FormEvent) => {
    event.preventDefault()
    setBusy(true)
    setError(null)
    try {
      const result = await api.register({
        firstName: fields.firstName.trim(),
        lastName: fields.lastName.trim(),
        nickname: fields.nickname.trim(),
        email: fields.email.trim(),
        password: fields.password,
        passwordConfirm: fields.passwordConfirm,
      })
      setSession(result.user, [])
      onDone('/boas-vindas')
    } catch (problem) {
      setError(problem instanceof Error ? problem.message : 'Não foi possível criar a conta.')
    } finally {
      setBusy(false)
    }
  }

  return (
    <AuthForm
      title="Criar conta"
      eyebrow="nova conta"
      muted="Depois do cadastro você monta seu primeiro avatar em segundos — e já vai direto para os mundos."
      fields={
        <>
          <Field
            label="Nome"
            id="first-name"
            value={fields.firstName}
            onChange={update('firstName')}
            autoComplete="given-name"
            required
          />
          <Field
            label="Sobrenome"
            id="last-name"
            value={fields.lastName}
            onChange={update('lastName')}
            autoComplete="family-name"
            required
          />
          <Field
            label="Apelido"
            id="nickname"
            value={fields.nickname}
            onChange={update('nickname')}
            autoComplete="nickname"
            minLength={3}
            maxLength={20}
            pattern="[\w.\-]{3,20}"
            title="3 a 20 caracteres: letras, números, ponto, hífen e _"
            required
          />
          <Field
            label="Email"
            id="email"
            type="email"
            value={fields.email}
            onChange={update('email')}
            autoComplete="email"
            required
          />
          <Field
            label="Senha"
            id="password"
            type="password"
            value={fields.password}
            onChange={update('password')}
            autoComplete="new-password"
            minLength={8}
            required
          />
          <Field
            label="Repetir senha"
            id="password-confirm"
            type="password"
            value={fields.passwordConfirm}
            onChange={update('passwordConfirm')}
            autoComplete="new-password"
            minLength={8}
            required
          />
        </>
      }
      submitLabel="CRIAR CONTA E ESCOLHER AVATAR"
      submitting={busy}
      error={error}
      altText="Já tem conta?"
      altLinkLabel="Entrar"
      altLinkHref="/login"
      onSubmit={submit}
    />
  )
}
