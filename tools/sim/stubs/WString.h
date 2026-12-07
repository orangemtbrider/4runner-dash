// Arduino String stand-in on std::string (only what the sketch uses)
#pragma once
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <type_traits>
class String {
 public:
  std::string s;
  String() {}
  String(const char *c) : s(c ? c : "") {}
  String(const std::string &x) : s(x) {}
  String(char c) : s(1, c) {}
  String(int v) : s(std::to_string(v)) {}
  String(unsigned v) : s(std::to_string(v)) {}
  String(long v) : s(std::to_string(v)) {}
  String(unsigned long v) : s(std::to_string(v)) {}
  String(long long v) : s(std::to_string(v)) {}
  String(unsigned long long v) : s(std::to_string(v)) {}
  String(float v, unsigned d = 2) { fmt(v, d); }
  String(double v, unsigned d = 2) { fmt(v, d); }
  void fmt(double v, unsigned d) { char b[48]; snprintf(b, sizeof b, "%.*f", (int)d, v); s = b; }
  unsigned length() const { return (unsigned)s.size(); }
  const char *c_str() const { return s.c_str(); }
  String substring(unsigned a) const { return a >= s.size() ? String() : String(s.substr(a)); }
  String substring(unsigned a, unsigned b) const {
    if (a > b) std::swap(a, b);
    if (a >= s.size()) return String();
    if (b > s.size()) b = (unsigned)s.size();
    return String(s.substr(a, b - a));
  }
  void remove(unsigned i) { if (i < s.size()) s.erase(i); }
  void remove(unsigned i, unsigned n) { if (i < s.size()) s.erase(i, n); }
  long toInt() const { return atol(s.c_str()); }
  float toFloat() const { return (float)atof(s.c_str()); }
  void trim() { size_t a = 0, b = s.size(); while (a < b && isspace((unsigned char)s[a])) a++; while (b > a && isspace((unsigned char)s[b - 1])) b--; s = s.substr(a, b - a); }
  void toUpperCase() { for (auto &c : s) c = (char)toupper((unsigned char)c); }
  void replace(const String &f, const String &t) {
    if (f.s.empty()) return;
    size_t p = 0;
    while ((p = s.find(f.s, p)) != std::string::npos) { s.replace(p, f.s.size(), t.s); p += t.s.size(); }
  }
  char operator[](unsigned i) const { return i < s.size() ? s[i] : 0; }
  char charAt(unsigned i) const { return (*this)[i]; }
  int indexOf(const String &x) const { size_t p = s.find(x.s); return p == std::string::npos ? -1 : (int)p; }
  bool startsWith(const String &x) const { return s.compare(0, x.s.size(), x.s) == 0; }
  bool equals(const String &x) const { return s == x.s; }
  bool equalsIgnoreCase(const String &x) const { return strcasecmp(s.c_str(), x.s.c_str()) == 0; }
  String &operator+=(const String &x) { s += x.s; return *this; }
  String &operator+=(const char *x) { s += x; return *this; }
  String &operator+=(char c) { s += c; return *this; }
  template <typename T, typename = typename std::enable_if<std::is_arithmetic<T>::value && !std::is_same<T, char>::value>::type>
  String &operator+=(T v) { s += String(v).s; return *this; }
  bool operator==(const String &x) const { return s == x.s; }
  bool operator==(const char *x) const { return s == x; }
  bool operator!=(const String &x) const { return s != x.s; }
  bool operator!=(const char *x) const { return s != x; }
  bool operator<(const String &x) const { return s < x.s; }
};
inline String operator+(const String &a, const String &b) { return String(a.s + b.s); }
inline String operator+(const String &a, const char *b) { return String(a.s + b); }
inline String operator+(const char *a, const String &b) { return String(std::string(a) + b.s); }
inline String operator+(const String &a, char c) { return String(a.s + c); }
template <typename T, typename = typename std::enable_if<std::is_arithmetic<T>::value && !std::is_same<T, char>::value>::type>
inline String operator+(const String &a, T v) { return String(a.s + String(v).s); }
