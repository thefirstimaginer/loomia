// Formulário de autenticação compartilhado (login / registro).
// Estrutura semântica: <form> com <fieldset>, labels associados e mensagens de erro.
import { Link } from '../../lib/router'
import { Button } from '../ui/Button'

interface AuthFormProps {
  title: string
  eyebrow: string
  muted: string
  fields: React.ReactNode
  submitLabel: string
  submitting: boolean
  error?: string | null
  altText: string
  altLinkLabel: string
  altLinkHref: string
  onSubmit: (event: React.FormEvent) => void
}

export function AuthForm({
  title,
  eyebrow,
  muted,
  fields,
  submitLabel,
  submitting,
  error,
  altText,
  altLinkLabel,
  altLinkHref,
  onSubmit,
}: AuthFormProps) {
  return (
    <main id="auth-page" className="page">
      <section id="auth-card" className="card">
        <header id="auth-card__head" className="page-head">
          <p className="eyebrow">{eyebrow}</p>
          <h1>{title}</h1>
          <p className="muted">{muted}</p>
        </header>
        <form id="auth-form" onSubmit={onSubmit} className="auth-form" noValidate>
          <fieldset>
            {fields}
            {error && <p className="form-error">{error}</p>}
            <Button type="submit" disabled={submitting} variant="primary" className="span-2">
              {submitting ? 'PROCESSANDO…' : submitLabel}
            </Button>
          </fieldset>
        </form>
        <p className="auth-alt">
          {altText} <Link to={altLinkHref}>{altLinkLabel}</Link>
        </p>
      </section>
    </main>
  )
}
