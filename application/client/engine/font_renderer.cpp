#include "font_renderer.h"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <glad/glad.h>

#include <cstdio>
#include <cstring>
#include <vector>

namespace loomia {

FontRenderer::FontRenderer() = default;

FontRenderer::~FontRenderer() {
  destroy();
}

bool FontRenderer::init(std::string& error, const char* fontPath, int fontSize) {
  if (FT_Init_FreeType(&ftLibrary_)) {
    error = "não consegui inicializar o FreeType";
    return false;
  }

  if (FT_New_Face(ftLibrary_, fontPath, 0, &ftFace_)) {
    error = std::string("não consegui carregar a fonte: ") + fontPath;
    return false;
  }

  FT_Set_Pixel_Sizes(ftFace_, 0, fontSize);

  const char* vsSource =
      "#version 330 core\n"
      "layout(location = 0) in vec2 aPosition;\n"
      "layout(location = 1) in vec2 aTexCoord;\n"
      "uniform vec2 uViewport;\n"
      "uniform vec2 uOffset;\n"
      "out vec2 vTexCoord;\n"
      "void main() {\n"
      "  vec2 screen = aPosition + uOffset;\n"
      "  vec2 ndc = vec2(screen.x / uViewport.x * 2.0 - 1.0,\n"
      "                  1.0 - screen.y / uViewport.y * 2.0);\n"
      "  gl_Position = vec4(ndc, 0.0, 1.0);\n"
      "  vTexCoord = aTexCoord;\n"
      "}\n";

  const char* fsSource =
      "#version 330 core\n"
      "in vec2 vTexCoord;\n"
      "uniform sampler2D uTex;\n"
      "uniform vec4 uColor;\n"
      "out vec4 fragColor;\n"
      "void main() {\n"
      "  vec4 tex = texture(uTex, vTexCoord);\n"
      "  fragColor = vec4(uColor.rgb, tex.a * uColor.a);\n"
      "}\n";

  program_ = glCreateProgram();

  GLuint vsId = glCreateShader(GL_VERTEX_SHADER);
  glShaderSource(vsId, 1, &vsSource, nullptr);
  glCompileShader(vsId);

  GLuint fsId = glCreateShader(GL_FRAGMENT_SHADER);
  glShaderSource(fsId, 1, &fsSource, nullptr);
  glCompileShader(fsId);

  glAttachShader(program_, vsId);
  glAttachShader(program_, fsId);
  glLinkProgram(program_);

  glDeleteShader(vsId);
  glDeleteShader(fsId);

  uniformTex_ = glGetUniformLocation(program_, "uTex");
  uniformColor_ = glGetUniformLocation(program_, "uColor");
  uniformViewport_ = glGetUniformLocation(program_, "uViewport");
  uniformOffset_ = glGetUniformLocation(program_, "uOffset");

  glGenVertexArrays(1, &vao_);
  glGenBuffers(1, &vbo_);

  return true;
}

void FontRenderer::destroy() {
  for (auto& [code, glyph] : glyphs_) {
    if (glyph.texture) glDeleteTextures(1, &glyph.texture);
  }
  glyphs_.clear();
  if (vao_) glDeleteVertexArrays(1, &vao_);
  if (vbo_) glDeleteBuffers(1, &vbo_);
  if (program_) glDeleteProgram(program_);
  if (ftFace_) FT_Done_Face(ftFace_);
  if (ftLibrary_) FT_Done_FreeType(ftLibrary_);
}

bool FontRenderer::loadGlyph(char code) {
  if (glyphs_.count(code)) return true;

  FT_UInt glyphIndex = FT_Get_Char_Index(ftFace_, code);
  if (glyphIndex == 0) return false;

  FT_GlyphSlot slot = ftFace_->glyph;
  if (FT_Load_Glyph(ftFace_, glyphIndex, FT_LOAD_RENDER)) return false;

  FT_Bitmap& bitmap = slot->bitmap;

  if (bitmap.width == 0 || bitmap.rows == 0) {
    Glyph g;
    g.texture = 0;
    g.width = 0;
    g.height = 0;
    g.bearingX = slot->bitmap_left;
    g.bearingY = slot->bitmap_top;
    g.advance = slot->advance.x >> 6;
    glyphs_[code] = g;
    return true;
  }

  GLuint tex = 0;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  std::vector<unsigned char> rgba(bitmap.width * bitmap.rows * 4);
  for (int i = 0; i < bitmap.rows; ++i) {
    for (int j = 0; j < bitmap.width; ++j) {
      unsigned char alpha = bitmap.buffer[i * bitmap.pitch + j];
      size_t idx = (i * bitmap.width + j) * 4;
      rgba[idx] = 255;
      rgba[idx + 1] = 255;
      rgba[idx + 2] = 255;
      rgba[idx + 3] = alpha;
    }
  }

  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, bitmap.width, bitmap.rows, 0,
               GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
  glBindTexture(GL_TEXTURE_2D, 0);

  Glyph g;
  g.texture = tex;
  g.width = bitmap.width;
  g.height = bitmap.rows;
  g.bearingX = slot->bitmap_left;
  g.bearingY = slot->bitmap_top;
  g.advance = slot->advance.x >> 6;
  glyphs_[code] = g;
  return true;
}

float FontRenderer::textWidth(const std::string& text, float scale) const {
  float width = 0;
  for (char c : text) {
    auto it = glyphs_.find(c);
    if (it != glyphs_.end()) {
      width += it->second.advance * scale;
    } else {
      width += 10 * scale;
    }
  }
  return width;
}

void FontRenderer::begin(int viewportWidth, int viewportHeight) {
  viewportWidth_ = viewportWidth;
  viewportHeight_ = viewportHeight;
  if (!program_) return;

  glUseProgram(program_);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glDisable(GL_DEPTH_TEST);

  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 4, nullptr);

  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 4,
                        reinterpret_cast<void*>(sizeof(float) * 2));

  glUniform1i(uniformTex_, 0);
  glUniform2f(uniformViewport_, static_cast<float>(viewportWidth_),
              static_cast<float>(viewportHeight_));
}

