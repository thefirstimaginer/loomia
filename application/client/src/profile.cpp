#include "profile.h"

#include <cstdlib>
#include <fstream>
#include <sstream>

#include "json.h"

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

namespace loomia {

namespace {

std::string configDir() {
#ifdef _WIN32
  const char* appData = std::getenv("APPDATA");
  std::string base = appData ? appData : ".";
  std::string dir = base + "\\Loomia";
  _mkdir(dir.c_str());
  return dir;
#else
  const char* xdg = std::getenv("XDG_CONFIG_HOME");
  const char* home = std::getenv("HOME");
  std::string base = xdg ? xdg : (home ? std::string(home) + "/.config" : ".");
  std::string dir = base + "/loomia";
  mkdir(base.c_str(), 0755);
  mkdir(dir.c_str(), 0755);
  return dir;
#endif
}

const char* envOr(const char* name, const char* fallback) {
  const char* value = std::getenv(name);
  return (value && *value) ? value : fallback;
}

}  // namespace

std::string Profile::statePath() { return configDir() + "/client.json"; }

void Profile::setOrigin(const std::string& origin) {
  origin_ = origin;
  while (!origin_.empty() && origin_.back() == '/') origin_.pop_back();
}

bool Profile::load() {
  std::ifstream file(statePath());
  if (!file) {
    origin_ = envOr("LOOMIA_MASTER", origin_.c_str());
    return false;
  }
  std::stringstream buffer;
  buffer << file.rdbuf();
  const json::ValuePtr root = json::parse(buffer.str());
  if (!root) return false;
  origin_ = root->str("origin", origin_);
  return true;
}

bool Profile::save() const {
  auto root = json::makeObject();
  json::set(*root, "origin", json::makeString(origin_));

  std::ofstream file(statePath(), std::ios::trunc);
  if (!file) return false;
  file << json::write(*root, true);
  return static_cast<bool>(file);
}

}  // namespace loomia
