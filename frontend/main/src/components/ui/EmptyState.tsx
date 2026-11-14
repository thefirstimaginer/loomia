// Estado vazio reutilizável.
export interface EmptyStateProps {
  title: string
  message?: string
  action?: { label: string; href: string }
}

export function EmptyState({ title, message, action }: EmptyStateProps) {
  return (
    <div className="empty-state">
      <h3>{title}</h3>
      {message && <p className="muted">{message}</p>}
      {action && (
        <Link to={action.href} className="ghost-button">
          {action.label}
        </Link>
      )}
    </div>
  )
}

import { Link } from '../../lib/router'
