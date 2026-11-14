# Frontends (`frontend/`)

Dois aplicativos React + Vite, servidos pelo master server.

## `frontend/main` — site principal

Páginas:
| Rota           | Página                                                                         |
|----------------|--------------------------------------------------------------------------------|
| `/`            | landing com prévia de mundo e convite para criar conta                         |
| `/explorar`    | Explorar Mundos: busca por nome/autor/descrição e entrar (exige login)         |
| `/login`       | entrar com email ou apelido + senha                                            |
| `/registrar`   | Nome, Sobrenome, Apelido, Email, Senha, Repetir Senha                          |
| `/boas-vindas` | editor do primeiro avatar → Explorar Mundos                                    |
| `/perfil`      | conta + vários avatares (criar, editar, ativar, remover)                       |
| `/corner`      | Loomier's Corner: publicar/editar seus mundos (exige login)                    |
| `/download`    | cliente Loomia (.AppImage) e instruções do `loomia://`                         |

Build:
```bash
cd frontend/main
npm install
npm run build   # tsc -b && vite build  →  dist/
npm run dev     # vite (HMR)
npm run lint    # eslint .
```

O master server serve `frontend/main/dist` na raiz HTTP.

## `frontend/admin` — painel de administração

Frontend separado, servido pelo master em **`/admin`** (dev: porta 5174). Tema escuro próprio, noindex.

Abas: Dashboard, Jogadores, Reports, Tickets, sociais (bio, busca de jogadores).

Build:
```bash
cd frontend/admin
npm install
npm run build   # tsc -b && vite build  →  dist/
npm run dev     # vite (HMR, porta 5174)
npm run lint    # eslint .
```

Regras de moderação:
* Excluir conta: apaga o usuário, mas libera email e apelido para novo cadastro.
* Banir: bloqueia o login, derruba sessões, queima o email para sempre (tabela `bans`) e libera o apelido.
