# Master Server (`server/master`)

Servidor central do Loomia em **TypeScript + Node.js + PostgreSQL**. Responsável por contas, sessões, avatares, catálogo de mapas, alocação de salas de jogo e links `loomia://`. Serve também o site (`frontend/main/dist`) e o painel admin (`frontend/admin/dist` em `/admin`).

## Build

```bash
cd server/master
npm install
npm run build        # tsc -p tsconfig.json && node scripts/copy-assets.mjs
npm start            # node dist/src/server.js
```

Scripts disponíveis:
- `npm run build` — compila TypeScript e copia assets/migrations para `dist/`
- `npm run dev` — `tsx watch src/server.ts` (recarrega em desenvolvimento)
- `npm run db:migrate` — aplica migrations
- `npm run db:setup` — cria usuário/banco `loomia` no PostgreSQL (precisa de sudo)
- `npm run seed` — popula o banco com dados iniciais
- `npm test` — build + testes de integração contra PostgreSQL real (`node --test dist/test/api.test.js`)
- `npm check` — `tsc --noEmit`

## Banco de dados

Pré-requisito: PostgreSQL 14+.

```bash
cd server/master
npm run db:setup   # cria role 'loomia' + banco 'loomia' (pede senha do sudo)
```

Ou manualmente:
```bash
sudo -u postgres createuser --login --pwprompt loomia
sudo -u postgres createdb --owner=loomia loomia
```

Conexão padrão: `postgresql://loomia:loomia@127.0.0.1:5432/loomia`.

Se der "password authentication failed for user loomia", o usuário/banco ainda não existem ou a senha do `DATABASE_URL` difere. Rode `npm run db:setup` e use a mesma senha no `DATABASE_URL`.

## Variáveis de ambiente

| Variável                         | Padrão                                          | Descrição                              |
|----------------------------------|-------------------------------------------------|----------------------------------------|
| `DATABASE_URL`                   | `postgresql://loomia:loomia@127.0.0.1:5432/loomia` | conexão do PostgreSQL                  |
| `LOOMIA_PORT` / `LOOMIA_HOST`    | `8080` / `127.0.0.1`                            | HTTP do master/site                    |
| `LOOMIA_BIND`                    | `127.0.0.1`                                     | interface de escuta do HTTP            |
| `LOOMIA_WORLDS_DIR`              | `server/data/worlds`                            | arquivos `.loom`                       |
| `LOOMIA_FRONTEND_DIR`            | `../frontend/main/dist`                         | site compilado                         |
| `LOOMIA_GAMESERVER_BIN`          | `../server/game/loomia-gameserver`              | binário da sala (sem ele usa `go run`) |
| `LOOMIA_GAMESERVER_PUBLIC_HOST`  | `127.0.0.1`                                     | host que o cliente recebe no link      |
| `LOOMIA_GAMESERVER_PORT_MIN/MAX` | `7800` / `7899`                                 | faixa de portas das salas              |
| `LOOMIA_ROOM_SECRET`             | `loomia-dev-secret`                             | autentica a sala nos endpoints internos|
| `LOOMIA_TCP`                     | desligado                                       | modo TCP da sala (só diagnóstico/testes)|
| `LOOMIA_ADMIN_EMAILS`            | vazio                                           | emails (vírgula) promovidos a admin    |
| `LOOMIA_ADMIN_ORIGINS`           | próprio master + `:5174`                        | origens extras aceitas pelo painel     |
| `LOOMIA_LIMIT_REGISTER/LOGIN`    | `10` / `20` por minuto                          | limite de tentativas por IP            |

## Segurança
* Senhas: **scrypt** (N=2^15, r=8, p=1) com salt aleatório e comparação em tempo constante (`server/master/src/auth/password.ts`). Nunca devolvidas pela API.
* Sessões: token aleatório em cookie **HttpOnly** (SameSite=Lax); o banco guarda só o SHA-256 do token, validade de 30 dias, logout revoga.
* Login inválido responde sempre “email/apelido ou senha inválidos” e compara contra um hash falso quando a conta não existe (não vaza quais emails existem).
* Rate limit por IP em registro, login e lançamento de sala.
* A API `/api/admin/*` exige `role = admin` e valida a origem. Emails de `LOOMIA_ADMIN_EMAILS` são promovidos automaticamente no cadastro/login.

## Testes

Testes de integração contra um PostgreSQL real:

```bash
cd server/master
DATABASE_URL=postgresql://loomia:loomia@127.0.0.1:5432/loomia npm test
```

Cada execução cria um banco temporário próprio (`loomia_test_<pid>`) e o derruba ao final. Sem `DATABASE_URL` (ou banco inacessível), os testes são pulados.
