// BS1LE_ClearVisor.addon32 (Clear Visor) - ReShade add-on (no effects) that skips only the draw calls of the Big Daddy helmet
// overlay in BioShock, identified by pixel shader hash + draw signature (not the whole shader).
// Works with BioShock Legacy Edition (DirectX 11) and the original BioShock 2007 (DirectX 9): only the .ini rules differ.
// Keys (polled on present):
//   F7  toggle saved rules on/off
//   End dump the draws of the next DumpMs milliseconds (after DumpDelayMs) to BS1LE_ClearVisor.log
//   PageDown/PageUp  hunt: test-skip next/previous signature from the last dump (only signatures using HelmetPS when HuntHelmetOnly=1)
//   F11 save the test-skipped signature as a rule
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <shared_mutex>
#include <reshade.hpp>

using namespace reshade::api;

extern "C" __declspec(dllexport) const char* NAME = "BS1LE Clear Visor";
extern "C" __declspec(dllexport) const char* DESCRIPTION = "Hides the Big Daddy helmet overlay by skipping specific draw calls.";

static char g_ini[MAX_PATH], g_logPath[MAX_PATH];
static FILE* g_log = nullptr;
static std::mutex g_logMx;
static void Log(const char* fmt, ...) {
  std::lock_guard<std::mutex> l(g_logMx);
  if (!g_log) return;
  va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log);
}
static uint32_t Crc32(const uint8_t* d, size_t n) {
  static uint32_t t[256]; static bool init = false;
  if (!init) { for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1; t[i] = c; } init = true; }
  uint32_t c = 0xFFFFFFFF; while (n--) c = (c >> 8) ^ t[(c ^ *d++) & 0xFF]; return ~c;
}

struct Sig { uint32_t ps, vs, count, first, inst; int32_t base; uint8_t indexed;
  bool operator==(const Sig& o) const { return ps == o.ps && vs == o.vs && count == o.count && first == o.first && inst == o.inst && base == o.base && indexed == o.indexed; } };
struct Rule { uint32_t ps, vs, count, first; };

static std::shared_mutex g_pipeMx;
static std::unordered_map<uint64_t, uint32_t> g_psOf, g_vsOf;   // pipeline handle -> shader hash
struct CmdState { uint32_t ps = 0, vs = 0; uint64_t ib = 0; };
static std::mutex g_mx;                                          // protects everything below
static std::unordered_map<command_list*, CmdState> g_cmd;
static std::vector<Rule> g_rules;
static bool g_rulesOn = true, g_huntHelmetOnly = true;
static uint32_t g_helmetPS = 3452721431u;
static std::vector<Sig> g_huntList; static int g_huntIdx = -1;
static bool g_dumping = false, g_dumpPending = false; static DWORD g_dumpStart = 0;
static std::vector<std::string> g_lines; static std::vector<Sig> g_sigs;
static unsigned g_frame = 0; static uint64_t g_helmetIB = 0; static bool g_matchMesh = true;

static void LoadRules() {
  char buf[64];
  GetPrivateProfileStringA("ClearVisor", "HelmetPS", "3452721431", buf, sizeof buf, g_ini); g_helmetPS = strtoul(buf, nullptr, 10);
  g_rulesOn = GetPrivateProfileIntA("ClearVisor", "EnabledAtStart", 1, g_ini) != 0;
  g_matchMesh = GetPrivateProfileIntA("ClearVisor", "MatchHelmetMesh", 1, g_ini) != 0;
  g_huntHelmetOnly = GetPrivateProfileIntA("ClearVisor", "HuntHelmetOnly", 0, g_ini) != 0;
  g_rules.clear();
  for (int i = 0; i < 64; i++) { char key[16], val[128]; sprintf(key, "Rule%d", i);
    GetPrivateProfileStringA("Rules", key, "", val, sizeof val, g_ini); if (!val[0]) continue;
    Rule r{}; if (sscanf(val, "%u,%u,%u,%u", &r.ps, &r.vs, &r.count, &r.first) >= 3) g_rules.push_back(r); }
  Log("Loaded %u rule(s), rules %s, helmet PS %u", (unsigned)g_rules.size(), g_rulesOn ? "ON" : "OFF", g_helmetPS);
}

static void on_init_pipeline(device*, pipeline_layout, uint32_t n, const pipeline_subobject* so, pipeline p) {
  for (uint32_t i = 0; i < n; i++) {
    if (so[i].type != pipeline_subobject_type::pixel_shader && so[i].type != pipeline_subobject_type::vertex_shader) continue;
    const shader_desc* d = static_cast<const shader_desc*>(so[i].data);
    if (!d || !d->code || !d->code_size) continue;
    uint32_t h = Crc32(static_cast<const uint8_t*>(d->code), d->code_size);
    std::unique_lock<std::shared_mutex> l(g_pipeMx);
    (so[i].type == pipeline_subobject_type::pixel_shader ? g_psOf : g_vsOf)[p.handle] = h;
    if (so[i].type == pipeline_subobject_type::pixel_shader && h == g_helmetPS) Log("helmet pixel shader pipeline created");
  }
}
static void on_destroy_pipeline(device*, pipeline p) { std::unique_lock<std::shared_mutex> l(g_pipeMx); g_psOf.erase(p.handle); g_vsOf.erase(p.handle); }

