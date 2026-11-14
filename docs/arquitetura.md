# Arquitetura do Loomia

Visão geral da estrutura da codebase (nova organização).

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

## Mapa de pastas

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

## Como o “Jogar” funciona

1. O jogador abre o cliente Loomia: aparece a janela “Cliente Loomia Pronto” e o ícone vai para a bandeja. Nesse primeiro clique o cliente registra `loomia://` — uma única vez.
2. No site (`frontend/main`) ele escolhe um mapa e clica em **Jogar**.
3. O site chama `POST /api/launch`; o master aloca uma porta, sobe uma sala Go e responde com um link `loomia://launch?server=...&token=...&map=...`.
4. O navegador abre o link; o sistema entrega ao cliente (mesma instância já aberta), que baixa o mapa e conecta na sala por UDP.
5. O cliente prevê o movimento com a mesma física do servidor e reconcilia com os snapshots.

O jogo não abre porta própria: o controlador mantém uma ponte UDP local (`127.0.0.1:7788`) e o engine fala com ela — fechando o cliente, a conexão cai.
