// Container genérico de cartão, semanticamente um <section> ou <article>.
export interface CardProps extends React.HTMLAttributes<HTMLElement> {
  asArticle?: boolean
  header?: React.ReactNode
  footer?: React.ReactNode
}

export function Card({
  children,
  asArticle = false,
  header,
  footer,
  className = '',
  ...props
}: CardProps) {
  const Component = asArticle ? 'article' : 'section'
  return (
    <Component className={`card ${className}`} {...props}>
      {header && <header className="card__header">{header}</header>}
      <div className="card__body">{children}</div>
      {footer && <footer className="card__footer">{footer}</footer>}
    </Component>
  )
}
