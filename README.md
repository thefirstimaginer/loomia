# Loomia

Jogo online de mundos em blocos, inspirado no Roblox clássico de 2008.

```text
[ COMPUTADOR DO JOGADOR ]                     [ SERVIDOR / NUVEM ]
┌─────────────────────────┐                   ┌─────────────────────────┐
│ Cliente Loomia          │ <------ UDP ----> │ Game Server (Go)        │
│ (janela + bandeja +     │    (por sala)     │ física autoritativa     │
│  LoomiaEngine)          │                   │ snapshots a 30 Hz       │
└─────────────────────────┘                   └─────────────────────────┘
              ▲                                            ▲
       (abre via loomia://)                      (aloca e reporta)
              │                                            │
┌─────────────────────────┐                   ┌─────────────────────────┐
│ Navegador Web           │ <----- HTTP ----> │ Master Server (Node.js) │
│ (site / lobby)          │                   │ contas · catálogo       │
└─────────────────────────┘                   └─────────────────────────┘
```

## Estrutura da codebase (nova)

| Pasta                 | Linguagem              | Papel                                                        |
|-----------------------|------------------------|--------------------------------------------------------------|
| `server/master`       | TypeScript + Node.js   | Master server: API, sessões (cookie + scrypt), avatares, mapas, salas, links `loomia://`, painel admin em `/admin` |
| `server/game`         | Go                     | Sala de jogo: física, colisão, snapshots UDP a 30 Hz         |
| `server/data`         | JSON                   | mundos (`.loom`), logs, jogadores                            |
| `frontend/main`       | React + Vite           | site principal: landing, Explorar Mundos, contas, avatares, Download |
| `frontend/admin`      | React + Vite           | painel de administração (servido pelo master em `/admin`)    |
| `application/client`  | C++ (CMake, OpenGL)    | cliente nativo: launcher + jogo (OpenGL 3.3, SFML, GLFW)     |
| `application/composer`| C++ (CMake, SFML)      | compositor de áudio / música                                 |
| `application/studio`  | C++ (CMake, OpenGL)    | estúdio de mapas `.loom` (reusa engine do client)            |
| `application/studio`  | C++ (CMake, OpenGL)    | estúdio visual de mapas `.loom`                              |
| `docs/`               | —                      | documentação                                                 |
| `deps/`               | —                      | dependências vendored (SFML 3, glad)                         |
| `misc/`               | —                      | fontes e ícones                                              |

### Páginas do site (`frontend/main`)
| Rota           | Página                                                                         |
|----------------|--------------------------------------------------------------------------------|
| `/`            | landing com prévia de mundo e convite para criar conta                         |
| `/explorar`    | Explorar Mundos: busca por nome/autor/descrição e entrar (exige login)         |
| `/login`       | entrar com email ou apelido + senha                                            |
| `/registrar`   | Nome, Sobrenome, Apelido, Email, Senha, Repetir Senha                          |
| `/boas-vindas` | depois do registro: editor do primeiro avatar → Explorar Mundos                |
| `/perfil`      | conta + vários avatares (criar, editar, ativar, remover)                       |
| `/corner`      | Loomier's Corner: publicar/editar seus mundos (exige login)                    |
| `/download`    | cliente Loomia (.AppImage) e instruções do `loomia://`                         |

**Regra de acesso:** entrar em um mundo e abrir a Loomier's Corner exigem login; a landing e a lista pública servem de vitrine.

## Protocolo

Fonte única: [`docs/protocolo.md`](docs/protocolo.md). As mensagens canônicas e constantes de física estão em `server/game/protocol_golden.json`; Go e Lua têm testes que leem esse arquivo.

## Testes

```bash
# servidor de jogo (Go): compila, vet e testes
cd server/game && go vet ./... && go test ./...

# master server (Node): build, banco e testes de integração contra PostgreSQL real
cd server/master && npm run db:setup   # cria usuário/banco 'loomia' (precisa de sudo)
cd server/master && npm test           # build + node --test dist/test/api.test.js

# cliente (C++): build e teste de formato .loom
cd application/client && cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cd application/client && cmake --build build -j"$(nproc)" && cd build && ctest
```

## Rodando o master server em desenvolvimento

Pré-requisitos: PostgreSQL 14+, Node.js 20+.

```bash
cd server/master
npm install
npm run db:setup          # cria o usuário 'loomia' e o banco 'loomia'
npm run build             # tsc + copia assets para dist/
DATABASE_URL=postgresql://loomia:loomia@127.0.0.1:5432/loomia npm start
```

O master serve o site compilado em `frontend/main/dist` e o admin em `frontend/admin/dist` (em `/admin`).

### Variáveis de ambiente (master)
| Variável                         | Padrão                                          | Descrição                              |
|----------------------------------|-------------------------------------------------|----------------------------------------|
| `DATABASE_URL`                   | `postgresql://loomia:loomia@127.0.0.1:5432/loomia` | conexão do PostgreSQL                  |
| `LOOMIA_PORT` / `LOOMIA_HOST`    | `8080` / `127.0.0.1`                            | HTTP do master/site                    |
| `LOOMIA_GAMESERVER_BIN`          | `../server/game/loomia-gameserver`              | binário da sala (sem ele usa `go run`) |
| `LOOMIA_FRONTEND_DIR`            | `../frontend/main/dist`                         | site compilado                         |

## Build dos aplicativos (CMake)

Todos usam o SFML 3 vendored em `deps/SFML` e OpenGL 3.3.

```bash
# cliente
cd application/client && cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cd application/client && cmake --build build -j"$(nproc)"

# compositor
cd application/composer && cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cd application/composer && cmake --build build -j"$(nproc)"

# estúdio de mapas (aplication)
cd application/studio && cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cd application/studio && cmake --build build -j"$(nproc)"


```

## Documentação em `docs/`
- `docs/arquitetura.md` — visão geral da estrutura da codebase
- `docs/master-servidor.md` — master server: build, banco, variáveis, testes
- `docs/frontend-loomia.md` — frontends principal e admin
- `docs/aplicativos-cpp.md` — aplicativos C++ (client, composer, estúdios)
- `docs/protocolo.md` — protocolo cliente ↔ sala e constantes de física

## Segurança
* Senhas: **scrypt** (N=2^15, r=8, p=1) com salt aleatório e comparação em tempo constante.
* Sessões: token aleatório em cookie **HttpOnly** (SameSite=Lax); o banco guarda só o SHA-256 do token, validade 30 dias.
* Rate limit por IP em registro, login e lançamento de sala.
* 2FA: previsto para depois.

## Limitações conhecidas
- Bandeja: usa XEmbed (GNOME com extensão, KDE, XFCE, Cinnamon, MATE). Em desktops só-Wayland sem XWayland o ícone pode não aparecer.
- macOS/Windows: o cliente é Linux/x86_64; o registro `loomia://` precisa de `.app` (macOS) ou instalador (Windows).
- Estúdio (`application/studio`) depende de SFML/OpenGL do sistema e pode precisar de ajustes de inclui em determinados ambientes.
