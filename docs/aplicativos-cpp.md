# Aplicativos C++ (`application/`)

Todos usam **CMake**, **C++17**, **OpenGL 3.3** e o **SFML 3 vendored em `deps/SFML`**.

## `application/client` — cliente nativo

Launcher (SFML) + jogo (OpenGL 3.3 + GLFW). Login, perfil, editor de avatar, aguarda o “Jogar” via `loomia://`.

```bash
cd application/client
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
# executável: build/loomia-client
```

Teste de formato `.loom`:
```bash
cd application/client/build && ctest
```

## `application/composer` — compositor de áudio

SFML 3 + miniaudio + TinySoundFont.

```bash
cd application/composer
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
# executável: build/loomia-composer
```

## `application/studio` — estúdio de mapas `.loom`

Reusa a engine do cliente (`engine/world.h`, `renderer.h`, `math.h`).

```bash
cd application/studio
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
# executável: build/loomia-studio
```


### Formato `.loom`

JSON legível e versionado:
```json
{
  "id": "sky-islands",
  "name": "Ilhas Flutuantes",
  "spawn": [0, 1.5, 6],
  "sky_color": [120, 170, 235],
  "blocks": [
    { "position": [0, -0.5, 0], "size": [20, 1, 20], "color": [100, 160, 60], "material": "grass", "collidable": true }
  ],
  "version": 1
}
```

## Observações de build

* O SFML deve estar em `deps/SFML` (vendored). Se o CMake não encontrar `SFMLConfig.cmake`, defina `-DSFML_DIR=<repo>/deps/SFML/lib/cmake/SFML`.
* `application/studio` depende de inclui OpenGL/SFML do sistema e pode precisar de ajustes em determinados ambientes.
