# new-folder

Simple directory creator that does the same thing that 'New - Folder' context menu item does.

I've created it because I want to use that functionality in other context menus.

## Usage

Save this content as a `.reg` file.

```reg
Windows Registry Editor Version 5.00

[HKEY_CURRENT_USER\Software\Classes\Directory\Background\shell\99NewFolder]
"MUIVerb"="New Folder(&N)"
"Icon"="%SystemRoot%\\explorer.exe"
"Position"="Top"
[HKEY_CURRENT_USER\Software\Classes\Directory\Background\shell\99NewFolder\command]
@="\"C:\\bin\\new-folder.exe\" \"%V\""
```

Modify the content to match the path where `new-folder.exe` is located, then run the `.reg` file.

## Build

You need either one of these:

* Visual Studio 2026 (or corresponding Visual Studio Build Tool)
* [MinGW-w64](https://winlibs.com/)

Then, run `build_windows.cmd`.