void FontRenderer::end() {
  glBindVertexArray(0);
  glDisable(GL_BLEND);
  glEnable(GL_DEPTH_TEST);
  glUseProgram(0);
}

void FontRenderer::drawText(float screenX, float screenY, const std::string& text,
                            const Color3& color, float scale, float alpha) {
  if (!program_ || text.empty()) return;

  glActiveTexture(GL_TEXTURE0);

  float cursorX = screenX;
  float cursorY = screenY;

  std::vector<float> verts;

  for (char c : text) {
    loadGlyph(c);
    auto it = glyphs_.find(c);
    if (it == glyphs_.end()) continue;

    const Glyph& g = it->second;
    if (g.width == 0 || g.height == 0) {
      cursorX += g.advance * scale;
      continue;
    }

    glBindTexture(GL_TEXTURE_2D, g.texture);

    float gx = cursorX + g.bearingX * scale;
    float gy = screenY - g.height * scale;
    float gw = g.width * scale;
    float gh = g.height * scale;

    // GL_TRIANGLE_STRIP: v0, v1, v2, v3
    // Triangle 1: v0, v1, v2  → bottom-left, top-left, bottom-right
    // Triangle 2: v1, v2, v3  → top-left, bottom-right, top-right
    //
    // Texture coords: Y=0 at top, Y=1 at bottom (OpenGL convention)
    // Since screenY is top-left origin:
    //   top-left    → (0, 0)
    //   bottom-left → (0, 1)
    //   top-right   → (1, 0)
    //   bottom-right→ (1, 1)
    verts.push_back(gx);         // v0: bottom-left
    verts.push_back(gy + gh);
    verts.push_back(0.0f);
    verts.push_back(1.0f);

    verts.push_back(gx);         // v1: top-left
    verts.push_back(gy);
    verts.push_back(0.0f);
    verts.push_back(0.0f);

    verts.push_back(gx + gw);    // v2: bottom-right
    verts.push_back(gy + gh);
    verts.push_back(1.0f);
    verts.push_back(1.0f);

    verts.push_back(gx + gw);    // v3: top-right
    verts.push_back(gy);
    verts.push_back(1.0f);
    verts.push_back(0.0f);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(),
                 GL_DYNAMIC_DRAW);

    glUniform4f(uniformColor_, color.rf(), color.gf(), color.bf(), alpha);

    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    verts.clear();
    cursorX += g.advance * scale;
  }
}

}  // namespace loomia
