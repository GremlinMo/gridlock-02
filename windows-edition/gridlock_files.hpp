// The files the game wants beside it: which are there, which are missing, and a download that fetches the missing ones for whoever got only the program.
// Nothing is fetched until the player presses the button. Where from: the address in download.txt beside the program (one line, https), else DOWNLOAD_FROM.
// A file only takes its place when its length and its SHA-256 are the ones written into the program (gridlock_packs.inc, made by tools/pack_sums.py).
#pragma once
#include <winhttp.h>
#include <bcrypt.h>
static const char *const DOWNLOAD_FROM = "";

struct GameFiles {
  struct Wanted {
    const char *file;
    unsigned long long bytes;
    const char *sha;
  };
  static const std::vector<Wanted> &wanted() {
    static const std::vector<Wanted> W = {
#include "gridlock_packs.inc"
    };
    return W;
  }
  enum State { MISSING, WRONG, THERE };
  std::vector<State> have;
  std::string from;  // the address
  bool looked = false;
  std::thread worker;
  std::atomic<bool> busy{false}, halt{false}, done{false};
  std::atomic<unsigned long long> got{0}, total{0};
  std::atomic<int> which{-1};
  std::mutex m;
  std::string trouble;

  static std::string address() {
    std::string s;
    if (FILE *f = gridpack::rb(gridpack::besideGame().parent_path() / "download.txt")) {
      char b[1024];
      while (s.empty() && fgets(b, sizeof b, f)) {
        s = b;
        if (s.compare(0, 3, "\xef\xbb\xbf") == 0) s.erase(0, 3);
        while (!s.empty() && isspace((unsigned char)s.back())) s.pop_back();
        while (!s.empty() && isspace((unsigned char)s[0])) s.erase(0, 1);
        if (!s.empty() && s[0] == '#') s.clear();
      }
      fclose(f);
    }
    if (s.empty()) s = DOWNLOAD_FROM;
    if (!s.empty() && s.back() != '/') s += '/';
    return s;
  }
  static bool allowed(const std::string &a) {  // the open internet only with encryption
    return a.compare(0, 8, "https://") == 0 || a.compare(0, 17, "http://localhost:") == 0 || a.compare(0, 17, "http://localhost/") == 0 || a.compare(0, 17, "http://127.0.0.1:") == 0;
  }
  void look() {
    looked = true;
    from = address();
    have.clear();
    for (auto &w : wanted()) {
      const auto p = gridpack::where(w.file);
      std::error_code e;
      have.push_back(p.empty() ? MISSING : std::filesystem::file_size(p, e) == w.bytes && !e ? THERE : WRONG);
    }
  }
  int needed() {
    if (!looked) look();
    int n = 0;
    for (State s : have) n += s != THERE;
    return n;
  }
  unsigned long long size() const {
    unsigned long long n = 0;
    for (size_t i = 0; i < have.size(); i++)
      if (have[i] != THERE) n += wanted()[i].bytes;
    return n;
  }
  std::string said() {
    std::lock_guard<std::mutex> l(m);
    return trouble;
  }
  void tell(const std::string &s) {
    std::lock_guard<std::mutex> l(m);
    trouble = s;
  }
  // Once a picture. Returns true when something new has arrived.
  bool step() {
    if (!done.exchange(false)) return false;
    if (worker.joinable()) worker.join();
    look();
    return true;
  }
  void start() {
    if (busy || done) return;
    look();
    tell("");
    if (!needed()) return;
    if (from.empty()) return tell("There is no download address yet. Whoever gave you the game can put it into download.txt beside the program.");
    if (!allowed(from)) return tell("The address in download.txt has to begin with https://");
    std::vector<int> todo;
    for (size_t i = 0; i < have.size(); i++)
      if (have[i] != THERE) todo.push_back((int)i);
    got = 0;
    total = size();
    halt = false;
    busy = true;
    worker = std::thread([this, todo, base = from] {
      const auto dir = folder();
      std::string bad = dir.empty() ? "This folder cannot be written to." : "";
      for (int i : todo) {
        if (dir.empty() || halt) break;
        which = i;
        const std::string b = fetch(base, wanted()[i], dir);  // one that fails does not keep the others away
        if (bad.empty()) bad = b;
      }
      which = -1;
      if (!bad.empty() && !halt) tell(bad);
      busy = false;
      done = true;
    });
  }
  void cancel() { halt = true; }
  ~GameFiles() {
    halt = true;
    if (worker.joinable()) worker.join();
  }

