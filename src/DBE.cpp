// ReSharper disable CppParameterMayBeConst
// ReSharper disable CppLocalVariableMayBeConst
#include "DBE.h"
#include <shellapi.h>
#include <format>

namespace fs = std::filesystem;

HRESULT WINAPI CDBE::UpdateRegistry(BOOL bRegister) noexcept {
  CComPtr<IRegistrar> pRegistrar;
  HRESULT hr = CoCreateInstance(CLSID_Registrar, nullptr, CLSCTX_INPROC_SERVER, IID_IRegistrar, (void**)&pRegistrar);
  if (FAILED(hr)) return hr;

  wchar_t rawPath[MAX_PATH];
  GetModuleFileNameW(_AtlBaseModule.GetModuleInstance(), rawPath, MAX_PATH);

  std::wstring escapedPath;
  for (wchar_t c : std::wstring(rawPath)) {
    if (c == L'\\') escapedPath += L"\\\\";
    else escapedPath += c;
  }
  pRegistrar->AddReplacement(L"MODULE", escapedPath.c_str());

  static auto szScript =
          L"HKCR { "
          L"  NoRemove CLSID { "
          L"    ForceRemove {0c2f003b-4328-486f-bc9a-49d1af3f170f} = s 'NewFolderExt' { "
          L"      InprocServer32 = s '%MODULE%' { "
          L"        val ThreadingModel = s 'Apartment' "
          L"      } "
          L"    } "
          L"  } "
          L"  NoRemove Directory { "
          L"    NoRemove Background { "
          L"      NoRemove shellex { "
          L"        NoRemove ContextMenuHandlers { "
          L"          ForceRemove NewFolderExt = s '{0c2f003b-4328-486f-bc9a-49d1af3f170f}' "
          L"        } "
          L"      } "
          L"    } "
          L"  } "
          L"}";

  return bRegister ? pRegistrar->StringRegister(szScript) : pRegistrar->StringUnregister(szScript);
}

STDMETHODIMP CDBE::Initialize(LPCITEMIDLIST pidlFolder, IDataObject*, HKEY) {
  wchar_t path[MAX_PATH];
  if (SHGetPathFromIDListW(pidlFolder, path)) {
    m_path = path;
    return S_OK;
  }
  return E_FAIL;
}

HBITMAP CDBE::GetIconAsBitmap(const wchar_t* path, const int index) {
  HICON hIcon = nullptr;
  if (ExtractIconExW(path, index, nullptr, &hIcon, 1) == 0 || !hIcon) return nullptr;

  HDC hdc = GetDC(nullptr);
  HDC hMemDC = CreateCompatibleDC(hdc);
  HBITMAP hBitmap = CreateCompatibleBitmap(hdc, 16, 16);
  auto hOldBmp = static_cast<HBITMAP>(SelectObject(hMemDC, hBitmap));

  RECT rect = {0, 0, 16, 16};
  FillRect(hMemDC, &rect, reinterpret_cast<HBRUSH>((COLOR_MENU + 1)));
  DrawIconEx(hMemDC, 0, 0, hIcon, 16, 16, 0, nullptr, DI_NORMAL);

  SelectObject(hMemDC, hOldBmp);
  DeleteDC(hMemDC);
  ReleaseDC(nullptr, hdc);
  DestroyIcon(hIcon);
  return hBitmap;
}

STDMETHODIMP CDBE::QueryContextMenu(HMENU hMenu, UINT indexMenu, UINT idCmdFirst, UINT, UINT uFlags) {
  if (uFlags & CMF_DEFAULTONLY) return MAKE_HRESULT(SEVERITY_SUCCESS, 0, 0);

  if (!m_hFolderBmp) m_hFolderBmp = GetIconAsBitmap(L"explorer.exe", 0);
  if (!m_hCmdBmp) m_hCmdBmp = GetIconAsBitmap(L"cmd.exe", 0);

  UINT uMenuIndex = 0;

  auto AddItem = [&](UINT idOffset, const wchar_t* text, HBITMAP hBmp, bool shiftOnly) {
    if (shiftOnly && !(GetKeyState(VK_SHIFT) & 0x8000)) return false;

    MENUITEMINFOW mii = {sizeof(mii)};
    mii.fMask = MIIM_ID | MIIM_STRING | MIIM_STATE | (hBmp ? MIIM_BITMAP : 0);
    mii.wID = idCmdFirst + idOffset;
    mii.fState = MFS_ENABLED;
    mii.dwTypeData = const_cast<LPWSTR>(text);
    mii.hbmpItem = hBmp;

    return InsertMenuItemW(hMenu, uMenuIndex++, TRUE, &mii) != 0;
  };

  int count = 0;
  if (AddItem(0, L"새 폴더(&N)", m_hFolderBmp, false)) count++;
  if (AddItem(1, L"명령 프롬프트(&C)", m_hCmdBmp, false)) count++;
  if (AddItem(2, L"명령 프롬프트 (Admin)", m_hCmdBmp, true)) count++;

  return MAKE_HRESULT(SEVERITY_SUCCESS, 0, count);
}

STDMETHODIMP CDBE::InvokeCommand(LPCMINVOKECOMMANDINFO pici) {
  if (HIWORD(pici->lpVerb)) return E_INVALIDARG;

  switch (LOWORD(pici->lpVerb)) {
  case 0: {
    for (int i = 1; i < 1000; ++i) {
      std::wstring name = i == 1 ? L"새 폴더" : std::format(L"새 폴더 ({})", i);
      if (std::error_code ec; fs::create_directory(m_path / name, ec)) {
        SHChangeNotify(SHCNE_MKDIR, SHCNF_PATHW, (m_path / name).c_str(), nullptr);
        break;
      }
    }
    return S_OK;
  }
  case 1:
  case 2: {
    // CMD
    SHELLEXECUTEINFOW sei = {sizeof(sei)};
    sei.lpVerb = (LOWORD(pici->lpVerb) == 2) ? L"runas" : nullptr;
    sei.lpFile = L"cmd.exe";
    sei.lpDirectory = m_path.c_str();
    sei.nShow = SW_SHOWNORMAL;
    ShellExecuteExW(&sei);
    return S_OK;
  }
  default: ;
  }
  return E_FAIL;
}

STDMETHODIMP CDBE::GetCommandString(UINT_PTR, UINT, UINT*, LPSTR, UINT) { return E_NOTIMPL; }
