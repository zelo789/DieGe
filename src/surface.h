#pragma once

#include <windows.h>
#include <shlwapi.h>

// One instance on the UI thread. Never change Explorer preferences. The marker
// is a scalar on the exact list window and disappears if Explorer recreates it.
struct Surface {
private:
    static constexpr wchar_t marker[] = L"DieGe.Desktop.List.Hidden.v1";
    HWND tracked = nullptr, restoring = nullptr;
    ULONGLONG lastHide = 0, lastShow = 0;

    static DWORD pid(HWND w) {
        DWORD id = 0;
        if (w) GetWindowThreadProcessId(w, &id);
        return id;
    }
    static bool isClass(HWND w, const wchar_t* name) {
        wchar_t cls[48]{};
        return w && GetClassNameW(w, cls, 48) && lstrcmpW(cls, name) == 0;
    }
    static bool desktopList(HWND w) {
        if (!isClass(w, L"SysListView32")) return false;
        HWND view = GetParent(w);
        if (!isClass(view, L"SHELLDLL_DefView")) return false;
        HWND host = GetParent(view);
        DWORD shell = pid(GetShellWindow());
        return shell && pid(w) == shell && pid(view) == shell && pid(host) == shell &&
               (isClass(host, L"Progman") || isClass(host, L"WorkerW"));
    }
    static HWND childList(HWND host) {
        HWND view = host ? FindWindowExW(host, nullptr, L"SHELLDLL_DefView", nullptr) : nullptr;
        HWND list = view ? FindWindowExW(view, nullptr, L"SysListView32", nullptr) : nullptr;
        return desktopList(list) ? list : nullptr;
    }
    static HWND findList() {
#ifdef DIEGE_TEST
        return nullptr; // Verification builds cannot affect the actual desktop.
#else
        HWND shell = GetShellWindow();
        if (!shell) return nullptr;
        if (HWND w = childList(shell)) return w;
        const DWORD id = pid(shell);
        HWND h = nullptr;
        while ((h = FindWindowExW(nullptr, h, L"WorkerW", nullptr))) {
            if (pid(h) == id) {
                if (HWND w = childList(h)) return w;
            }
        }
        return nullptr;
#endif
    }
    static bool userHidden() {
        return SHRegGetBoolUSValueW(
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced",
            L"HideIcons", FALSE, FALSE) != FALSE;
    }
    static DWORD owner(HWND w) {
        return static_cast<DWORD>(reinterpret_cast<ULONG_PTR>(GetPropW(w, marker)));
    }
    static bool disappeared(DWORD id) {
        HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, id);
        if (!process) return GetLastError() == ERROR_INVALID_PARAMETER;
        const bool dead = WaitForSingleObject(process, 0) == WAIT_OBJECT_0;
        CloseHandle(process);
        return dead;
    }
    void release(HWND w, DWORD id) {
        if (!id || !desktopList(w) || owner(w) != id) return;
        if (!userHidden()) {
            // Queue a show even when the earlier hide has not been handled yet.
            if (!ShowWindowAsync(w, SW_SHOWNA)) return; // Keep the recovery marker.
            restoring = w;
            lastShow = GetTickCount64();
        }
        if (owner(w) == id) RemovePropW(w, marker);
    }

public:
    HWND host() const {
        HWND list=desktopList(tracked)?tracked:findList();
        return list ? GetAncestor(list,GA_ROOT) : nullptr;
    }

    // Call once, after acquiring the single-instance mutex and before hide().
    void recover() {
        HWND w = findList();
        if (!w) return;
        const DWORD id = owner(w);
        if (id && id != GetCurrentProcessId() && disappeared(id)) release(w, id);
    }

    // True when already hidden or when Explorer accepted an asynchronous hide.
    bool hide() {
        HWND w = findList();
        if (!w) return false;
        if (tracked && tracked != w) restore();
        tracked = w;
        const DWORD old = owner(w), self = GetCurrentProcessId();
        if (old && old != self) return false;
        const bool showPending = restoring == w && GetTickCount64() - lastShow < 1000;
        if (userHidden() || (!IsWindowVisible(w) && !showPending)) return true;

        if (!old && !SetPropW(w, marker, reinterpret_cast<HANDLE>(ULONG_PTR(self)))) return false;
        if (!ShowWindowAsync(w, SW_HIDE)) {
            if (!old && owner(w) == self) RemovePropW(w, marker);
            return false;
        }
        lastHide = GetTickCount64();
        restoring = nullptr;
        return true;
    }

    // Observed state, including icons hidden by the user before startup.
    bool hidden() const {
        HWND w = desktopList(tracked) ? tracked : findList();
        return w && !IsWindowVisible(w);
    }

    // Optional check while panels are active, e.g. after TaskbarCreated.
    bool needsRefresh() const {
        return !desktopList(tracked) ||
               (IsWindowVisible(tracked) && GetTickCount64() - lastHide >= 350 && !userHidden());
    }

    void restore() {
        if (tracked) release(tracked, GetCurrentProcessId());
        tracked = nullptr;
    }
};
