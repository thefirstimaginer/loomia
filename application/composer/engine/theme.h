// Tema visual do Loomia Composer — identidade idêntica ao loomia-studio
#pragma once

#include <SFML/Graphics.hpp>

namespace loomia::composer {

// Paleta oficial do Loomia (mesma do launcher/client)
inline constexpr sf::Color kPaper{247, 244, 236};       // --paper (fundo principal)
inline constexpr sf::Color kPanel{230, 230, 224};       // --panel (painéis/botões)
inline constexpr sf::Color kPanelSoft{255, 253, 247};   // --panel-soft (campos de input)
inline constexpr sf::Color kInk{22, 32, 44};            // --ink (texto principal, bordas)
inline constexpr sf::Color kInkSoft{76, 91, 108};       // --ink-soft (texto secundário)
inline constexpr sf::Color kLoomia{233, 181, 43};       // --loomia (amarelo destaque)
inline constexpr sf::Color kLoomiaDark{200, 147, 26};   // --loomia-dark (hover)
inline constexpr sf::Color kOk{46, 139, 87};            // --ok (sucesso/ativo)
inline constexpr sf::Color kDanger{192, 57, 43};        // --danger (erro/perigo)
inline constexpr sf::Color kPlayhead{233, 181, 43};     // cor da linha de reprodução
inline constexpr sf::Color kGridLine{200, 195, 185};    // linhas da grade (sutis)
inline constexpr sf::Color kGridBeat{180, 175, 165};    // linhas de compasso (mais fortes)
inline constexpr sf::Color kNoteFill{22, 32, 44};       // preenchimento das notas
inline constexpr sf::Color kNoteOutline{22, 32, 44};    // borda das notas
inline constexpr sf::Color kNoteHover{233, 181, 43};    // nota sob o mouse
inline constexpr sf::Color kSelection{233, 181, 43, 80}; // seleção (translúcida)

// Dimensões padrão da UI
inline constexpr float kTopBarHeight = 64.f;
inline constexpr float kLeftPanelWidth = 220.f;
inline constexpr float kBottomPanelHeight = 120.f;
inline constexpr float kBorderThickness = 2.f;
inline constexpr float kCornerRadius = 0.f;

// Tipografia
inline constexpr unsigned kFontSizeTitle = 24;
inline constexpr unsigned kFontSizeHeader = 17;
inline constexpr unsigned kFontSizeBody = 14;
inline constexpr unsigned kFontSizeSmall = 12;
inline constexpr unsigned kFontSizeTiny = 10;

// Utilitários de desenho compatíveis com SFML 3
inline sf::Color withAlpha(const sf::Color& c, uint8_t a) {
  return sf::Color(c.r, c.g, c.b, a);
}

inline void drawPanel(sf::RenderTarget& target, const sf::FloatRect& area,
                      sf::Color fill = kPanel, sf::Color outline = kInk,
                      float thickness = kBorderThickness) {
  sf::RectangleShape shape(area.size);
  shape.setPosition(area.position);
  shape.setFillColor(fill);
  shape.setOutlineThickness(thickness);
  shape.setOutlineColor(outline);
  target.draw(shape);
}

inline void drawText(sf::RenderTarget& target, const sf::Font& font,
                     const std::string& text, float x, float y,
                     unsigned size, sf::Color color = kInk) {
  sf::Text label(font, text, size);
  label.setFillColor(color);
  label.setPosition(sf::Vector2f(x, y));
  target.draw(label);
}

inline void drawButton(sf::RenderTarget& target, const sf::Font& font,
                       const sf::FloatRect& area, const std::string& label,
                       bool primary, bool hovered, bool enabled = true) {
  sf::Color fill = kPanelSoft;
  if (!enabled) fill = kPanel;
  else if (primary) fill = hovered ? kLoomiaDark : kLoomia;
  else if (hovered) fill = kInk;

  drawPanel(target, area, fill, kInk);

  sf::Text text(font, label, kFontSizeBody);
  text.setFillColor(primary ? kInk : (enabled ? kInk : kInkSoft));
  auto bounds = text.getLocalBounds();
  text.setPosition(sf::Vector2f(
    area.position.x + (area.size.x - bounds.size.x) / 2.f - bounds.position.x,
    area.position.y + (area.size.y - bounds.size.y) / 2.f - bounds.position.y
  ));
  target.draw(text);
}

// SFML 3 usa Vector2f para Rect
inline sf::FloatRect rect(float x, float y, float w, float h) {
  return sf::FloatRect(sf::Vector2f(x, y), sf::Vector2f(w, h));
}

inline std::string clip(const std::string& text, size_t max) {
  return text.size() <= max ? text : text.substr(0, max - 1) + "…";
}

// Desenha linha simples (SFML 3: usa VertexArray ou RectangleShape)
inline void drawLine(sf::RenderTarget& target, sf::Vector2f p1, sf::Vector2f p2,
                     sf::Color color, float thickness = 1.f) {
  sf::RectangleShape line(sf::Vector2f(
    std::sqrt((p2.x - p1.x) * (p2.x - p1.x) + (p2.y - p1.y) * (p2.y - p1.y)),
    thickness
  ));
  line.setPosition(p1);
  float angle = std::atan2(p2.y - p1.y, p2.x - p1.x);
  line.setRotation(sf::radians(angle));
  line.setFillColor(color);
  target.draw(line);
}

} // namespace loomia::composer