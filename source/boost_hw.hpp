#pragma once
// The console's side of Boost: reading and setting speeds, temperatures and power. Used by the background part and, for reading, by the app.
// The way speeds are set follows sys-clk by the RetroNX team (p-sam, natinusala, m4x), who published it under the "beer-ware" license.
#ifdef __SWITCH__
#include "boost_core.hpp"
#include <switch.h>
namespace boost::hw {
inline Service apm, apmSys; inline TsSession soc, pcb; inline bool newer = false, haveTs = false, haveTc = false, haveClk = false, haveApm = false, havePsm = false; inline u32 steps[3][32]; inline s32 stepN[3];
inline Result session(int k, ClkrstSession* s) { static const PcvModule m[] = {PcvModule_CpuBus, PcvModule_GPU, PcvModule_EMC}; PcvModuleId id; Result r = pcvGetModuleId(&id, m[k]); return R_FAILED(r) ? r : clkrstOpenSession(s, id, 3); }
inline bool get(int k, u32& hz) { ClkrstSession s = {}; if (R_FAILED(session(k, &s))) return false; bool ok = R_SUCCEEDED(clkrstGetClockRate(&s, &hz)); clkrstCloseSession(&s); return ok; }
inline bool set(int k, u32 hz) { ClkrstSession s = {}; if (R_FAILED(session(k, &s))) return false; bool ok = R_SUCCEEDED(clkrstSetClockRate(&s, hz)); clkrstCloseSession(&s); return ok; }
inline void open() {
    haveClk = R_SUCCEEDED(clkrstInitialize()); haveApm = R_SUCCEEDED(smGetService(&apm, "apm")); if (haveApm && R_FAILED(smGetService(&apmSys, "apm:sys"))) { serviceClose(&apm); haveApm = false; } havePsm = R_SUCCEEDED(psmInitialize()); haveTc = R_SUCCEEDED(tcInitialize());
    if (R_SUCCEEDED(tsInitialize())) { haveTs = R_SUCCEEDED(tsOpenSession(&soc, TsDeviceCode_LocationExternal)); if (haveTs && R_FAILED(tsOpenSession(&pcb, TsDeviceCode_LocationInternal))) { tsSessionClose(&soc); haveTs = false; } if (!haveTs) tsExit(); }
    if (R_SUCCEEDED(splInitialize())) { u64 v = 0; if (R_SUCCEEDED(splGetConfig(SplConfigItem_HardwareType, &v))) newer = v >= 2 && v <= 5; splExit(); }
    if (haveClk) for (int k = 0; k < 3; k++) { ClkrstSession s = {}; stepN[k] = 0; if (R_FAILED(session(k, &s))) continue; PcvClockRatesListType t; if (R_FAILED(clkrstGetPossibleClockRates(&s, steps[k], 32, &t, &stepN[k])) || t != PcvClockRatesListType_Discrete) stepN[k] = 0; clkrstCloseSession(&s); }
}
inline void close() { if (haveTs) { tsSessionClose(&soc); tsSessionClose(&pcb); tsExit(); } if (haveTc) tcExit(); if (havePsm) psmExit(); if (haveApm) { serviceClose(&apm); serviceClose(&apmSys); } if (haveClk) clkrstExit(); haveTs = haveTc = havePsm = haveApm = haveClk = false; }
inline bool usable() { return haveClk && haveApm && havePsm && stepN[0] > 0 && stepN[1] > 0 && stepN[2] > 0; }
inline u32 setup() { u32 id = 0; return haveApm && R_SUCCEEDED(serviceDispatchOut(&apmSys, 7, id)) ? id : 0; } // the system's present configuration
inline Power power() { u32 m = 0; if (haveApm) serviceDispatchOut(&apm, 1, m); if (m) return Docked; PsmChargerType c = PsmChargerType_Unconnected; if (havePsm) psmGetChargerType(&c); return c == PsmChargerType_EnoughPower ? Charger : c == PsmChargerType_LowPower ? Usb : Handheld; }
inline u32 part(const Clock& c, int k) { return k == 0 ? c.cpu : k == 1 ? c.gpu : c.mem; }
inline bool same(u32 a, u32 b) { return (a > b ? a - b : b - a) < 2000000; }
inline bool apply(const Clock& c) { bool ok = true; for (int k = 0; k < 3; k++) { u32 to = nearest(steps[k], stepN[k], part(c, k), part(c, k)), now = 0; if (!to) continue; if (!get(k, now)) { ok = false; continue; } if (same(now, to)) continue; if (!set(k, to) || !get(k, now) || !same(now, to)) ok = false; } return ok; } // false: the console didn't take it
inline bool normal() { // back to what Nintendo's system would use right now
    Clock c; if (stockOf(setup(), c)) { bool ok = true; for (int k = 0; k < 3; k++) { u32 now = 0; if (get(k, now) && same(now, part(c, k))) continue; ok &= set(k, part(c, k)); } return ok; }
    u32 m = 0; return haveApm && R_SUCCEEDED(serviceDispatchOut(&apm, 1, m)) && R_SUCCEEDED(serviceDispatchIn(&apmSys, 0, m)); // a configuration we don't know: ask the system to choose again
}
inline bool above() { Clock c; if (!stockOf(setup(), c)) return false; for (int k = 0; k < 3; k++) { u32 now = 0; if (get(k, now) && now > part(c, k) + 2000000) return true; } return false; }
inline void sample(Sample& s) {
    s.ok = haveTs && R_SUCCEEDED(tsSessionGetTemperature(&soc, &s.soc)) && R_SUCCEEDED(tsSessionGetTemperature(&pcb, &s.pcb)); s32 t = 0; s.skin = haveTc && R_SUCCEEDED(tcGetSkinTemperatureMilliC(&t)) ? t / 1000.f : 0; u32 b = 100; PsmChargerType c = PsmChargerType_Unconnected; PsmBatteryVoltageState v = PsmBatteryVoltageState_Normal;
    if (havePsm) { psmGetBatteryChargePercentage(&b); psmGetChargerType(&c); if (R_FAILED(psmGetBatteryVoltageState(&v))) v = PsmBatteryVoltageState_Normal; } s.battery = int(b); s.plugged = c == PsmChargerType_EnoughPower || c == PsmChargerType_LowPower; s.weak = v != PsmBatteryVoltageState_Normal;
}
}
#endif
