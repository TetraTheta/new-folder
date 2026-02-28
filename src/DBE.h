#pragma once

#include <atlbase.h>
#include <atlcom.h>
#include <shlobj.h>
#include <string>
#include <filesystem>
#include "Guids.h"

class ATL_NO_VTABLE CDBE :
  public CComObjectRootEx<CComSingleThreadModel>,
  public CComCoClass<CDBE, &CLSID_DBE>,
  public IShellExtInit,
  public IContextMenu {
public:
  CDBE() = default;
  //virtual ~CDBE() = default;

  static HRESULT WINAPI UpdateRegistry(BOOL bRegister) noexcept;

  BEGIN_COM_MAP(CDBE)
    COM_INTERFACE_ENTRY(IShellExtInit)
    COM_INTERFACE_ENTRY(IContextMenu)
  END_COM_MAP()

  // IShellExtInit
  STDMETHOD(Initialize)(LPCITEMIDLIST pidlFolder, IDataObject* pDataObj, HKEY hKeyProgID) override;

  // IContextMenu
  STDMETHOD(QueryContextMenu)(HMENU hMenu, UINT indexMenu, UINT idCmdFirst, UINT idCmdLast, UINT uFlags) override;
  STDMETHOD(InvokeCommand)(LPCMINVOKECOMMANDINFO pici) override;
  STDMETHOD(GetCommandString)(UINT_PTR idCmd, UINT uFlags, UINT* pwReserved, LPSTR pszName, UINT cchMax) override;

private:
  std::filesystem::path m_path;
  HBITMAP m_hFolderBmp = nullptr;
  HBITMAP m_hCmdBmp = nullptr;

  static HBITMAP GetIconAsBitmap(const wchar_t* path, int index);
};
