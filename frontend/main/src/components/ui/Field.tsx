// Campo de formulário com label associado semanticamente (htmlFor + id).
export interface FieldProps extends React.InputHTMLAttributes<HTMLInputElement> {
  label: string
  id?: string
  error?: string
  hint?: string
}

export function Field({
  label,
  id,
  error,
  hint,
  className = '',
  ...props
}: FieldProps) {
  const fieldId = id || label.toLowerCase().replace(/\s+/g, '-')
  return (
    <div className={`field ${error ? 'field--error' : ''} ${className}`}>
      <label htmlFor={fieldId} className="field__label">
        {label}
      </label>
      <input id={fieldId} className={`field__input ${error ? 'field__input--error' : ''}`} {...props} />
      {error && <p className="field__error">{error}</p>}
      {hint && <p className="field__hint">{hint}</p>}
    </div>
  )
}

// Campo de textarea com label associado.
export interface TextAreaProps extends React.TextareaHTMLAttributes<HTMLTextAreaElement> {
  label: string
  id?: string
  error?: string
  hint?: string
}

export function TextArea({
  label,
  id,
  error,
  hint,
  className = '',
  ...props
}: TextAreaProps) {
  const fieldId = id || label.toLowerCase().replace(/\s+/g, '-')
  return (
    <div className={`field ${error ? 'field--error' : ''} ${className}`}>
      <label htmlFor={fieldId} className="field__label">
        {label}
      </label>
      <textarea id={fieldId} className={`field__textarea ${error ? 'field__textarea--error' : ''}`} {...props} />
      {error && <p className="field__error">{error}</p>}
      {hint && <p className="field__hint">{hint}</p>}
    </div>
  )
}