static void on_bind_pipeline(command_list* cmd, pipeline_stage stages, pipeline p) {
  uint32_t ps = 0, vs = 0; bool hasPs = (stages & pipeline_stage::pixel_shader) != 0, hasVs = (stages & pipeline_stage::vertex_shader) != 0;
  if (!hasPs && !hasVs) return;
  { std::shared_lock<std::shared_mutex> l(g_pipeMx);
    if (hasPs) { auto it = g_psOf.find(p.handle); if (it != g_psOf.end()) ps = it->second; }
    if (hasVs) { auto it = g_vsOf.find(p.handle); if (it != g_vsOf.end()) vs = it->second; } }
  std::lock_guard<std::mutex> l(g_mx);
  auto& s = g_cmd[cmd]; if (hasPs) s.ps = ps; if (hasVs) s.vs = vs;
}

static bool Decide(command_list* cmd, uint32_t count, uint32_t inst, uint32_t first, int32_t base, uint8_t indexed) {
  std::lock_guard<std::mutex> l(g_mx);
  CmdState st; auto it = g_cmd.find(cmd); if (it != g_cmd.end()) st = it->second;
  Sig s{ st.ps, st.vs, count, first, inst, base, indexed };
  bool skip = false;
  if (g_huntIdx >= 0 && g_huntIdx < (int)g_huntList.size() && g_huntList[g_huntIdx] == s) skip = true;
  if (!skip && g_rulesOn) for (auto& r : g_rules)
    if (r.ps == s.ps && r.count == s.count && (!r.vs || r.vs == s.vs) && (!r.first || r.first == s.first)) { skip = true; if (indexed && r.ps == g_helmetPS && st.ib && st.ib != g_helmetIB) { g_helmetIB = st.ib; Log("helmet mesh index buffer learned: %llx", (unsigned long long)st.ib); } break; }
  bool meshHit = indexed && g_helmetIB && st.ib == g_helmetIB;
  if (!skip && g_rulesOn && g_matchMesh && meshHit) for (auto& r : g_rules) if (r.count == count && r.first == first) { skip = true; break; }
  if (g_dumping && g_lines.size() < 60000) {
    int idx = -1; for (size_t i = 0; i < g_sigs.size(); i++) if (g_sigs[i] == s) { idx = (int)i; break; }
    if (idx < 0) { g_sigs.push_back(s); idx = (int)g_sigs.size() - 1; }
    char line[256];
    sprintf(line, "%5u sig%-5d %s%s%scmd=%p %s ps=%u vs=%u count=%u first=%u base=%d inst=%u", (unsigned)g_lines.size(), idx,
      s.ps == g_helmetPS ? "[HELMET-PS] " : "", meshHit ? "[HELMET-MESH] " : "", skip ? "[SKIPPED] " : "", (void*)cmd, indexed ? "idx" : "vtx", s.ps, s.vs, count, first, base, inst);
    g_lines.push_back(line);
  }
  return skip;
}
static bool on_draw(command_list* cmd, uint32_t vc, uint32_t ic, uint32_t fv, uint32_t fi) { return Decide(cmd, vc, ic, fv, 0, 0); }
static bool on_draw_indexed(command_list* cmd, uint32_t xc, uint32_t ic, uint32_t fx, int32_t vo, uint32_t fi) { return Decide(cmd, xc, ic, fx, vo, 1); }

static void SaveRule() {
  Sig s; { std::lock_guard<std::mutex> l(g_mx); if (g_huntIdx < 0 || g_huntIdx >= (int)g_huntList.size()) { Log("F11: nothing selected"); return; } s = g_huntList[g_huntIdx]; }
  for (int i = 0; i < 64; i++) { char key[16], val[128]; sprintf(key, "Rule%d", i);
    GetPrivateProfileStringA("Rules", key, "", val, sizeof val, g_ini); if (val[0]) continue;
    sprintf(val, "%u,%u,%u,%u", s.ps, s.vs, s.count, s.first); WritePrivateProfileStringA("Rules", key, val, g_ini);
    Log("F11: saved %s=%s", key, val); break; }
  std::lock_guard<std::mutex> l(g_mx); LoadRules();
}

