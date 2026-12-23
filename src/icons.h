#pragma once

#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <commctrl.h>
#include <commoncontrols.h>
#include <string>

namespace desk {

// The caller initializes COM and owns the returned HICON (DestroyIcon).
// Ask the shell about individual items only for local application icons.
// Documents, directories, URL files and cloud placeholders use type icons.
inline HICON loadIcon(const std::wstring& path, bool directory, int pixels) {
    const auto dot = path.find_last_of(L'.');
    const auto slash = path.find_last_of(L"\\/");
    const wchar_t* ext = L"";
    if (!directory && dot != std::wstring::npos &&
        (slash == std::wstring::npos || dot > slash) && path.size() - dot <= 32)
        ext = path.c_str() + dot;

    bool local = false;
    if ((!lstrcmpiW(ext, L".lnk") || !lstrcmpiW(ext, L".exe") || !lstrcmpiW(ext, L".ico")) &&
        path.size() >= 3 && path.size() < MAX_PATH && path[1] == L':' &&
        (path[2] == L'\\' || path[2] == L'/')) {
        const wchar_t drive[] = {path[0], L':', L'\\', 0};
        if (GetDriveTypeW(drive) == DRIVE_FIXED) {
            const DWORD attr = GetFileAttributesW(path.c_str());
            // RECALL_ON_OPEN and RECALL_ON_DATA_ACCESS may be absent in older SDKs.
            constexpr DWORD avoid = FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_OFFLINE |
                                    0x00040000u | 0x00400000u;
            local = attr != INVALID_FILE_ATTRIBUTES && !(attr & avoid);
        }
    }

    const wchar_t* type = directory ? L"folder" : (*ext ? ext : L"file");
    const DWORD attrs = directory ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
    const wchar_t* name = local ? path.c_str() : type;
    UINT flags = local ? 0u : SHGFI_USEFILEATTRIBUTES;
    SHFILEINFOW info{};
    if (pixels > 32 && SHGetFileInfoW(name, attrs, &info, sizeof info, flags | SHGFI_SYSICONINDEX)) {
        IImageList* list = nullptr;
        if (SUCCEEDED(SHGetImageList(SHIL_EXTRALARGE, __uuidof(IImageList),
                                     reinterpret_cast<void**>(&list))) && list) {
            HICON icon = nullptr;
            list->GetIcon(info.iIcon, ILD_TRANSPARENT, &icon);
            list->Release();
            if (icon) return icon;
        }
    }

    const UINT standard = SHGFI_ICON | SHGFI_LARGEICON;
    if (SHGetFileInfoW(name, attrs, &info, sizeof info, flags | standard)) return info.hIcon;
    if (local && SHGetFileInfoW(type, attrs, &info, sizeof info, SHGFI_USEFILEATTRIBUTES | standard))
        return info.hIcon;
    return nullptr;
}

} // namespace desk
