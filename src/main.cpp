// ReSharper disable CppParameterMayBeConst
#ifndef _WINDLL // NOLINT(*-reserved-identifier)
#define _WINDLL
#endif
#include <atlbase.h>
#include <atlcom.h>
#include "DBE.h"

class CNFM : public CAtlDllModuleT<CNFM> {};

CNFM g_AtlModule;

extern "C" BOOL WINAPI DllMain(HINSTANCE, DWORD dwReason, LPVOID lpReserved) {
  return g_AtlModule.DllMain(dwReason, lpReserved);
}

extern "C" HRESULT WINAPI DllCanUnloadNow() {
  return g_AtlModule.DllCanUnloadNow();
}
#pragma comment(linker, "/export:DllCanUnloadNow,PRIVATE")

extern "C" HRESULT WINAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, LPVOID* ppv) {
  return g_AtlModule.DllGetClassObject(rclsid, riid, ppv);
}
#pragma comment(linker, "/export:DllGetClassObject,PRIVATE")

extern "C" HRESULT WINAPI DllRegisterServer() {
  return g_AtlModule.DllRegisterServer(FALSE);
}
#pragma comment(linker, "/export:DllRegisterServer,PRIVATE")

extern "C" HRESULT WINAPI DllUnregisterServer() {
  return g_AtlModule.DllUnregisterServer(FALSE);
}
#pragma comment(linker, "/export:DllUnregisterServer,PRIVATE")

OBJECT_ENTRY_AUTO(CLSID_DBE, CDBE)
