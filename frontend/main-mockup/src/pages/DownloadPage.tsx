// Download: cliente Loomia (.AppImage) + instruções do protocolo loomia://.

import { useEffect, useState } from 'react'
import { api } from '../lib/api'
import { Link } from '../lib/router'
import { PageHead } from '../components/ui/PageHead'
import { Card } from '../components/ui/Card'
import { Button } from '../components/ui/Button'

export function DownloadPage() {
  const [info, setInfo] = useState<{ registered: boolean; protocol: string; format: string } | null>(null)

  useEffect(() => {
    api.clientInfo().then((result) => setInfo(result)).catch(() => setInfo(null))
  }, [])

  return (
    <main id="download-page" className="page">
      <PageHead
        eyebrow="cliente oficial"
        title="Download do Loomia"
        lead="O jogo é um cliente nativo (LoomiaEngine). Baixe uma vez, abra e depois entre pelos mundos direto no site."
      />

      <ul id="download-grid" role="list">
        <li className="download-grid-item">
          <Card header={<h2>Linux x86_64 · AppImage</h2>}>
            <p className="muted">Um arquivo só, sem instalação. É o formato recomendado.</p>
            <Button asAnchor href="/api/client/download" variant="primary" className="btn--medium">
              ⬇ BAIXAR LOOMIA (.APPIMAGE)
            </Button>
            <pre className="code-block">{`chmod +x Loomia-x86_64.AppImage
./Loomia-x86_64.AppImage`}</pre>
            <p className="muted small">
              No primeiro clique o cliente mostra “Cliente Loomia Pronto”, fica na bandeja do sistema e registra o link{' '}
              <code>loomia://</code> — uma única vez.
            </p>
          </Card>
        </li>
        <li className="download-grid-item">
          <Card header={<h2>Como entrar nos mundos</h2>}>
            <ol className="steps">
              <li>Abra o <strong>AppImage</strong> uma vez (ele fica na bandeja).</li>
              <li>Aqui no site, entre na sua conta e escolha um mundo em <Link to="/explorar">Explorar Mundos</Link>.</li>
              <li>Clique em <strong>Entrar no mundo</strong> — o navegador abre o link <code>loomia://</code> e o jogo conecta na sala.</li>
            </ol>
            <p className="muted small">
              Status do protocolo nesta máquina:{' '}
              {info ? (info.registered ? 'registrado ✓' : 'não registrado (abra o AppImage uma vez)') : 'verificando…'}
            </p>
          </Card>
        </li>
        <li className="download-grid-item">
          <Card header={<h2>Requisitos</h2>}>
            <ul className="plain-list">
              <li>Linux x86_64 com X11 (ou XWayland)</li>
              <li>~200 MB de espaço em disco</li>
              <li>Conta Loomia para entrar nos mundos e publicar mapas</li>
            </ul>
            <p className="muted small">
              Outros sistemas: o engine roda em Windows/macOS, mas o instalador oficial ainda é o AppImage Linux.
            </p>
          </Card>
        </li>
      </ul>
    </main>
  )
}