 private:
  static std::filesystem::path folder() {  // the first one that can be written to
    for (const auto &d : {gridpack::besideGame(), gridpack::withSaves()}) {
      if (d.empty()) continue;
      std::error_code e;
      std::filesystem::create_directories(d, e);
      const auto t = d / "try.part";
      if (FILE *f = _wfopen(t.c_str(), L"wb")) {
        fclose(f);
        std::filesystem::remove(t, e);
        return d;
      }
    }
    return {};
  }
  struct Net {
    HINTERNET h = nullptr;
    ~Net() {
      if (h) WinHttpCloseHandle(h);
    }
  };
  std::string fetch(const std::string &base, const Wanted &w, const std::filesystem::path &dir) {
    const std::string url = base + w.file;
    const std::wstring u(url.begin(), url.end());
    URL_COMPONENTS c{};
    c.dwStructSize = sizeof c;
    wchar_t host[256] = {}, path[2048] = {};
    c.lpszHostName = host, c.dwHostNameLength = 255;
    c.lpszUrlPath = path, c.dwUrlPathLength = 2047;
    if (!WinHttpCrackUrl(u.c_str(), 0, 0, &c)) return "The address in download.txt makes no sense.";
    const bool safe = c.nScheme == INTERNET_SCHEME_HTTPS;
    Net s, k, r;
    s.h = WinHttpOpen(L"Game file download", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
    if (!s.h) s.h = WinHttpOpen(L"Game file download", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
    if (!s.h) return "Windows gives no internet connection.";
    WinHttpSetTimeouts(s.h, 15000, 15000, 15000, 20000);
    k.h = WinHttpConnect(s.h, host, c.nPort, 0);
    if (!k.h) return "The download place cannot be reached.";
    r.h = WinHttpOpenRequest(k.h, L"GET", path, nullptr, nullptr, nullptr, safe ? WINHTTP_FLAG_SECURE : 0);
    if (!r.h) return "The download place cannot be reached.";
    DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
    WinHttpSetOption(r.h, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof policy);
    if (!WinHttpSendRequest(r.h, nullptr, 0, nullptr, 0, 0, 0) || !WinHttpReceiveResponse(r.h, nullptr)) return "No connection. Check the internet and try again.";
    DWORD code = 0, z = sizeof code;
    WinHttpQueryHeaders(r.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &z, nullptr);
    if (code != 200) return fmt("%s is not at the download address (answer %lu).", w.file, code);
    const auto part = dir / (std::string(w.file) + ".part"), goal = dir / w.file;
    FILE *f = _wfopen(part.c_str(), L"wb");
    if (!f) return "This folder cannot be written to.";
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    bool ok = BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) == 0 && BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) == 0;
    std::vector<unsigned char> b(1 << 16);
    unsigned long long n = 0;
    std::string bad = ok ? "" : "Windows cannot check the file.";
    while (bad.empty()) {
      if (halt) {
        bad = "stopped";
        break;
      }
      DWORD q = 0;
      if (!WinHttpReadData(r.h, b.data(), (DWORD)b.size(), &q)) bad = "The connection broke off. Try again.";
      if (!bad.empty() || !q) break;
      n += q;
      got += q;
      if (n > w.bytes)
        bad = std::string(w.file) + " at the download address is another file.";
      else if (fwrite(b.data(), 1, q, f) != q)
        bad = "The disk is full.";
      else
        BCryptHashData(hash, b.data(), q, 0);
    }
    if (fclose(f) && bad.empty()) bad = "The disk is full.";
    unsigned char d[32] = {};
    if (hash) BCryptFinishHash(hash, d, 32, 0), BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    std::string hex;
    for (unsigned char x : d) hex += fmt("%02x", x);
    if (bad.empty() && n < w.bytes) bad = "The connection broke off. Try again.";
    if (bad.empty() && hex != w.sha) bad = std::string(w.file) + " arrived damaged, or is another version. It was thrown away.";
    std::error_code e;
    if (bad.empty()) {
      std::filesystem::rename(part, goal, e);
      if (e) bad = "The old file is in use. Close other copies of the game.";
    }
    if (!bad.empty()) std::filesystem::remove(part, e);
    return bad;
  }
};
static GameFiles gameFiles;
