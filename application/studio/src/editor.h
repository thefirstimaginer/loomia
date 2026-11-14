// Definição completa do EditorApp — compartilhada pelos módulos do studio.
//
// O código é dividido por responsabilidade:
//   editor.cpp        — init da janela, loop principal, picking de blocos
//   editor_ui.cpp     — welcome screen, toolbar, menus, status, modal
//   editor_gizmo.cpp  — minicubos de face: picking e arrasto (move/escala)
//   editor_actions.cpp— arquivos (abrir/salvar/recentes/renomear), undo/redo,
//                       seleção (simples e múltipla), ações de edição
//

#include "math.h"
#include <string>
#include <vector>
#include "renderer.h"
namespace loomia {

// Result types for editor operations
enum class EditorResult { Quit, OpenAgain };

// Estrutura de overlay 2D
struct UiOverlay {
  unsigned int vao = 0, vbo = 0;
  ShaderProgram shader;
  std::vector<float> verts;  // x,y,r,g,b,a por vértice
  int width = 1440, height = 860;
  bool ready = false;

  bool init(std::string& error);
  void destroy();
  void tri(float x0, float y0, float x1, float y1, float x2, float y2, float r, float g, float b, float a = 1.0f);
  void rect(float x, float y, float w, float h, float r, float g, float b, float a = 1.0f);
  void frame(float x, float y, float w, float h, float t, float r, float g, float b, float a = 1.0f);
  void text(const std::string& str, float x, float y, float cell, float r, float g, float b, float a = 1.0f);
  float textWidth(const std::string& str, float cell) const;
  void flush();
};

// Estrutura de hit de picking (bloco ou chão)
struct RayHit {
  bool hit = false;
  Vec3 point;
  float distance = 0;
  int blockIndex = -1;  // -1 = chão/grade
  Vec3 normal;
};

inline Vec3 sub(const Vec3& a, const Vec3& b) { return a - b; }
inline Vec3 mul(const Vec3& a, float s) { return a * s; }

}  // namespace loomia

/** Roda o app inteiro (welcome -> editor). Bloqueia até o usuário sair. */
EditorResult runStudio();

// Sobreposição 2D (rects/frame/triângulos) — desenhada sobre a cena 3D.

