#pragma once
// A pretend console for boost_sim.cpp: just enough of libnx to run Boost's background part on a PC, with a clock that jumps instead of waiting.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <string>
#include <sys/stat.h>
typedef uint8_t u8; typedef uint32_t u32; typedef int32_t s32; typedef uint64_t u64; typedef int64_t s64; typedef u32 Result; typedef u32 Handle;
#define R_SUCCEEDED(r) ((r) == 0)
#define R_FAILED(r) ((r) != 0)
#define MAKEHOSVERSION(a, b, c) ((a) << 16 | (b) << 8 | (c))
namespace sim {
inline double now = 0; inline u32 clk[3] = {1020000000, 768000000, 1600000000}, conf = 0x00010001; inline u32 mode = 1; inline int charger = 1, volt = 3; inline u32 battery = 80; inline float soc = 50, pcb = 45, skin = 35; inline bool sensor = true, refuse = false, cardOk = true; inline u64 game = 0; inline std::string root; inline int sets = 0; void step(); // step: called after every wait
inline std::string path(const char* p) { return root + p; }
}
struct Service { int x; }; struct TsSession { int k; }; struct ClkrstSession { int k; }; enum AppletType { AppletType_None }; enum TimeServiceType { TimeServiceType_System };
enum PcvModule { PcvModule_CpuBus, PcvModule_GPU, PcvModule_EMC }; typedef int PcvModuleId; enum PcvClockRatesListType { PcvClockRatesListType_Discrete }; enum TsDeviceCode { TsDeviceCode_LocationInternal, TsDeviceCode_LocationExternal };
enum PsmChargerType { PsmChargerType_Unconnected, PsmChargerType_EnoughPower, PsmChargerType_LowPower }; enum PsmBatteryVoltageState { PsmBatteryVoltageState_Normal = 3 }; enum SplConfigItem { SplConfigItem_HardwareType = 5 };
inline Result pcvGetModuleId(PcvModuleId* i, PcvModule m) { *i = m; return 0; } inline Result clkrstInitialize() { return 0; } inline void clkrstExit() {} inline Result clkrstOpenSession(ClkrstSession* s, PcvModuleId m, u32) { s->k = m; return 0; } inline void clkrstCloseSession(ClkrstSession*) {}
inline Result clkrstGetClockRate(ClkrstSession* s, u32* h) { *h = sim::clk[s->k]; return 0; } inline Result clkrstSetClockRate(ClkrstSession* s, u32 h) { sim::sets++; if (sim::refuse) return 1; sim::clk[s->k] = h; return 0; }
inline Result clkrstGetPossibleClockRates(ClkrstSession* s, u32* r, s32 most, PcvClockRatesListType* t, s32* n) { static const u32 v[3][20] = {{612000000, 714000000, 816000000, 918000000, 1020000000, 1122000000, 1224000000, 1326000000, 1428000000, 1581000000, 1683000000, 1785000000, 1887000000, 1963500000}, {76800000, 153600000, 230400000, 307200000, 384000000, 460800000, 537600000, 614400000, 691200000, 768000000, 844800000, 921600000, 998400000, 1267200000}, {665600000, 800000000, 1065600000, 1331200000, 1600000000, 1862400000}}; int c = 0; while (c < 20 && v[s->k][c]) { r[c] = v[s->k][c]; c++; } *n = c; *t = PcvClockRatesListType_Discrete; return c > most; } // also speeds beyond the limits, which must never be used
inline Result smInitialize() { return 0; } inline void smExit() {} inline Result smGetService(Service* s, const char* n) { s->x = strcmp(n, "apm:sys") == 0; return 0; } inline void serviceClose(Service*) {}
inline Result out_(Service* s, u32 c, u32& o) { if (s->x && c == 7) { o = sim::conf; return 0; } if (!s->x && c == 1) { o = sim::mode; return 0; } return 1; } inline Result in_(Service*, u32, u32) { return 0; }
#define serviceDispatchOut(s, c, o) out_(s, c, o)
#define serviceDispatchIn(s, c, i) in_(s, c, i)
inline Result psmInitialize() { return 0; } inline void psmExit() {} inline Result psmGetChargerType(PsmChargerType* c) { *c = PsmChargerType(sim::charger); return 0; } inline Result psmGetBatteryChargePercentage(u32* b) { *b = sim::battery; return 0; } inline Result psmGetBatteryVoltageState(PsmBatteryVoltageState* v) { *v = PsmBatteryVoltageState(sim::volt); return 0; }
inline Result tcInitialize() { return 0; } inline void tcExit() {} inline Result tcGetSkinTemperatureMilliC(s32* t) { *t = s32(sim::skin * 1000); return 0; } inline Result tsInitialize() { return 0; } inline void tsExit() {} inline Result tsOpenSession(TsSession* s, TsDeviceCode c) { s->k = c; return 0; } inline void tsSessionClose(TsSession*) {} inline Result tsSessionGetTemperature(TsSession* s, float* t) { *t = s->k ? sim::soc : sim::pcb; return !sim::sensor; }
inline Result splInitialize() { return 0; } inline void splExit() {} inline Result splGetConfig(SplConfigItem, u64* v) { *v = 0; return 0; } struct SetSysFirmwareVersion { int major, minor, micro; }; inline Result setsysInitialize() { return 0; } inline void setsysExit() {} inline Result setsysGetFirmwareVersion(SetSysFirmwareVersion* v) { *v = {23, 0, 1}; return 0; } inline void hosversionSet(u32) {}
inline Result pmdmntInitialize() { return 0; } inline void pmdmntExit() {} inline Result pminfoInitialize() { return 0; } inline void pminfoExit() {} inline Result pmdmntGetProcessId(u64* p, u64) { *p = 9; return 0; } inline Result pmdmntGetApplicationProcessId(u64* p) { *p = 77; return sim::game ? 0 : 0x20f; } inline Result pminfoGetProgramId(u64* t, u64) { *t = sim::game; return 0; }
inline void svcSleepThread(s64 ns) { sim::now += ns / 1e9; sim::step(); } [[noreturn]] void svcExitProcess();
struct Thread { int x; }; inline Result threadCreate(Thread*, void (*)(void*), void*, void*, size_t, int, int) { return 1; } inline Result threadStart(Thread*) { return 0; } inline Result threadWaitForExit(Thread*) { return 0; } inline Result threadClose(Thread*) { return 0; }
struct FsFileSystem { int x; }; struct FsFile { FILE* f; }; struct FsDir { std::string* p; }; enum { FsOpenMode_Read = 1, FsOpenMode_Write = 2, FsReadOption_None = 0, FsWriteOption_Flush = 1, FsDirOpenMode_ReadFiles = 2 };
inline Result fsInitialize() { return 0; } inline void fsExit() {} inline Result fsOpenSdCardFileSystem(FsFileSystem*) { return 0; } inline void fsFsClose(FsFileSystem*) {} inline Result fsFsCreateDirectory(FsFileSystem*, const char* p) { return mkdir(sim::path(p).c_str(), 0755) != 0; }
inline Result fsFsOpenFile(FsFileSystem*, const char* p, u32 m, FsFile* f) { if (!sim::cardOk) return 1; f->f = fopen(sim::path(p).c_str(), m == FsOpenMode_Read ? "rb" : "r+b"); return !f->f; } inline Result fsFsCreateFile(FsFileSystem*, const char* p, s64 n, u32) { std::string s = sim::path(p); struct stat t; if (!stat(s.c_str(), &t)) return 1; FILE* f = fopen(s.c_str(), "wb"); if (!f) return 1; for (s64 i = 0; i < n; i++) fputc(0, f); fclose(f); return 0; }
inline Result fsFileRead(FsFile* f, s64, void* b, u64 n, u32, u64* got) { *got = fread(b, 1, n, f->f); return 0; } inline Result fsFileWrite(FsFile* f, s64, const void* b, u64 n, u32) { return fwrite(b, 1, n, f->f) != n; } inline void fsFileClose(FsFile* f) { fclose(f->f); }
inline Result fsFsOpenDirectory(FsFileSystem*, const char* p, u32, FsDir* d) { struct stat t; std::string s = sim::path(p); if (stat(s.c_str(), &t)) return 1; d->p = new std::string(s); return 0; } inline void fsDirClose(FsDir* d) { delete d->p; } inline Result fsDirGetEntryCount(FsDir* d, s64* n) { *n = 0; if (DIR* x = opendir(d->p->c_str())) { while (auto* e = readdir(x)) *n += e->d_name[0] != '.'; closedir(x); } return 0; }
