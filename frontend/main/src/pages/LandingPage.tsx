// Landing: apresenta o Loomia com hero, login ao lado e lista de mundos abaixo.
// Estrutura semântica: main > section (hero) + section (worlds catalogue).
import { useEffect, useState } from 'react'
import { api, type MapInfo } from '../lib/api'
import { Link } from '../lib/router'
import { useSession } from '../lib/session'
import { Captcha, useCaptcha } from '../components/Captcha'
import { Button } from '../components/ui/Button'
import { Field } from '../components/ui/Field'

export function LandingPage() {
  useSession()
  const [maps, setMaps] = useState<MapInfo[]>([])

  // Login local da landing
  const [login, setLogin] = useState('')
  const [password, setPassword] = useState('')
  const [captchaValue, setCaptchaValue] = useState('')
  const [loginError, setLoginError] = useState<string | null>(null)
  const [loginBusy, setLoginBusy] = useState(false)
  const { challenge, loading: captchaLoading, refresh: refreshCaptcha } = useCaptcha()

  useEffect(() => {
    api.maps().then(setMaps).catch(() => setMaps([]))
  }, [])

  const handleLogin = async (event: React.FormEvent) => {
    event.preventDefault()
    setLoginError(null)
    setLoginBusy(true)
    try {
      await api.login({ login: login.trim(), password })
      window.location.reload()
    } catch (problem) {
      setLoginError(problem instanceof Error ? problem.message : 'Não foi possível entrar.')
      refreshCaptcha()
      setCaptchaValue('')
    } finally {
      setLoginBusy(false)
    }
  }

  return (
    <main id="landing">
      {/* Hero unificado: título + descrição + features + CTA num único card */}
      <section id="landing-hero">
        <article className="card">
          <div className="hero-head">
            <h1>Loomia, !</h1>
            <p className="lead">Loomia é um mundo virtual gratuito onde você constrói seu próprio lugar
               com blocos, conhece novos amigos online e batalha nas Arenas de Tijolo. Crie cidades, 
               veículos, cenários e armadilhas com milhares de blocos virtuais.</p>
          </div>

          <div className="hero-features">
            <div className="hero-feature">
              <span className="hero-icon" aria-hidden="true">🏗️</span>
              <div>
                <strong>Construa seu mundo</strong>
                <p>Crie construções, veículos, cenários, armadilhas e tudo o que sua mente mandar, 
                  com blocos virtuais</p>
              </div>
            </div>
            <div className="hero-feature">
              <span className="hero-icon" aria-hidden="true">👥</span>
              <div>
                <strong>Conheça pessoas online</strong>
                <p>Visite os mundos de outras pessoas ou de seus amigos, conversem em um mundo 
                  3d e construam juntos!</p>
              </div>
            </div>
            <div className="hero-feature">
              <span className="hero-icon" aria-hidden="true">⚔️</span>
              <div>
                <strong>Batalhe nas Ligas!</strong>
                <p>Play with the slingshot, rocket, or other brick battle tools.</p>
                <p>As ligas é um sistema onde você ganha prêmios e privilégios com base em seu nível.</p>
              </div>
            </div>
          </div>

          <div className="hero-cta">
            <Button asAnchor href="/download" variant="primary" className="btn--medium">
              ⬇ Baixar e Jogar!
            </Button>
            <p className="hero-works">Funciona no Linux, macOS e Windows!</p>
          </div>
        </article>

        {/* Login ao lado do hero */}
        <aside className="card">
        <form id="login-form" onSubmit={handleLogin} aria-label="Login do membro">
          <legend>Login de Membro</legend>
          <Field
            label="Apelido"
            id="login-field"
            value={login}
            onChange={(event: React.ChangeEvent<HTMLInputElement>) => setLogin(event.target.value)}
            autoComplete="username"
            autoFocus
            required
          />
          <Field
            label="Senha"
            id="password-field"
            type="password"
            value={password}
            onChange={(event: React.ChangeEvent<HTMLInputElement>) => setPassword(event.target.value)}
            autoComplete="current-password"
            required
          />
          <Captcha
            challenge={challenge}
            value={captchaValue}
            onChange={setCaptchaValue}
            onRefresh={refreshCaptcha}
          />
          {loginError && <p className="form-error">{loginError}</p>}
          <Button type="submit" disabled={loginBusy || captchaLoading} variant="primary">
            {loginBusy ? 'Entrando…' : 'Login'}
          </Button>
          <p className="muted small" style={{ textAlign: 'center' }}>
            <Link to="/registrar" className="ghost-link">Esqueceu a senha?</Link>
          </p>
        </form>
      </aside>
      </section>

      {/* Catálogo de mundos - page head ao lado dos cards */}
      <section className="card" aria-label="Mundos em destaque">
        <div className="worlds-header-row">
          <header className="page-head">
            <h2>Explore Mundos!</h2>
            <p className="lead">Dê uma olhada no que a comunidade está fazendo.</p>
          </header>
          <div className="carousel-viewport">
            <ul
              id="worlds-grid"
              className="carousel-track"
              role="list"
            >
              {maps.length === 0 ? (
                <li>
                  <p className="muted">Nenhum mundo publicado ainda.</p>
                </li>
              ) : (
                <>
                  {maps.map((map) => (
                    <li key={map.id} className="world-grid-item">
                      <Link to="/explore" className="world-link" aria-label={`Abrir ${map.name}`}>
                        <div className="world-thumb">
                          <div className="thumb-placeholder" aria-hidden="true">{map.name[0]}</div>
                        </div>
                        <div className="world-info">
                          <strong>{map.name}</strong>
                          <small>{map.author} · {map.blocks} blocos</small>
                        </div>
                      </Link>
                    </li>
                  ))}
                  {maps.map((map) => (
                    <li key={map.id + '-copy'} className="world-grid-item">
                      <Link to="/explore" className="world-link" aria-label={`Abrir ${map.name}`}>
                        <div className="world-thumb">
                          <div className="thumb-placeholder" aria-hidden="true">{map.name[0]}</div>
                        </div>
                        <div className="world-info">
                          <strong>{map.name}</strong>
                          <small>{map.author} · {map.blocks} blocos</small>
                        </div>
                      </Link>
                    </li>
                  ))}
                </>
              )}
            </ul>
          </div>
        </div>
      </section>
    </main>
  )
}
