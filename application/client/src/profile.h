// Estado mínimo do cliente: apenas a origem do servidor.
// Não guarda token, usuário, avatar ou perfil — nada é persistido em disco.
// As credenciais vêm apenas do link `loomia://` quando o jogador clica em "Jogar" no site.

#pragma once

#include <string>
#include <vector>

#include "args_parse.h"
#include "avatar.h"

namespace loomia {

struct UserInfo {
  std::string id;
  std::string firstName;
  std::string lastName;
  std::string nickname;
  std::string email;
  std::string bio;
  std::string createdAt;
};

struct AvatarInfo {
  std::string id;
  std::string name;
  Appearance look;
  bool active = false;
};

class Profile {
 public:
  bool load();
  bool save() const;

  // ---- origem do servidor ------------------------------------------------
  const std::string& origin() const { return origin_; }
  void setOrigin(const std::string& origin);

  // Caminho do arquivo de estado (apenas origem, sem credenciais).
  static std::string statePath();

 private:
  std::string origin_ = "http://127.0.0.1:8080";
};

}  // namespace loomia