static bool KeyDown(int vk) { static bool prev[256]; DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); bool d = pid == GetCurrentProcessId() && (GetAsyncKeyState(vk) & 0x8000); bool r = d && !prev[vk]; prev[vk] = d; return r; }
static void on_present(effect_runtime* rt) {
  g_frame++;
  std::vector<std::string> out; bool finished = false; unsigned nsig = 0;
  {
    std::lock_guard<std::mutex> l(g_mx);
    if (g_dumpPending && (int)(GetTickCount() - g_dumpStart) >= 0) { g_dumpPending = false; g_dumping = true; g_dumpStart = GetTickCount(); g_lines.clear(); g_sigs.clear(); }
    if (g_dumping && GetTickCount() - g_dumpStart >= (DWORD)GetPrivateProfileIntA("ClearVisor", "DumpMs", 0, g_ini)) {
      g_dumping = false; finished = true; out.swap(g_lines); nsig = (unsigned)g_sigs.size();
      g_huntList.clear();
      for (auto& s : g_sigs) if (!g_huntHelmetOnly || s.ps == g_helmetPS) g_huntList.push_back(s);
      g_huntIdx = -1; g_sigs.clear();
    }
  }
  if (finished) {
    Log("==== DUMP frame %u: %u draws, %u signatures, %u huntable ====", g_frame, (unsigned)out.size(), nsig, (unsigned)g_huntList.size());
    for (auto& l : out) Log("%s", l.c_str());
    for (size_t i = 0; i < g_huntList.size(); i++) { auto& s = g_huntList[i]; Log("HUNTLIST %u: ps=%u vs=%u count=%u first=%u base=%d inst=%u %s", (unsigned)i, s.ps, s.vs, s.count, s.first, s.base, s.inst, s.indexed ? "idx" : "vtx"); }
    Log("==== END DUMP ====");
  }
  if (KeyDown(VK_F7)) { std::lock_guard<std::mutex> l(g_mx); g_rulesOn = !g_rulesOn; Log("F7: rules %s", g_rulesOn ? "ON" : "OFF"); }
  if (KeyDown(VK_END)) { std::lock_guard<std::mutex> l(g_mx); LoadRules(); g_dumping = false; g_dumpStart = GetTickCount() + (DWORD)GetPrivateProfileIntA("ClearVisor", "DumpDelayMs", 0, g_ini); g_dumpPending = true; g_lines.clear(); g_sigs.clear(); Log("END: dump started"); }
  if (KeyDown(VK_NEXT)) { std::lock_guard<std::mutex> l(g_mx); if (!g_huntList.empty()) { g_huntIdx = g_huntIdx + 1 >= (int)g_huntList.size() ? -1 : g_huntIdx + 1; Log("HUNT %d", g_huntIdx); } }
  if (KeyDown(VK_PRIOR)) { std::lock_guard<std::mutex> l(g_mx); if (!g_huntList.empty()) { g_huntIdx = g_huntIdx <= -1 ? (int)g_huntList.size() - 1 : g_huntIdx - 1; Log("HUNT %d", g_huntIdx); } }
  if (KeyDown(VK_F11)) SaveRule();
}

static void on_bind_index_buffer(command_list* cmd, resource buf, uint64_t off, uint32_t) { std::lock_guard<std::mutex> l(g_mx); g_cmd[cmd].ib = buf.handle ^ (off << 48); }
static void on_destroy_command_list(command_list* cmd) { std::lock_guard<std::mutex> l(g_mx); g_cmd.erase(cmd); }

BOOL APIENTRY DllMain(HMODULE mod, DWORD reason, LPVOID) {
  if (reason == DLL_PROCESS_ATTACH) {
    if (!reshade::register_addon(mod)) return FALSE;
    char dir[MAX_PATH]; GetModuleFileNameA(mod, dir, MAX_PATH); char* p = strrchr(dir, '\\'); if (p) *p = 0;
    sprintf(g_ini, "%s\\BS1LE_ClearVisor.ini", dir); sprintf(g_logPath, "%s\\BS1LE_ClearVisor.log", dir);
    g_log = fopen(g_logPath, "w");
    Log("BS1LE_ClearVisor ReShade add-on 1.1.0 loaded");
    LoadRules();
    reshade::register_event<reshade::addon_event::init_pipeline>(on_init_pipeline);
    reshade::register_event<reshade::addon_event::destroy_pipeline>(on_destroy_pipeline);
    reshade::register_event<reshade::addon_event::bind_pipeline>(on_bind_pipeline);
    reshade::register_event<reshade::addon_event::bind_index_buffer>(on_bind_index_buffer);
    reshade::register_event<reshade::addon_event::draw>(on_draw);
    reshade::register_event<reshade::addon_event::draw_indexed>(on_draw_indexed);
    reshade::register_event<reshade::addon_event::reshade_present>(on_present);
    reshade::register_event<reshade::addon_event::destroy_command_list>(on_destroy_command_list);
  } else if (reason == DLL_PROCESS_DETACH) {
    reshade::unregister_addon(mod);
    if (g_log) fclose(g_log);
  }
  return TRUE;
}
