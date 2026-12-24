#pragma once
// The few things the shared game code asks of Windows. Names are UTF-8 in the game and UTF-16 at the system's door, whatever code page the PC uses.
namespace plat {
static std::wstring utf16(const char *s) {
  const int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
  std::wstring w((size_t)std::max(n, 1), L'\0');
  if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s, -1, &w[0], n);
  w.resize((size_t)std::max(n - 1, 0));
  return w;
}
static std::string utf8(const wchar_t *w) {
  const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
  std::string s((size_t)std::max(n, 1), '\0');
  if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w, -1, &s[0], n, nullptr, nullptr);
  s.resize((size_t)std::max(n - 1, 0));
  return s;
}
// A day the way this PC writes it, as "Thursday 24 December"; and whether its clock counts to 24.
static std::string regionalDate(int year, int month, int day, bool &h24) {
  SYSTEMTIME t{};
  t.wYear = (WORD)year, t.wMonth = (WORD)month, t.wDay = (WORD)day;
  wchar_t clock[80] = {}, text[160] = {};
  h24 = GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_STIMEFORMAT, clock, 80) > 0 && wcschr(clock, L'H');
  if (!GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &t, L"dddd d MMMM", text, 160, nullptr)) return "";
  return utf8(text);
}
// A function of the graphics driver that is newer than OpenGL 4.1, or null.
static void *glProc(const char *name) {
  const PROC p = wglGetProcAddress(name);
  const auto n = (intptr_t)p;
  return n >= -1 && n <= 3 ? nullptr : (void *)p;
}
}  // namespace plat
