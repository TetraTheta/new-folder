// ReSharper disable CppFunctionResultShouldBeUsed
#include <exdisp.h>
#include <filesystem>
#include <shlobj.h>
#include <shlwapi.h>
#include <sstream>
#include <string>
#include <windows.h>

#ifdef _MSC_VER
#include <atlbase.h>
#endif

static std::wstring CreateUniqueFolder(const std::wstring &dir) {
  const std::wstring base = L"새 폴더";
  std::wstring name = base;
  int idx = 1;

  const std::filesystem::path rootPath(dir);

  for (;;) { // this is same with 'while (true)'
    std::filesystem::path fullPath = rootPath / name;
    std::wstring pathStr = fullPath.wstring();

    if (CreateDirectoryW(pathStr.c_str(), nullptr)) return pathStr;

    if (const DWORD error = GetLastError(); error != ERROR_ALREADY_EXISTS) return L"";

    ++idx;
    std::wstringstream ss;
    ss << base << L" (" << idx << L")";
    name = ss.str();

    // Prevent infinite loop in weird scenarios
    if (idx > 1000) return L"";
  }
}

static bool PathToFileUrl(const std::wstring &path, std::wstring &outUrl) {
  wchar_t buf[MAX_PATH];
  DWORD len = std::size(buf);
  if (SUCCEEDED(UrlCreateFromPathW(path.c_str(), buf, &len, 0))) {
    outUrl.assign(buf);
    return true;
  }
  return false;
}

static void SelectFolderInExplorer(const std::wstring &targetUrl, const std::wstring &leafName) {
#ifdef _MSC_VER
  // ATL-based implementation (MSVC)
  CComPtr<IShellWindows> shellWindows;
  if (FAILED(::CoCreateInstance(CLSID_ShellWindows, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&shellWindows)))) return;

  long count = 0;
  if (FAILED(shellWindows->get_Count(&count)) || count <= 0) return;

  for (long i = 0; i < count; ++i) {
    CComVariant idx(i);
    CComPtr<IDispatch> disp;
    if (FAILED(shellWindows->Item(idx, &disp)) || !disp) continue;
    CComPtr<IWebBrowser2> web;
    if (FAILED(disp->QueryInterface(IID_PPV_ARGS(&web))) || !web) continue;
    CComBSTR locBstr;
    if (FAILED(web->get_LocationURL(&locBstr)) || !locBstr) continue;
    if (_wcsicmp(locBstr, targetUrl.c_str()) == 0) {
      CComPtr<IDispatch> doc;
      if (SUCCEEDED(web->get_Document(&doc)) && doc) {
        CComPtr<IShellFolderViewDual> view;
        if (SUCCEEDED(doc->QueryInterface(IID_PPV_ARGS(&view))) && view) {
          CComPtr<Folder> folder;
          if (SUCCEEDED(view->get_Folder(&folder)) && folder) {
            if (CComBSTR leafBstr(leafName.c_str()); leafBstr) {
              CComPtr<FolderItem> item;
              if (SUCCEEDED(folder->ParseName(leafBstr, &item)) && item) {
                CComVariant sel(item); // CComVariant accepts IUnknown*, AddRef's it
                constexpr long SVSI_EDIT = 0x3;
                view->SelectItem(&sel, SVSI_EDIT);
              }
            }
          }
        }
      }
      break;
    }
  }
#else
  // Plain COM implementation (MinGW / non-MSVC)
  IShellWindows *shellWindows = nullptr;
  if (FAILED(CoCreateInstance(CLSID_ShellWindows, nullptr, CLSCTX_ALL, IID_IShellWindows, reinterpret_cast<void **>(&shellWindows)))) return;

  long count = 0;
  shellWindows->get_Count(&count);
  for (long i = 0; i < count; ++i) {
    VARIANT v;
    VariantInit(&v);
    v.vt = VT_I4;
    v.lVal = i;

    IDispatch *disp = nullptr;
    if (FAILED(shellWindows->Item(v, &disp)) || !disp) {
      VariantClear(&v);
      continue;
    }

    IWebBrowser2 *web = nullptr;
    if (SUCCEEDED(disp->QueryInterface(IID_IWebBrowser2, reinterpret_cast<void **>(&web))) && web) {
      BSTR loc = nullptr;
      if (SUCCEEDED(web->get_LocationURL(&loc)) && loc) {
        if (_wcsicmp(loc, targetUrl.c_str()) == 0) {
          IDispatch *doc = nullptr;
          if (SUCCEEDED(web->get_Document(&doc)) && doc) {
            IShellFolderViewDual *view = nullptr;
            if (SUCCEEDED(doc->QueryInterface(IID_IShellFolderViewDual, reinterpret_cast<void **>(&view))) && view) {
              Folder *folder = nullptr;
              if (SUCCEEDED(view->get_Folder(&folder)) && folder) {
                if (BSTR leafBstr = SysAllocString(leafName.c_str())) {
                  FolderItem *item = nullptr;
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
                }
                folder->Release();
              }
              view->Release();
            }
            doc->Release();
          }
          SysFreeString(loc);
          web->Release();
          disp->Release();
          VariantClear(&v);
          break;
        }
        SysFreeString(loc);
      }
      web->Release();
    }
    disp->Release();
    VariantClear(&v);
  }

  shellWindows->Release();
#endif
}

// Wrapper for MinGW
#ifndef _MSC_VER
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR, int nShowCmd) {
  return wWinMain(hInstance, hPrevInstance, GetCommandLineW(), nShowCmd);
}
#endif

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
  if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 0;

  int argc = 0;
  const LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);

  std::wstring targetDir;
  if (argc >= 2 && argv && argv[1] && *argv[1])
    targetDir = argv[1];
  else {
    wchar_t cwd[MAX_PATH];
    GetCurrentDirectoryW(MAX_PATH, cwd);
    targetDir = cwd;
  }

  if (argv) LocalFree(*argv);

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

  const std::wstring leafName = std::filesystem::path(newFolderPath).filename().wstring();

  SelectFolderInExplorer(targetUrl, leafName);

  CoUninitialize();
  return 0;
}
