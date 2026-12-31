// ESPAsyncWebServer modell: a kezelők közvetlenül hívhatók.
#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <functional>
#include <cstdarg>

#define HTTP_GET 1
#define HTTP_POST 2

class AsyncWebParameter {
public:
  AsyncWebParameter(const char* n, const char* v, bool post = true)
    : n_(n), v_(v), post_(post) {}
  // Tetszoleges bajtok (a kozepen NUL is): a valodi konyvtar a %00-t igy adja tovabb.
  AsyncWebParameter(const char* n, const String& v, bool post = true)
    : n_(n), v_(v), post_(post) {}
  const String& name() const { return n_; }
  const String& value() const { return v_; }
  bool isPost() const { return post_; }
private:
  String n_, v_; bool post_;
};

class AsyncResponseStream : public Print {
public:
  std::string out;

  size_t write(uint8_t c) { out += (char)c; return 1; }
  size_t print(const char* s) { out += s; return 0; }
  size_t print(const String& s) { out += s.c_str(); return 0; }
  size_t printf(const char* f, ...) {
    char buf[512]; va_list ap; va_start(ap, f);
    vsnprintf(buf, sizeof(buf), f, ap); va_end(ap);
    out += buf; return 0;
  }
};

// AsyncTCP: a kérés kliense (csak a távoli cím kell).
class AsyncClient {
public:
  IPAddress _remote = IPAddress(192, 168, 1, 50);
  IPAddress remoteIP() const { return _remote; }
};

// A 80-as port modellje: az eppen figyelo szerver kezeloi, es mikor szolgalt ki utoljara kerest.
extern uint32_t g_lastServedAt;

class AsyncWebServerRequest {
public:
  AsyncClient _client;
  AsyncClient* client() { return &_client; }
  std::vector<AsyncWebParameter> _params;
  int _code = 0;
  std::string _body;

  void addParam(const char* n, const char* v, bool post = true) {
    _params.push_back(AsyncWebParameter(n, v, post));
  }
  void addRawParam(const char* n, const std::string& v, bool post = true) {
    _params.push_back(AsyncWebParameter(n, String(v.data(), v.size()), post));
  }
  size_t params() const { return _params.size(); }
  const AsyncWebParameter* getParam(size_t i) const { return &_params[i]; }
  const AsyncWebParameter* getParam(int i) const { return &_params[(size_t)i]; }
  void send(int c, const char*, const String& b) { kesz(c); _body = b.c_str(); }
  void send(int c, const char*, const char* b) { kesz(c); _body = b ? b : ""; }

  void send(fs::FS&, const char* path, const char*) {
    if (path && g_fs.count(path)) { kesz(200); _body = "<file>"; }
    else { kesz(404); _body = ""; }
  }
  AsyncResponseStream* beginResponseStream(const char*, size_t = 1460) {
    _stream = new AsyncResponseStream(); return _stream;
  }
  void send(AsyncResponseStream* r) { kesz(200); _body = r->out; delete r; _stream = nullptr; }
  AsyncResponseStream* _stream = nullptr;
private:
  void kesz(int c) { _code = c; g_lastServedAt = g_millis != 0 ? g_millis : 1; }
};

typedef std::function<void(AsyncWebServerRequest*)> ArRequestHandlerFunction;

// Ami kivulrol latszik a 80-as porton: az eppen figyelo szerver kezeloi (ures, ha senki nem figyel).
extern std::map<std::string, ArRequestHandlerFunction> g_handlers;
class AsyncWebServer;
extern const AsyncWebServer* g_listening;
// Ennyi soron kovetkezo begin() bukjon el (pl. elfogyott a memoria).
extern int g_serverBeginFails;

enum tcp_state { CLOSED = 0, LISTEN = 1 };

// A valaszt a szerver zarja le, ezert a kapcsolat nala marad TIME_WAIT-ben: 2 * CONFIG_LWIP_TCP_MSL (60 mp).
// Addig egy uj begin() ugyanarra a portra ERR_USE hibaval elbukik (az AsyncTCP nem ad SO_REUSEADDR-t).
constexpr uint32_t TCP_TIME_WAIT_MS = 120000;

class AsyncWebServer {
public:
  AsyncWebServer(int) {}
  void on(const char* path, int method, ArRequestHandlerFunction fn) {
    add(std::string(path) + "#" + std::to_string(method), fn);
  }
  void onNotFound(ArRequestHandlerFunction fn) { add("404", fn); }

  // Mint a valodi: nincs visszateresi ertek, a sikertelenseg csak a state()-bol latszik.
  void begin() {
    if (g_listening == this) return;
    if (g_serverBeginFails > 0) { g_serverBeginFails--; simLog("server.begin_FAIL"); return; }
    if (g_listening != nullptr
        || (g_lastServedAt != 0 && g_millis - g_lastServedAt < TCP_TIME_WAIT_MS)) {
      simLog("server.begin_ERR_USE");
      return;
    }
    g_listening = this;
    g_handlers = handlers_;
  }
  void end() {
    if (g_listening != this) return;
    g_listening = nullptr;
    g_handlers.clear();
  }
  tcp_state state() const { return g_listening == this ? LISTEN : CLOSED; }
private:
  std::map<std::string, ArRequestHandlerFunction> handlers_;
  void add(const std::string& kulcs, ArRequestHandlerFunction fn) {
    handlers_[kulcs] = fn;
    if (g_listening == this) g_handlers[kulcs] = fn;
  }
};
