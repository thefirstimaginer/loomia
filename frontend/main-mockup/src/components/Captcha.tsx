// Captcha da landing: reutiliza o mesmo padrão do painel de admin.
// O servidor gera o código + SVG distorcido; o cliente envia o que digitado.
import { api } from '../lib/api'
import { useEffect, useState } from 'react'

export interface CaptchaChallenge {
  token: string
  svg: string
}

export function useCaptcha(): {
  challenge: CaptchaChallenge | null
  loading: boolean
  refresh: () => void
} {
  const [challenge, setChallenge] = useState<CaptchaChallenge | null>(null)
  const [loading, setLoading] = useState(true)

  useEffect(() => {
    let alive = true
    setLoading(true)
    api
      .captcha()
      .then((result: { token: string; svg: string }) => {
        if (alive) setChallenge(result)
      })
      .catch(() => {
        if (alive) setChallenge(null)
      })
      .finally(() => {
        if (alive) setLoading(false)
      })
    return () => {
      alive = false
    }
  }, [])

  const refresh = () => {
    api.captcha().then(setChallenge).catch(() => setChallenge(null))
  }

  return { challenge, loading, refresh }
}

export function Captcha({
  challenge,
  value,
  onChange,
  onRefresh,
}: {
  challenge: CaptchaChallenge | null
  value: string
  onChange: (value: string) => void
  onRefresh: () => void
}) {
  return (
    <fieldset className="captcha-fieldset">
      <legend>Código de verificação</legend>
      {challenge ? (
        <figure className="captcha-figure" aria-label="Código CAPTCHA">
          <div className="captcha-canvas" dangerouslySetInnerHTML={{ __html: challenge.svg }} />
        </figure>
      ) : (
        <div className="captcha-canvas captcha-loading">carregando…</div>
      )}
      <button type="button" className="ghost-button tiny" onClick={onRefresh} title="Gerar outro código">
        ↻
      </button>
      <input
        className="captcha-input"
        id="captcha-input"
        value={value}
        maxLength={5}
        placeholder="código"
        onChange={(event) => onChange(event.target.value.toUpperCase())}
        required
        aria-describedby="captcha-hint"
      />
    </fieldset>
  )
}
