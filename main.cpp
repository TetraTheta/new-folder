#include <windows.h>
#include <shlwapi.h>
#include <shlobj.h>
#include <exdisp.h>
#include <comdef.h>
#include <sstream>
#include <oleauto.h>
#include <string>
#include <vector>
#include <filesystem>
#include <chrono>

static std::wstring CreateUniqueFolder(const std::wstring &dir) {
  const std::wstring base = L"새 폴더";
  std::wstring name = base;
  int idx = 1;
  std::wstring path;
  while (true) {
    path = dir + L"\\" + name;
    if (CreateDirectoryW(path.c_str(), nullptr)) return path;
    if (GetLastError() != ERROR_ALREADY_EXISTS) return path;
    ++idx;
    std::wstringstream ss;
    ss << base << L" (" << idx << L")";
    name = ss.str();
  }
}

static bool PathToFileUrl(const std::wstring &path, std::wstring &outUrl) {
  wchar_t buf[MAX_PATH];
  DWORD len = std::size(buf);
  if (SUCCEEDED(UrlCreateFromPathW(path.c_str(), buf, &len, 0))) {
    outUrl = buf;
    return true;
  }
  return false;
}

// Wrapper for MinGW
#ifndef _MSC_VER
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR, int nShowCmd) {
  return wWinMain(hInstance, hPrevInstance, GetCommandLineW(), nShowCmd);
}
#endif

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
  HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  if (FAILED(hr)) return 0;

  int argc = 0;
  const LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);

  std::wstring targetDir;
  if (argc >= 2 && argv[1] && wcslen(argv[1]) > 0) targetDir = argv[1];
  else {
    wchar_t buf[MAX_PATH];
    GetCurrentDirectoryW(MAX_PATH, buf);
    targetDir = buf;
  }

  const std::wstring newFolderPath = CreateUniqueFolder(targetDir);
  if (newFolderPath.empty()) {
    CoUninitialize();
    return 0;
  }

  SHChangeNotify(SHCNE_MKDIR, SHCNF_PATH, newFolderPath.c_str(), nullptr);
  std::wstring targetUrl;
  if (!PathToFileUrl(targetDir, targetUrl)) {
    CoUninitialize();
    return 0;
  }

  IShellWindows* shellWindows = nullptr;
  hr = CoCreateInstance(CLSID_ShellWindows, nullptr, CLSCTX_ALL, IID_IShellWindows, reinterpret_cast<void**>(&shellWindows));
  if (SUCCEEDED(hr) && shellWindows) {
    long count = 0;
    shellWindows->get_Count(&count);
    for (long i = 0; i < count; ++i) {
      VARIANT v;
      VariantInit(&v);
      v.vt = VT_I4;
      v.lVal = i;

      IDispatch* disp = nullptr;
      if (FAILED(shellWindows->Item(v, &disp)) || !disp) continue;

      IWebBrowser2* web = nullptr;
      if (SUCCEEDED(disp->QueryInterface(IID_IWebBrowser2, reinterpret_cast<void**>(&web))) && web) {
        BSTR loc = nullptr;
        if (SUCCEEDED(web->get_LocationURL(&loc)) && loc) {
          if (_wcsicmp(loc, targetUrl.c_str()) == 0) {
            IDispatch* doc = nullptr;
            if (SUCCEEDED(web->get_Document(&doc)) && doc) {
              IShellFolderViewDual* view = nullptr;
              if (SUCCEEDED(doc->QueryInterface(IID_IShellFolderViewDual, reinterpret_cast<void**>(&view))) && view) {
                Folder* folder = nullptr;
                if (SUCCEEDED(view->get_Folder(&folder)) && folder) {
                  size_t pos = newFolderPath.find_last_of(L"\\/");
                  std::wstring leaf = pos == std::wstring::npos ? newFolderPath : newFolderPath.substr(pos + 1);
                  FolderItem* item = nullptr;
                  BSTR leafBstr = SysAllocString(leaf.c_str());
                  if (SUCCEEDED(folder->ParseName(leafBstr, &item)) && item) {
                    VARIANT sel;
                    VariantInit(&sel);
                    sel.vt = VT_UNKNOWN;
                    sel.punkVal = item;
                    item->AddRef();

                    constexpr int SVSI_EDIT = 0x3;
                    view->SelectItem(&sel, SVSI_EDIT);

                    VariantClear(&sel);
                    item->Release();
                  }
                  SysFreeString(leafBstr);
                  folder->Release();
                }
                view->Release();
              }
              doc->Release();
            }
            SysFreeString(loc);
            web->Release();
            disp->Release();
            break;
          }
          SysFreeString(loc);
        }
        web->Release();
      }
      disp->Release();
    }
    shellWindows->Release();
  }

  CoUninitialize();
  return 0;
}
