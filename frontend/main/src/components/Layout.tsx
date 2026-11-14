// Cabeçalho + rodapé compartilhados por todas as páginas.
// Estrutura:
//   <header>
//     <div id="top-bar"> logo + usuário </div>
//     <nav id="nav"> links de navegação </nav>
//   </header>

import { useSession } from '../lib/session'
import { Link, useRoute } from '../lib/router'
import alphalogo from "../assets/logoalpha.png";

export function SiteHeader() {
  const { user, activeAvatar, loading } = useSession()
  const [route] = useRoute()

  return (
    <header id="header">
      {/* Top card: logo + usuário (banner no futuro) */}
      <div id="top-bar">
        <Link id="brand" to="/" aria-label="Página inicial Loomia">
          <img src={alphalogo} alt="The Loomia Logo!" />
        </Link>
        <div id="user-area" aria-label="Usuário">
          {loading ? (
            <span className="status-meta" aria-live="polite">carregando…</span>
          ) : user ? (
            <Link to="/perfil" className="profile-chip" aria-label="Perfil de {user.nickname}">
              <span className="profile-dot" aria-hidden="true" />
              {user.nickname}
              {activeAvatar && <small>{activeAvatar.name}</small>}
            </Link>
          ) : (
            <>
              <Link to="/login" className="ghost-link">Entrar</Link>
              <Link to="/registrar" className="mini-cta">Criar conta</Link>
            </>
          )}
        </div>
      </div>

      {/* Barra de navegação */}
      <nav id="nav" aria-label="Navegação principal">
        <Link to="/explore" className={route.name === 'explore' || route.name === 'world' ? 'active' : ''} aria-current={route.name === 'explore' || route.name === 'world' ? 'page' : undefined}>
          Mundos
        </Link>
        <Link to="/catalog" className={route.name === 'catalog' ? 'active' : ''} aria-current={route.name === 'catalog' ? 'page' : undefined}>
          Catálogo
        </Link>
        {user && (
          <Link to="/amigos" className={route.name === 'friends' ? 'active' : ''} aria-current={route.name === 'friends' ? 'page' : undefined}>
            Amigos
          </Link>
        )}
        <Link to="/club" className={route.name === 'club' ? 'active' : ''} aria-current={route.name === 'club' ? 'page' : undefined}>
          Loomier&apos;s Club
        </Link>
        <Link to="/forum" className={route.name === 'forum' ? 'active' : ''} aria-current={route.name === 'forum' ? 'page' : undefined}>
          Fórum
        </Link>
        <Link to="/blog" className={route.name === 'blog' ? 'active' : ''} aria-current={route.name === 'blog' ? 'page' : undefined}>
          Blog
        </Link>
        {user && (
          <Link to="/tickets" className={route.name === 'tickets' ? 'active' : ''} aria-current={route.name === 'tickets' ? 'page' : undefined}>
            Suporte
          </Link>
        )}
        <Link to="/download" className={route.name === 'download' ? 'active' : ''} aria-current={route.name === 'download' ? 'page' : undefined}>
          Download
        </Link>
      </nav>
    </header>
  )
}

export function SiteFooter() {
  return (
    <footer id="footer">
      <p id="footer-copy">&#x1F12F; 2026 Loomia (Alpha) — criar · jogar · enviar!</p>
      <nav id="footer-nav" aria-label="Links do rodapé">
        <Link to="/download">Sobre a Loomia!</Link>
        <Link to="/download">Privacidade</Link>
        <Link to="/download">Termos</Link>
        <Link to="/download">Download</Link>
      </nav>
    </footer>
  )
}
