// Cabeçalho de página padrão: sobrancelha (eyebrow), título e lead opcional.
export interface PageHeadProps {
  eyebrow?: string
  title: string
  lead?: string
}

export function PageHead({ eyebrow, title, lead }: PageHeadProps) {
  return (
    <header className="page-head">
      {eyebrow && <p className="eyebrow">{eyebrow}</p>}
      <h1>{title}</h1>
      {lead && <p className="lead">{lead}</p>}
    </header>
  )
}
