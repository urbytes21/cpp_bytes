#pragma once

#include <string>

namespace dp::facade {

class Validator {
 public:
  // cppcheck-suppress functionStatic
  bool check(const std::string& payload) const;
};

class Authenticator {
 public:
  // cppcheck-suppress functionStatic
  bool login(const std::string& user) const;
};

class AuditLog {
 public:
  // cppcheck-suppress functionStatic
  void write(const std::string& entry) const;
};

class Backend {
 public:
  virtual ~Backend() = default;

  virtual void send(const std::string& payload) const;
};

}  // namespace dp::facade
