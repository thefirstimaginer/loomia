// Boas-vindas: o primeiro avatar.
//
// É a página para onde o registro manda o jogador. Ao salvar o primeiro avatar,
// ele segue para Explorar Mundos (como pedido no produto).

import { useEffect, useState } from 'react'
import { AvatarEditor, type AvatarEditorValue } from '../components/AvatarEditor'
import { api, type AvatarOptions } from '../lib/api'
import { PageHead } from '../components/ui/PageHead'
import { Card } from '../components/ui/Card'

// Usuário de exemplo para o mockup (não exige login real).
const MOCK_USER = { firstName: 'Jogador', nickname: 'Jogador', lastName: '' }

export function WelcomePage({ onDone }: { onDone: (path: string) => void }) {
  const [options, setOptions] = useState<AvatarOptions | undefined>(undefined)
  const [busy, setBusy] = useState(false)
  const [error, setError] = useState<string | null>(null)

  useEffect(() => {
    api.avatarOptions().then(setOptions).catch(() => setOptions(undefined))
  }, [])

  const save = async (value: AvatarEditorValue) => {
    setBusy(true)
    setError(null)
    try {
      await api.createAvatar({ ...value, isActive: true })
      onDone('/explorar')
    } catch (problem) {
      setError(problem instanceof Error ? problem.message : 'Não foi possível salvar o avatar.')
    } finally {
      setBusy(false)
    }
  }

  return (
    <main id="welcome-page" className="page">
      <PageHead
        eyebrow="seja bem-vindo"
        title={`Olá, ${MOCK_USER.firstName}!`}
        lead="Sua conta está pronta. Monte seu <strong>primeiro avatar</strong> — você pode salvar outros depois no seu perfil."
      />

      <Card id="welcome-banner" header={<h2>Seu primeiro avatar</h2>}>
        <AvatarEditor
          options={options}
          defaultName={`Avatar de ${MOCK_USER.nickname}`}
          submitLabel="SALVAR E IR PARA OS MUNDOS"
          busy={busy}
          error={error}
          onSubmit={save}
        />
      </Card>
    </main>
  )
}
