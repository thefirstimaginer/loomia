// Botão semântico reutilizável.
// Renderiza <button> por padrão, ou <a> quando `href`/`asAnchor` é informado (navegação).
import { Link } from '../../lib/router'

interface ButtonPropsBase extends Omit<React.ButtonHTMLAttributes<HTMLButtonElement>, 'href'> {
  variant?: 'primary' | 'ghost' | 'danger' | 'subtle' | 'link'
  size?: 'small' | 'medium'
}

interface ButtonPropsAnchor extends ButtonPropsBase {
  asAnchor: true
  href: string
}

interface ButtonPropsButton extends ButtonPropsBase {
  asAnchor?: false
  href?: never
}

export type ButtonProps = ButtonPropsAnchor | ButtonPropsButton

export function Button({
  children,
  variant = 'primary',
  size = 'medium',
  asAnchor = false,
  href,
  className = '',
  disabled = false,
  ...props
}: ButtonProps) {
  const base = 'btn btn--' + variant + ' btn--' + size + (className ? ' ' + className : '')

  const common = {
    className: base,
    disabled,
    ...props,
  }

  if (asAnchor && href) {
    return <Link to={href} className={base}>{children}</Link>
  }

  return <button {...common}>{children}</button>
}
