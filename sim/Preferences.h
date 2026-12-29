// Saved settings, kept as files in /tmp. Only some whole numbers are kept, so most settings start fresh on every run.
#include <string>
struct Preferences {
  static std::string at(const char* k) { return std::string("/tmp/difuse-") + k; }
  static bool kept(const char* k) { return !strcmp(k, "best") || !strcmp(k, "met") || !strcmp(k, "photos") || !strcmp(k, "eyeKind") || !strcmp(k, "focusEyes") || !strcmp(k, "peek") || !strcmp(k, "touch") || !strcmp(k, "digital") || !strcmp(k, "redTint") || !strcmp(k, "flood") || !strcmp(k, "warmth") || !strcmp(k, "border") || !strcmp(k, "last") || !strcmp(k, "count") || !strcmp(k, "bright") || !strcmp(k, "smooth") || !strcmp(k, "compact"); }
  void begin(const char*) {}
  void end() {}
  int getInt(const char* k, int d) { if (kept(k)) if (FILE* f = fopen(at(k).c_str(), "r")) { if (fscanf(f, "%d", &d)) {} fclose(f); } return d; }
  void putInt(const char* k, int v) { printf("saved %s %d\n", k, v); fflush(stdout); if (kept(k)) { FILE* f = fopen(at(k).c_str(), "w"); fprintf(f, "%d", v); fclose(f); } }
  String getString(const char* k, const char* d) { FILE* f = fopen(at(k).c_str(), "r"); if (!f) return d; char b[400] = {}; if (!fread(b, 1, 399, f)) b[0] = 0; fclose(f); return String(b); }
  void putString(const char* k, const char* v) { printf("%s %s\n", k, v); fflush(stdout); FILE* f = fopen(at(k).c_str(), "w"); fputs(v, f); fclose(f); }
  size_t getBytes(const char* k, void* p, size_t n) { FILE* f = fopen(at(k).c_str(), "rb"); if (!f) return 0; n = fread(p, 1, n, f); fclose(f); return n; }
  size_t putBytes(const char* k, const void* p, size_t n) { printf("saved %s\n", k); fflush(stdout); FILE* f = fopen(at(k).c_str(), "wb"); fwrite(p, 1, n, f); fclose(f); return n; }
  float getFloat(const char*, float d) { return d; }
  void putFloat(const char*, float) {}
};
