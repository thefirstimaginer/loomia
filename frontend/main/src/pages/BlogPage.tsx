// Blog: notícias oficiais da própria plataforma Loomia.

import { useEffect, useState } from 'react'
import { api, type BlogPost } from '../lib/api'
import { PageHead } from '../components/ui/PageHead'
import { EmptyState } from '../components/ui/EmptyState'
import { Button } from '../components/ui/Button'

export function BlogPage() {
  const [posts, setPosts] = useState<BlogPost[]>([])
  const [loading, setLoading] = useState(true)
  const [open, setOpen] = useState<string | null>(null)

  useEffect(() => {
    document.title = 'Blog · Loomia'
    api
      .blogPosts()
      .then((result) => setPosts(result.posts))
      .catch(() => setPosts([]))
      .finally(() => setLoading(false))
  }, [])

  return (
    <main id="blog-page" className="page">
      <PageHead
        eyebrow="notícias da plataforma"
        title="Blog da Loomia"
        lead="Novidades, atualizações e avisos oficiais direto da equipe."
      />

      {loading ? (
        <p className="muted">Carregando notícias…</p>
      ) : posts.length === 0 ? (
        <EmptyState
          title="Nenhuma notícia ainda"
          message="A equipe publica aqui as novidades da plataforma. Volte em breve!"
          action={{ label: 'Explorar mundos enquanto isso', href: '/explore' }}
        />
      ) : (
        <ul className="item-list">
          {posts.map((post) => (
            <li key={post.id} className="card">
              <div className="card__header">
                <span className="pill">{post.tag}</span>
                <small className="muted">
                  {new Date(post.createdAt).toLocaleDateString('pt-BR')} · por {post.author}
                </small>
              </div>
              <h2>{post.title}</h2>
              <p className="lead">{post.summary}</p>
              {open === post.id ? (
                <>
                  <p className="blog-body">{post.body}</p>
                  <Button variant="subtle" onClick={() => setOpen(null)}>mostrar menos</Button>
                </>
              ) : (
                <Button variant="subtle" onClick={() => setOpen(post.id)}>ler mais →</Button>
              )}
            </li>
          ))}
        </ul>
      )}
    </main>
  )
}
