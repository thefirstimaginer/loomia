// Fonte TrueType para o jogo (OpenGL puro).
//
// Carrega a fonte Snowman.ttf via FreeType e renderiza texto como
// sprites de textura OpenGL, substituindo o LabelRenderer bitmap 5x7.
#pragma once

#include <string>
#include <unordered_map>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <glad/glad.h>

#include "math.h"

namespace loomia {

class FontRenderer {
 public:
  FontRenderer();
  ~FontRenderer();

  // Carrega o arquivo .ttf e gera as texturas dos glifos. Devolve false em caso de erro.
  bool init(std::string& error, const char* fontPath, int fontSize = 24);
  void destroy();

  // Prepara o lote para o frame.
  void begin(int viewportWidth, int viewportHeight);
  void end();

  // Desenha `text` em (x, y) — pixels de tela, origem no canto superior esquerdo.
  void drawText(float screenX, float screenY, const std::string& text, const Color3& color,
                float scale = 1.0f, float alpha = 1.0f);

  // Devolve a largura em pixels do texto renderizado com a escala dada.
  float textWidth(const std::string& text, float scale = 1.0f) const;

 private:
  struct Glyph {
    GLuint texture = 0;
    int width = 0;
    int height = 0;
    int bearingX = 0;
    int bearingY = 0;
    int advance = 0;
  };

  FT_Library ftLibrary_ = nullptr;
  FT_Face ftFace_ = nullptr;
  std::unordered_map<char, Glyph> glyphs_;
  int viewportWidth_ = 1;
  int viewportHeight_ = 1;

  GLuint vao_ = 0;
  GLuint vbo_ = 0;
  GLuint program_ = 0;
  int uniformTex_ = -1;
  int uniformColor_ = -1;
  int uniformViewport_ = -1;
  int uniformOffset_ = -1;

  bool loadGlyph(char code);
};

}  // namespace loomia
