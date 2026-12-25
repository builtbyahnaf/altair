// =============================================================================
// Altair Uninstaller - Modern Windows UI
// A sleek, minimalistic uninstaller for the Altair build system.
// =============================================================================

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <d2d1.h>
#include <d2d1helper.h>
#include <dwrite.h>
#include <wincodec.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <uxtheme.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <algorithm>
#include <memory>
#include <cmath>

#include "installer_safety.h"

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "ole32.lib")

namespace Color {
    static const D2D1_COLOR_F Background    = D2D1::ColorF(0x0D1B2A);
    static const D2D1_COLOR_F Panel         = D2D1::ColorF(0x0A1520);
    static const D2D1_COLOR_F Surface       = D2D1::ColorF(0x11243A);
    static const D2D1_COLOR_F SurfaceLight  = D2D1::ColorF(0x162F4F);
    static const D2D1_COLOR_F Indigo1       = D2D1::ColorF(0x4D4A9F);
    static const D2D1_COLOR_F Indigo2       = D2D1::ColorF(0x6A62B8);
    static const D2D1_COLOR_F Blue1         = D2D1::ColorF(0x7EA3E2);
    static const D2D1_COLOR_F Violet1       = D2D1::ColorF(0xA98CE8);
    static const D2D1_COLOR_F Violet2       = D2D1::ColorF(0x9A86E0);
    static const D2D1_COLOR_F White         = D2D1::ColorF(D2D1::ColorF::White);
    static const D2D1_COLOR_F TextPrimary   = D2D1::ColorF(0xF0F4FF);
    static const D2D1_COLOR_F TextSecondary = D2D1::ColorF(0x8A9FBF);
    static const D2D1_COLOR_F TextMuted     = D2D1::ColorF(0x4A6080);
    static const D2D1_COLOR_F Accent        = D2D1::ColorF(0x7A6FE0);
    static const D2D1_COLOR_F AccentBorder  = D2D1::ColorF(0x4A4A9A);
    static const D2D1_COLOR_F Separator     = D2D1::ColorF(0x1A2D45);
    static const D2D1_COLOR_F ProgressBg    = D2D1::ColorF(0x0F1E30);
    static const D2D1_COLOR_F Success       = D2D1::ColorF(0x5BC899);
    static const D2D1_COLOR_F Danger        = D2D1::ColorF(0xDF5252);
}

static const int WINDOW_W = 1000;
static const int WINDOW_H = 600;
static const int SIDEBAR_W = 280;
static const int TITLEBAR_H = 52;

static const int ID_BTN_UNINSTALL = 201;
static const int ID_BTN_CANCEL    = 202;
static const int ID_TIMER_ANIM    = 1;
static const UINT WM_UNINSTALL_PROGRESS = WM_USER + 10;
static const UINT WM_UNINSTALL_COMPLETE = WM_USER + 11;

enum UninstallPage {
    PAGE_CONFIRM = 0,
    PAGE_UNINSTALLING,
    PAGE_COMPLETE
};

static HWND g_hWnd = nullptr;
static HINSTANCE g_hInst = nullptr;
static ID2D1Factory* g_d2dFactory = nullptr;
static ID2D1HwndRenderTarget* g_renderTarget = nullptr;
static IDWriteFactory* g_dwFactory = nullptr;
static IWICImagingFactory* g_wicFactory = nullptr;
static ID2D1Bitmap* g_logoBitmap = nullptr;

// Resource ID for the embedded logo PNG
#define IDR_LOGO_PNG 2

static ID2D1SolidColorBrush* g_brushWhite = nullptr;
static ID2D1SolidColorBrush* g_brushBg = nullptr;
static ID2D1SolidColorBrush* g_brushSurface = nullptr;
static ID2D1SolidColorBrush* g_brushSurfaceLight = nullptr;
static ID2D1SolidColorBrush* g_brushAccent = nullptr;
static ID2D1SolidColorBrush* g_brushTextPri = nullptr;
static ID2D1SolidColorBrush* g_brushTextSec = nullptr;
static ID2D1SolidColorBrush* g_brushTextMuted = nullptr;
static ID2D1SolidColorBrush* g_brushSeparator = nullptr;
static ID2D1SolidColorBrush* g_brushProgressBg = nullptr;
static ID2D1SolidColorBrush* g_brushSuccess = nullptr;
static ID2D1SolidColorBrush* g_brushPanel = nullptr;
static ID2D1SolidColorBrush* g_brushAccentBorder = nullptr;
static ID2D1SolidColorBrush* g_brushDanger = nullptr;
static ID2D1LinearGradientBrush* g_brushSidebarGrad = nullptr;
static ID2D1LinearGradientBrush* g_brushProgressGrad = nullptr;

static UninstallPage g_currentPage = PAGE_CONFIRM;
static float g_progress = 0.0f;
static float g_animT = 0.0f;
static std::wstring g_installPath;
static std::wstring g_statusText = L"Preparing uninstallation...";
static HWND g_hBtnAction = nullptr;
static HWND g_hBtnCancel = nullptr;
static HFONT g_hBtnFont = nullptr;
static bool g_hoverCloseBtn = false;
static bool g_hoverMinBtn   = false;

static D2D1_RECT_F RectF(float l, float t, float r, float b) { return D2D1::RectF(l, t, r, b); }
static D2D1_ROUNDED_RECT RoundedRect(float l, float t, float r, float b, float rx, float ry = -1.f) {
    D2D1_ROUNDED_RECT rr;
    rr.rect = D2D1::RectF(l, t, r, b);
    rr.radiusX = rx;
    rr.radiusY = (ry < 0) ? rx : ry;
    return rr;
}
static D2D1_ELLIPSE Ellipse(float cx, float cy, float rx, float ry) {
    D2D1_ELLIPSE e;
    e.point = D2D1::Point2F(cx, cy);
    e.radiusX = rx;
    e.radiusY = ry;
    return e;
}

// ---------------------------------------------------------------------------
// UAC Elevation Helpers
// ---------------------------------------------------------------------------
static bool IsElevated() {
    BOOL elevated = FALSE;
    HANDLE token  = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        TOKEN_ELEVATION elev = {};
        DWORD cbSize = sizeof(elev);
        if (GetTokenInformation(token, TokenElevation, &elev, cbSize, &cbSize))
            elevated = elev.TokenIsElevated;
        CloseHandle(token);
    }
    return elevated != FALSE;
}

static bool RelaunchElevated() {
    std::wstring exePath = altair::installer::GetCurrentExecutablePath();
    if (exePath.empty()) return false;

    SHELLEXECUTEINFOW sei = {};
    sei.cbSize       = sizeof(sei);
    sei.lpVerb       = L"runas";
    sei.lpFile       = exePath.c_str();
    sei.nShow        = SW_NORMAL;
    sei.fMask        = SEE_MASK_NOASYNC;
    return ShellExecuteExW(&sei) != FALSE;
}

static std::wstring ReadInstallLocationFromHive(HKEY hRoot, const wchar_t* subKey) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(hRoot, subKey, 0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return {};
    DWORD type = 0;
    DWORD cbData = 0;
    LSTATUS st = RegQueryValueExW(hKey, L"InstallLocation", nullptr, &type, nullptr, &cbData);
    if (st != ERROR_SUCCESS || cbData == 0 || (type != REG_SZ && type != REG_EXPAND_SZ)) {
        RegCloseKey(hKey);
        return {};
    }
    std::vector<wchar_t> buf(cbData / sizeof(wchar_t) + 2, L'\0');
    st = RegQueryValueExW(hKey, L"InstallLocation", nullptr, &type,
                          reinterpret_cast<LPBYTE>(buf.data()), &cbData);
    RegCloseKey(hKey);
    if (st != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ))
        return {};
    size_t len = wcsnlen(buf.data(), buf.size());
    return std::wstring(buf.data(), len);
}

static bool ResolveAndValidateUninstallTarget(std::wstring& outInstallDir,
                                              bool& outRequiresAdmin,
                                              std::wstring& outError) {
    outInstallDir.clear();
    outRequiresAdmin = false;
    outError.clear();

    const std::wstring exePath = altair::installer::GetCurrentExecutablePath();
    const std::wstring candidateDir = altair::installer::ParentDirectoryOf(exePath);

    const std::wstring hklmLoc = ReadInstallLocationFromHive(
        HKEY_LOCAL_MACHINE,
        L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Altair");
    const std::wstring hkcuLoc = ReadInstallLocationFromHive(
        HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Altair");

    std::vector<std::wstring> registered;
    if (!hklmLoc.empty()) registered.push_back(hklmLoc);
    if (!hkcuLoc.empty()) registered.push_back(hkcuLoc);

    if (!altair::installer::ValidateUninstallDirectory(
            candidateDir, registered, outInstallDir, outError)) {
        return false;
    }

    const std::wstring hklmCanon = altair::installer::CanonicalizePath(hklmLoc);
    const bool matchesMachineInstall =
        !hklmCanon.empty() &&
        altair::installer::EqualsPathInsensitive(outInstallDir, hklmCanon);
    outRequiresAdmin =
        matchesMachineInstall || !altair::installer::IsDirectoryWritable(outInstallDir);
    return true;
}

// Load the logo PNG embedded as RCDATA into a D2D bitmap via WIC
static HRESULT LoadLogoFromResource() {
    if (!g_wicFactory || !g_renderTarget || !g_hInst) return E_FAIL;

    HRSRC hRes = FindResourceW(g_hInst, MAKEINTRESOURCEW(IDR_LOGO_PNG), RT_RCDATA);
    if (!hRes) return E_FAIL;
    HGLOBAL hGlobal = LoadResource(g_hInst, hRes);
    if (!hGlobal) return E_FAIL;
    void*  pData = LockResource(hGlobal);
    DWORD  size  = SizeofResource(g_hInst, hRes);
    if (!pData || !size) return E_FAIL;

    IWICStream* pStream = nullptr;
    HRESULT hr = g_wicFactory->CreateStream(&pStream);
    if (SUCCEEDED(hr))
        hr = pStream->InitializeFromMemory(reinterpret_cast<BYTE*>(pData), size);

    IWICBitmapDecoder*     decoder   = nullptr;
    IWICBitmapFrameDecode* frame     = nullptr;
    IWICFormatConverter*   converter = nullptr;

    if (SUCCEEDED(hr))
        hr = g_wicFactory->CreateDecoderFromStream(pStream, nullptr,
             WICDecodeMetadataCacheOnLoad, &decoder);
    if (SUCCEEDED(hr)) hr = decoder->GetFrame(0, &frame);
    if (SUCCEEDED(hr)) hr = g_wicFactory->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr)) hr = converter->Initialize(frame,
             GUID_WICPixelFormat32bppPBGRA,
             WICBitmapDitherTypeNone, nullptr, 0.f,
             WICBitmapPaletteTypeMedianCut);
    if (SUCCEEDED(hr))
        hr = g_renderTarget->CreateBitmapFromWicBitmap(converter, &g_logoBitmap);

    if (converter) converter->Release();
    if (frame)     frame->Release();
    if (decoder)   decoder->Release();
    if (pStream)   pStream->Release();
    return hr;
}

static bool RemoveFromPathSafely(const std::wstring& dirToRemove, bool perUser) {
    return altair::installer::RemoveFromPathRegistrySafe(dirToRemove, perUser);
}

static DWORD WINAPI UninstallWorkerThread(LPVOID lpParam) {
    HWND hWnd = (HWND)lpParam;
    Sleep(300);

    // Defense-in-depth re-validation before modifying PATH, registry, or files.
    std::wstring verifiedDir;
    bool unusedAdmin = false;
    std::wstring err;
    if (!ResolveAndValidateUninstallTarget(verifiedDir, unusedAdmin, err) ||
        !altair::installer::EqualsPathInsensitive(verifiedDir, g_installPath)) {
        PostMessageW(hWnd, WM_UNINSTALL_PROGRESS, 0,
                     (LPARAM)L"Aborted: install directory validation failed.");
        return 1;
    }

    // 1. Remove PATH entries
    PostMessageW(hWnd, WM_UNINSTALL_PROGRESS, 20, (LPARAM)L"Cleaning environment PATH...");
    RemoveFromPathSafely(g_installPath, true);  // HKCU
    if (IsElevated()) {
        RemoveFromPathSafely(g_installPath, false); // HKLM
    }
    Sleep(200);

    // 2. Remove Registry entries
    PostMessageW(hWnd, WM_UNINSTALL_PROGRESS, 45, (LPARAM)L"Removing registry uninstall keys...");
    if (IsElevated()) {
        RegDeleteKeyW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Altair");
    }
    RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Altair");
    Sleep(200);

    // 3. Remove only Altair's own flat-layout files (never following NTFS
    //    junctions/reparse points and never wiping unrelated user files).
    //    uninstall.exe removes itself after the UI closes.
    PostMessageW(hWnd, WM_UNINSTALL_PROGRESS, 70, (LPARAM)L"Removing Altair files...");
    for (const wchar_t* fileName : {L"altair.exe", L"README.md", L"LICENSE", L"SHA256SUMS.txt"}) {
        const std::wstring filePath = g_installPath + L"\\" + fileName;
        if (altair::installer::IsRegularFileNoReparse(filePath)) {
            DeleteFileW(altair::installer::ToExtendedPath(filePath).c_str());
        }
    }
    Sleep(300);

    PostMessageW(hWnd, WM_UNINSTALL_PROGRESS, 100, (LPARAM)L"Finalizing uninstallation...");
    Sleep(200);

    PostMessageW(hWnd, WM_UNINSTALL_COMPLETE, 0, 0);
    return 0;
}

static void ScheduleSelfDelete() {
    // Never invoke cmd.exe or `rd /s /q`. Perform in-process NTFS self-deletion
    // of uninstall.exe and remove the install directory only if it is empty.
    const std::wstring exePath = altair::installer::GetCurrentExecutablePath();
    if (exePath.empty() || g_installPath.empty()) return;

    const std::wstring exeParent =
        altair::installer::CanonicalizePath(altair::installer::ParentDirectoryOf(exePath));
    const std::wstring installCanon =
        altair::installer::CanonicalizePath(g_installPath);
    if (exeParent.empty() || installCanon.empty() ||
        !altair::installer::EqualsPathInsensitive(exeParent, installCanon)) {
        return;
    }

    const bool elevated = IsElevated();
    altair::installer::SafeSelfDeleteFile(exePath, elevated);
    // Non-recursive: succeeds only if g_installPath is completely empty and
    // is not a reparse point.
    altair::installer::RemoveDirectoryIfEmptyNoReparse(installCanon);
}

static void DrawStyledButton(const DRAWITEMSTRUCT* item) {
    if (!item || !item->hwndItem) return;
    const bool primary = (item->CtlID == ID_BTN_UNINSTALL);
    const bool disabled = (item->itemState & ODS_DISABLED) != 0;
    const bool pressed = (item->itemState & ODS_SELECTED) != 0;

    COLORREF fillColor = disabled ? RGB(45, 54, 70)
        : primary ? (pressed ? RGB(160, 40, 40) : RGB(190, 50, 50))
        : (pressed ? RGB(30, 48, 70) : RGB(20, 37, 56));
    COLORREF borderColor = disabled ? RGB(57, 67, 82)
        : primary ? RGB(220, 90, 90) : RGB(58, 78, 103);
    COLORREF textColor = disabled ? RGB(132, 145, 162) : RGB(242, 245, 255);

    if (g_currentPage == PAGE_COMPLETE && primary) {
        fillColor = pressed ? RGB(73, 63, 159) : RGB(101, 91, 206);
        borderColor = RGB(137, 127, 235);
    }

    HBRUSH fill = CreateSolidBrush(fillColor);
    HPEN border = CreatePen(PS_SOLID, 1, borderColor);

    // Erase button rect with the panel background color first so GDI's
    // RoundRect does not leave white artifacts in the (square) corner regions.
    HBRUSH bgBrush = CreateSolidBrush(RGB(0x0A, 0x15, 0x20));
    FillRect(item->hDC, &item->rcItem, bgBrush);
    DeleteObject(bgBrush);

    HGDIOBJ oldBrush = SelectObject(item->hDC, fill);
    HGDIOBJ oldPen = SelectObject(item->hDC, border);
    RoundRect(item->hDC, item->rcItem.left, item->rcItem.top,
        item->rcItem.right, item->rcItem.bottom, 12, 12);
    SelectObject(item->hDC, oldBrush);
    SelectObject(item->hDC, oldPen);
    DeleteObject(fill);
    DeleteObject(border);

    wchar_t label[80] = {};
    GetWindowTextW(item->hwndItem, label, ARRAYSIZE(label));
    RECT textRect = item->rcItem;
    HFONT font = (HFONT)SendMessageW(item->hwndItem, WM_GETFONT, 0, 0);
    HGDIOBJ oldFont = font ? SelectObject(item->hDC, font) : nullptr;
    SetBkMode(item->hDC, TRANSPARENT);
    SetTextColor(item->hDC, textColor);
    DrawTextW(item->hDC, label, -1, &textRect,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    if (oldFont) SelectObject(item->hDC, oldFont);
}

static HRESULT CreateDeviceResources() {
    if (g_renderTarget) return S_OK;
    RECT rc;
    GetClientRect(g_hWnd, &rc);
    D2D1_SIZE_U size = D2D1::SizeU(rc.right - rc.left, rc.bottom - rc.top);

    D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties();
    props.pixelFormat = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED);

    HRESULT hr = g_d2dFactory->CreateHwndRenderTarget(props,
        D2D1::HwndRenderTargetProperties(g_hWnd, size), &g_renderTarget);

    if (SUCCEEDED(hr)) {
        auto* rt = g_renderTarget;
        rt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE);

        rt->CreateSolidColorBrush(Color::White, &g_brushWhite);
        rt->CreateSolidColorBrush(Color::Background, &g_brushBg);
        rt->CreateSolidColorBrush(Color::Surface, &g_brushSurface);
        rt->CreateSolidColorBrush(Color::SurfaceLight, &g_brushSurfaceLight);
        rt->CreateSolidColorBrush(Color::Accent, &g_brushAccent);
        rt->CreateSolidColorBrush(Color::TextPrimary, &g_brushTextPri);
        rt->CreateSolidColorBrush(Color::TextSecondary, &g_brushTextSec);
        rt->CreateSolidColorBrush(Color::TextMuted, &g_brushTextMuted);
        rt->CreateSolidColorBrush(Color::Separator, &g_brushSeparator);
        rt->CreateSolidColorBrush(Color::ProgressBg, &g_brushProgressBg);
        rt->CreateSolidColorBrush(Color::Success, &g_brushSuccess);
        rt->CreateSolidColorBrush(Color::Panel, &g_brushPanel);
        rt->CreateSolidColorBrush(Color::AccentBorder, &g_brushAccentBorder);
        rt->CreateSolidColorBrush(Color::Danger, &g_brushDanger);

        D2D1_GRADIENT_STOP stops[] = {
            { 0.0f, Color::Indigo1 },
            { 0.5f, D2D1::ColorF(0x1A2A5A) },
            { 1.0f, Color::Panel }
        };
        ID2D1GradientStopCollection* col = nullptr;
        rt->CreateGradientStopCollection(stops, 3, &col);
        rt->CreateLinearGradientBrush(
            D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, (float)WINDOW_H)),
            col, &g_brushSidebarGrad);
        if (col) col->Release();

        D2D1_GRADIENT_STOP pStops[] = {
            { 0.0f, Color::Indigo2 },
            { 0.5f, Color::Violet2 },
            { 1.0f, Color::Blue1 }
        };
        rt->CreateGradientStopCollection(pStops, 3, &col);
        rt->CreateLinearGradientBrush(
            D2D1::LinearGradientBrushProperties(D2D1::Point2F(SIDEBAR_W + 40.f, 0), D2D1::Point2F((float)WINDOW_W - 40.f, 0)),
            col, &g_brushProgressGrad);
        if (col) col->Release();
    }
    // Load logo bitmap from embedded resource
    if (SUCCEEDED(hr))
        LoadLogoFromResource();
    return hr;
}

static void DiscardDeviceResources() {
    auto rel = [](IUnknown** p) { if (*p) { (*p)->Release(); *p = nullptr; } };
    rel((IUnknown**)&g_brushWhite);
    rel((IUnknown**)&g_brushBg);
    rel((IUnknown**)&g_brushSurface);
    rel((IUnknown**)&g_brushSurfaceLight);
    rel((IUnknown**)&g_brushAccent);
    rel((IUnknown**)&g_brushTextPri);
    rel((IUnknown**)&g_brushTextSec);
    rel((IUnknown**)&g_brushTextMuted);
    rel((IUnknown**)&g_brushSeparator);
    rel((IUnknown**)&g_brushProgressBg);
    rel((IUnknown**)&g_brushSuccess);
    rel((IUnknown**)&g_brushPanel);
    rel((IUnknown**)&g_brushAccentBorder);
    rel((IUnknown**)&g_brushDanger);
    rel((IUnknown**)&g_brushSidebarGrad);
    rel((IUnknown**)&g_brushProgressGrad);
    if (g_logoBitmap) { g_logoBitmap->Release(); g_logoBitmap = nullptr; }
    if (g_renderTarget) { g_renderTarget->Release(); g_renderTarget = nullptr; }
}

static void DrawSidebar(ID2D1RenderTarget* rt) {
    rt->FillRectangle(RectF(0, 0, (float)SIDEBAR_W, (float)WINDOW_H), g_brushSidebarGrad);

    // Subtle right border
    ID2D1SolidColorBrush* borderBrush = nullptr;
    rt->CreateSolidColorBrush(D2D1::ColorF(0x3A4A70, 0.5f), &borderBrush);
    rt->DrawLine(
        D2D1::Point2F((float)SIDEBAR_W - 1.f, 0),
        D2D1::Point2F((float)SIDEBAR_W - 1.f, (float)WINDOW_H),
        borderBrush, 1.f);
    borderBrush->Release();

    // Logo (centered in top portion of sidebar)
    if (g_logoBitmap) {
        D2D1_SIZE_F src = g_logoBitmap->GetSize();
        float box = 80.f;
        float factor = (src.width > 0.f && src.height > 0.f)
            ? std::min(box / src.width, box / src.height) : 0.f;
        float lw = src.width * factor;
        float lh = src.height * factor;
        float lcx = SIDEBAR_W / 2.f;
        float lcy = 75.f;
        rt->DrawBitmap(g_logoBitmap,
            RectF(lcx - lw / 2.f, lcy - lh / 2.f, lcx + lw / 2.f, lcy + lh / 2.f),
            1.f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
    }

    // Brand text
    IDWriteTextFormat* brandFmt = nullptr;
    g_dwFactory->CreateTextFormat(L"Segoe UI", nullptr,
        DWRITE_FONT_WEIGHT_LIGHT, DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL, 22.f, L"en-us", &brandFmt);
    if (brandFmt) {
        brandFmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        rt->DrawTextW(L"ALTAIR", 6, brandFmt,
            RectF(0, 120.f, (float)SIDEBAR_W, 150.f), g_brushTextPri);
        brandFmt->Release();
    }

    IDWriteTextFormat* subFmt = nullptr;
    g_dwFactory->CreateTextFormat(L"Segoe UI", nullptr,
        DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL, 11.f, L"en-us", &subFmt);
    if (subFmt) {
        subFmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        rt->DrawTextW(L"Uninstall Maintenance", 21, subFmt,
            RectF(0, 152.f, (float)SIDEBAR_W, 172.f), g_brushTextMuted);
        subFmt->Release();
    }

    rt->DrawLine(D2D1::Point2F(24.f, 196.f), D2D1::Point2F(SIDEBAR_W - 24.f, 196.f), g_brushSeparator, 1.f);

    const wchar_t* steps[] = { L"Confirmation", L"Uninstalling", L"Finished" };
    float stepY = 220.f;
    for (int i = 0; i < 3; i++) {
        bool isActive = (i == (int)g_currentPage);
        bool isDone = (i < (int)g_currentPage);
        float cx = 42.f;
        float cy = stepY + i * 50.f + 10.f;

        rt->FillEllipse(Ellipse(cx, cy, 9.f, 9.f), isActive ? g_brushAccent : isDone ? g_brushSuccess : g_brushPanel);
        rt->DrawEllipse(Ellipse(cx, cy, 9.f, 9.f), isActive ? g_brushWhite : g_brushSeparator, 1.5f);

        IDWriteTextFormat* stFmt = nullptr;
        g_dwFactory->CreateTextFormat(L"Segoe UI", nullptr,
            isActive ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
            14.f, L"en-us", &stFmt);
        if (stFmt) {
            stFmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            rt->DrawTextW(steps[i], (UINT32)wcslen(steps[i]), stFmt,
                RectF(64.f, cy - 12.f, SIDEBAR_W - 10.f, cy + 12.f),
                isActive ? g_brushTextPri : isDone ? g_brushSuccess : g_brushTextMuted);
            stFmt->Release();
        }
    }
}

// Draw the custom title bar
static void DrawTitleBar(ID2D1RenderTarget* rt) {
    float contentL = (float)SIDEBAR_W;
    float contentR = (float)WINDOW_W;

    // Title bar background
    rt->FillRectangle(RectF(contentL, 0, contentR, (float)TITLEBAR_H), g_brushPanel);

    // Bottom border of title bar
    rt->DrawLine(
        D2D1::Point2F(contentL, (float)TITLEBAR_H - 1.f),
        D2D1::Point2F(contentR, (float)TITLEBAR_H - 1.f),
        g_brushSeparator, 1.f);

    // Title text
    const wchar_t* pageTitles[] = {
        L"Uninstall Altair",
        L"Uninstalling Altair",
        L"Uninstallation Complete"
    };

    IDWriteTextFormat* fmt = nullptr;
    g_dwFactory->CreateTextFormat(L"Segoe UI", nullptr,
        DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL, 15.f, L"en-us", &fmt);
    if (fmt) {
        fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        rt->DrawTextW(pageTitles[(int)g_currentPage],
            (UINT32)wcslen(pageTitles[(int)g_currentPage]),
            fmt,
            RectF(contentL + 24.f, 0, contentR - 120.f, (float)TITLEBAR_H),
            g_brushTextSec);
        fmt->Release();
    }

    // Modern window control buttons: Minimize [-] and Close [X]
    float btnW = 48.f;
    float btnH = (float)TITLEBAR_H;

    // Minimize button rect: [contentR - 96, contentR - 48]
    float minL = contentR - btnW * 2.f;
    float minR = minL + btnW;
    if (g_hoverMinBtn) {
        rt->FillRectangle(RectF(minL, 0, minR, btnH), g_brushSurfaceLight);
    }
    ID2D1SolidColorBrush* minGlyphBrush = g_hoverMinBtn ? g_brushWhite : g_brushTextSec;
    float minMidX = (minL + minR) / 2.f;
    float minMidY = btnH / 2.f;
    rt->DrawLine(D2D1::Point2F(minMidX - 7.f, minMidY), D2D1::Point2F(minMidX + 7.f, minMidY), minGlyphBrush, 2.0f);

    // Close button rect: [contentR - 48, contentR]
    float closeL = contentR - btnW;
    float closeR = contentR;
    if (g_hoverCloseBtn) {
        ID2D1SolidColorBrush* closeHoverBg = nullptr;
        rt->CreateSolidColorBrush(D2D1::ColorF(0xE81123), &closeHoverBg);
        rt->FillRectangle(RectF(closeL, 0, closeR, btnH), closeHoverBg);
        closeHoverBg->Release();
    }
    ID2D1SolidColorBrush* closeGlyphBrush = g_hoverCloseBtn ? g_brushWhite : g_brushTextSec;
    float closeMidX = (closeL + closeR) / 2.f;
    float closeMidY = btnH / 2.f;
    float xRadius = 6.f;
    rt->DrawLine(D2D1::Point2F(closeMidX - xRadius, closeMidY - xRadius),
                 D2D1::Point2F(closeMidX + xRadius, closeMidY + xRadius), closeGlyphBrush, 2.0f);
    rt->DrawLine(D2D1::Point2F(closeMidX + xRadius, closeMidY - xRadius),
                 D2D1::Point2F(closeMidX - xRadius, closeMidY + xRadius), closeGlyphBrush, 2.0f);
}

static void OnRender() {
    if (FAILED(CreateDeviceResources())) return;
    g_renderTarget->BeginDraw();
    g_renderTarget->Clear(Color::Background);

    DrawSidebar(g_renderTarget);
    DrawTitleBar(g_renderTarget);

    float cL = SIDEBAR_W + 48.f;
    float cR = (float)WINDOW_W - 48.f;
    float cT = (float)TITLEBAR_H + 32.f;

    IDWriteTextFormat* titleFmt = nullptr;
    g_dwFactory->CreateTextFormat(L"Segoe UI", nullptr,
        DWRITE_FONT_WEIGHT_LIGHT, DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL, 30.f, L"en-us", &titleFmt);

    if (g_currentPage == PAGE_CONFIRM) {
        if (titleFmt) {
            g_renderTarget->DrawTextW(L"Uninstall Altair", 16, titleFmt,
                RectF(cL, cT, cR, cT + 42.f), g_brushTextPri);
        }

        IDWriteTextFormat* subFmt = nullptr;
        g_dwFactory->CreateTextFormat(L"Segoe UI", nullptr,
            DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL, 14.f, L"en-us", &subFmt);
        if (subFmt) {
            g_renderTarget->DrawTextW(L"Are you sure you want to completely remove Altair?",
                50, subFmt, RectF(cL, cT + 46.f, cR, cT + 70.f), g_brushTextSec);
            subFmt->Release();
        }

        g_renderTarget->DrawLine(D2D1::Point2F(cL, cT + 80.f), D2D1::Point2F(cR, cT + 80.f), g_brushSeparator, 1.f);

        float cardT = cT + 98.f;
        float cardB = cardT + 120.f;
        g_renderTarget->FillRoundedRectangle(RoundedRect(cL, cardT, cR, cardB, 8.f), g_brushSurface);
        g_renderTarget->DrawRoundedRectangle(RoundedRect(cL, cardT, cR, cardB, 8.f), g_brushAccentBorder, 1.f);

        IDWriteTextFormat* cardFmt = nullptr;
        g_dwFactory->CreateTextFormat(L"Segoe UI", nullptr,
            DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL, 13.5f, L"en-us", &cardFmt);
        if (cardFmt) {
            g_renderTarget->DrawTextW(L"Altair will be uninstalled from the following folder:",
                53, cardFmt, RectF(cL + 20.f, cardT + 16.f, cR - 20.f, cardT + 38.f), g_brushTextMuted);

            g_renderTarget->DrawTextW(g_installPath.c_str(), (UINT32)g_installPath.size(), cardFmt,
                RectF(cL + 20.f, cardT + 42.f, cR - 20.f, cardT + 66.f), g_brushTextPri);

            g_renderTarget->DrawTextW(L"Altair application, documentation, and checksum files will be removed.",
                70, cardFmt, RectF(cL + 20.f, cardT + 78.f, cR - 20.f, cardT + 102.f), g_brushDanger);
            cardFmt->Release();
        }
    }
    else if (g_currentPage == PAGE_UNINSTALLING) {
        if (titleFmt) {
            titleFmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            g_renderTarget->DrawTextW(L"Uninstalling Altair", 19, titleFmt,
                RectF(cL, cT + 50.f, cR, cT + 96.f), g_brushTextPri);
        }

        IDWriteTextFormat* statusFmt = nullptr;
        g_dwFactory->CreateTextFormat(L"Segoe UI", nullptr,
            DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL, 14.f, L"en-us", &statusFmt);
        if (statusFmt) {
            statusFmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            g_renderTarget->DrawTextW(g_statusText.c_str(), (UINT32)g_statusText.size(), statusFmt,
                RectF(cL, cT + 106.f, cR, cT + 134.f), g_brushTextSec);
            statusFmt->Release();
        }

        float barL = cL + 40.f;
        float barR = cR - 40.f;
        float barT = cT + 154.f;
        float barB = barT + 10.f;
        g_renderTarget->FillRoundedRectangle(RoundedRect(barL, barT, barR, barB, 5.f), g_brushProgressBg);
        float fillW = (barR - barL) * (g_progress / 100.f);
        if (fillW > 10.f) {
            g_brushProgressGrad->SetStartPoint(D2D1::Point2F(barL, 0));
            g_brushProgressGrad->SetEndPoint(D2D1::Point2F(barR, 0));
            g_renderTarget->FillRoundedRectangle(RoundedRect(barL, barT, barL + fillW, barB, 5.f), g_brushProgressGrad);
        }
    }
    else if (g_currentPage == PAGE_COMPLETE) {
        float cx = (cL + cR) / 2.f;
        float cy = cT + 80.f;
        g_renderTarget->FillEllipse(Ellipse(cx, cy, 32.f, 32.f), g_brushPanel);
        g_renderTarget->DrawEllipse(Ellipse(cx, cy, 32.f, 32.f), g_brushSuccess, 2.f);

        ID2D1PathGeometry* checkGeo = nullptr;
        g_d2dFactory->CreatePathGeometry(&checkGeo);
        if (checkGeo) {
            ID2D1GeometrySink* sink = nullptr;
            checkGeo->Open(&sink);
            sink->BeginFigure(D2D1::Point2F(cx - 11.f, cy), D2D1_FIGURE_BEGIN_HOLLOW);
            sink->AddLine(D2D1::Point2F(cx - 3.f, cy + 8.f));
            sink->AddLine(D2D1::Point2F(cx + 13.f, cy - 8.f));
            sink->EndFigure(D2D1_FIGURE_END_OPEN);
            sink->Close();
            sink->Release();
            g_renderTarget->DrawGeometry(checkGeo, g_brushSuccess, 2.5f);
            checkGeo->Release();
        }

        if (titleFmt) {
            titleFmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            g_renderTarget->DrawTextW(L"Uninstallation Complete", 23, titleFmt,
                RectF(cL, cy + 46.f, cR, cy + 90.f), g_brushTextPri);
        }

        IDWriteTextFormat* subFmt = nullptr;
        g_dwFactory->CreateTextFormat(L"Segoe UI", nullptr,
            DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL, 14.f, L"en-us", &subFmt);
        if (subFmt) {
            subFmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            g_renderTarget->DrawTextW(L"Altair has been removed from your computer.",
                43, subFmt, RectF(cL, cy + 96.f, cR, cy + 124.f), g_brushTextSec);
            subFmt->Release();
        }
    }
    if (titleFmt) titleFmt->Release();

    // Button bar background
    float barY = (float)WINDOW_H - 74.f;
    g_renderTarget->FillRectangle(RectF((float)SIDEBAR_W, barY, (float)WINDOW_W, (float)WINDOW_H), g_brushPanel);
    g_renderTarget->DrawLine(D2D1::Point2F((float)SIDEBAR_W, barY), D2D1::Point2F((float)WINDOW_W, barY), g_brushSeparator, 1.f);

    HRESULT hr = g_renderTarget->EndDraw();
    if (hr == D2DERR_RECREATE_TARGET) DiscardDeviceResources();
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
    {
        g_hWnd = hWnd;
        MARGINS m = { 1, 1, 1, 1 };
        DwmExtendFrameIntoClientArea(hWnd, &m);
        BOOL darkMode = TRUE;
        DwmSetWindowAttribute(hWnd, 20, &darkMode, sizeof(darkMode));
        DWM_WINDOW_CORNER_PREFERENCE corner = DWMWCP_ROUND;
        DwmSetWindowAttribute(hWnd, 33, &corner, sizeof(corner));

        // g_installPath was already validated and canonicalized in WinMain.

        g_hBtnFont = CreateFontW(16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

        float barY = (float)WINDOW_H - 74.f;
        g_hBtnCancel = CreateWindowExW(0, L"BUTTON", L"Cancel",
            WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
            SIDEBAR_W + 32, (int)barY + 15, 108, 44,
            hWnd, (HMENU)(INT_PTR)ID_BTN_CANCEL, g_hInst, nullptr);

        g_hBtnAction = CreateWindowExW(0, L"BUTTON", L"Uninstall",
            WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
            WINDOW_W - 156, (int)barY + 15, 124, 44,
            hWnd, (HMENU)(INT_PTR)ID_BTN_UNINSTALL, g_hInst, nullptr);

        if (g_hBtnCancel) SendMessageW(g_hBtnCancel, WM_SETFONT, (WPARAM)g_hBtnFont, TRUE);
        if (g_hBtnAction) SendMessageW(g_hBtnAction, WM_SETFONT, (WPARAM)g_hBtnFont, TRUE);

        SetTimer(hWnd, ID_TIMER_ANIM, 16, nullptr);
        return 0;
    }

    case WM_NCHITTEST:
    {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        ScreenToClient(hWnd, &pt);

        // If mouse is over minimize or close buttons, return HTCLIENT so click & hover work
        if (pt.y >= 0 && pt.y < TITLEBAR_H && pt.x >= (float)WINDOW_W - 96.f) {
            return HTCLIENT;
        }

        // Drag along title bar area
        if (pt.y >= 0 && pt.y < TITLEBAR_H) {
            return HTCAPTION;
        }

        return HTCLIENT;
    }

    case WM_LBUTTONDOWN:
    {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        float btnW = 48.f;
        float closeL = (float)WINDOW_W - btnW;
        float minL   = (float)WINDOW_W - btnW * 2.f;

        if (pt.y >= 0 && pt.y <= TITLEBAR_H) {
            if (pt.x >= closeL && pt.x <= (float)WINDOW_W) {
                SendMessageW(hWnd, WM_CLOSE, 0, 0);
                return 0;
            }
            if (pt.x >= minL && pt.x < closeL) {
                ShowWindow(hWnd, SW_MINIMIZE);
                return 0;
            }
        }
        break;
    }

    case WM_MOUSEMOVE:
    {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        float btnW = 48.f;
        float closeL = (float)WINDOW_W - btnW;
        float minL   = (float)WINDOW_W - btnW * 2.f;

        bool newHoverClose = (pt.y >= 0 && pt.y <= TITLEBAR_H && pt.x >= closeL && pt.x <= (float)WINDOW_W);
        bool newHoverMin   = (pt.y >= 0 && pt.y <= TITLEBAR_H && pt.x >= minL && pt.x < closeL);

        if (newHoverClose != g_hoverCloseBtn || newHoverMin != g_hoverMinBtn) {
            g_hoverCloseBtn = newHoverClose;
            g_hoverMinBtn = newHoverMin;
            RECT rcTitle = { (int)minL, 0, (int)WINDOW_W, TITLEBAR_H };
            InvalidateRect(hWnd, &rcTitle, FALSE);
        }

        TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hWnd, 0 };
        TrackMouseEvent(&tme);
        break;
    }

    case WM_MOUSELEAVE:
    {
        if (g_hoverCloseBtn || g_hoverMinBtn) {
            g_hoverCloseBtn = false;
            g_hoverMinBtn = false;
            RECT rcTitle = { (int)(WINDOW_W - 96), 0, (int)WINDOW_W, TITLEBAR_H };
            InvalidateRect(hWnd, &rcTitle, FALSE);
        }
        break;
    }

    case WM_TIMER:
        if (wParam == ID_TIMER_ANIM) {
            g_animT += 0.016f;
            if (g_currentPage == PAGE_UNINSTALLING) InvalidateRect(hWnd, nullptr, FALSE);
        }
        return 0;

    case WM_UNINSTALL_PROGRESS:
        g_progress = (float)wParam;
        if (lParam) g_statusText = (const wchar_t*)lParam;
        InvalidateRect(hWnd, nullptr, FALSE);
        return 0;

    case WM_UNINSTALL_COMPLETE:
        g_currentPage = PAGE_COMPLETE;
        ShowWindow(g_hBtnCancel, SW_HIDE);
        SetWindowTextW(g_hBtnAction, L"Close");
        EnableWindow(g_hBtnAction, TRUE);
        InvalidateRect(hWnd, nullptr, FALSE);
        return 0;

    case WM_DRAWITEM:
        DrawStyledButton(reinterpret_cast<const DRAWITEMSTRUCT*>(lParam));
        return TRUE;

    case WM_COMMAND:
    {
        int id = LOWORD(wParam);
        if (id == ID_BTN_CANCEL) {
            SendMessageW(hWnd, WM_CLOSE, 0, 0);
        } else if (id == ID_BTN_UNINSTALL) {
            if (g_currentPage == PAGE_CONFIRM) {
                g_currentPage = PAGE_UNINSTALLING;
                EnableWindow(g_hBtnAction, FALSE);
                ShowWindow(g_hBtnCancel, SW_HIDE);
                InvalidateRect(hWnd, nullptr, FALSE);
                CreateThread(nullptr, 0, UninstallWorkerThread, hWnd, 0, nullptr);
            } else if (g_currentPage == PAGE_COMPLETE) {
                SendMessageW(hWnd, WM_CLOSE, 0, 0);
            }
        }
        return 0;
    }

    case WM_CLOSE:
        if (g_currentPage == PAGE_UNINSTALLING) {
            // Cannot abort while uninstallation is actively modifying files
            return 0;
        }
        if (g_currentPage == PAGE_CONFIRM) {
            if (MessageBoxW(hWnd,
                L"Are you sure you want to cancel uninstallation?",
                L"Cancel Uninstallation",
                MB_YESNO | MB_ICONQUESTION) != IDYES)
                return 0;
        }
        DestroyWindow(hWnd);
        return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        BeginPaint(hWnd, &ps);
        OnRender();
        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_DESTROY:
        KillTimer(hWnd, ID_TIMER_ANIM);
        DiscardDeviceResources();
        if (g_hBtnFont) DeleteObject(g_hBtnFont);
        if (g_currentPage == PAGE_COMPLETE) {
            ScheduleSelfDelete();
        }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    g_hInst = hInstance;

    // Validate the target installation directory BEFORE requesting elevation or
    // showing the UI so a relocated uninstaller can never wipe an arbitrary folder.
    bool requiresAdmin = false;
    std::wstring validationError;
    if (!ResolveAndValidateUninstallTarget(g_installPath, requiresAdmin,
                                           validationError)) {
        MessageBoxW(nullptr, validationError.c_str(),
            L"Altair Uninstaller - Invalid Installation Directory",
            MB_OK | MB_ICONERROR | MB_TASKMODAL);
        return 1;
    }

    // Request UAC elevation only when required (machine-wide install or
    // non-writable install directory); per-user installs run unelevated.
    if (requiresAdmin && !IsElevated()) {
        if (RelaunchElevated()) return 0;
        MessageBoxW(nullptr,
            L"Altair Uninstaller requires administrator privileges to remove a machine-wide installation.\n\n"
            L"Please accept the User Account Control prompt to continue.",
            L"Altair Uninstaller - Administrator Privileges Required",
            MB_OK | MB_ICONWARNING | MB_TASKMODAL);
        return 1;
    }

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &g_d2dFactory);
    DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)&g_dwFactory);
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&g_wicFactory));

    WNDCLASSEXW wc = { sizeof(wc) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"AltairUninstallerWnd";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    HBRUSH hNavyBrush = CreateSolidBrush(RGB(0x0D, 0x1B, 0x2A));
    wc.hbrBackground = hNavyBrush;
    RegisterClassExW(&wc);

    int sx = (GetSystemMetrics(SM_CXSCREEN) - WINDOW_W) / 2;
    int sy = (GetSystemMetrics(SM_CYSCREEN) - WINDOW_H) / 2;

    HWND hWnd = CreateWindowExW(
        WS_EX_APPWINDOW,
        L"AltairUninstallerWnd",
        L"Altair Uninstaller",
        WS_POPUP | WS_MINIMIZEBOX | WS_CLIPCHILDREN,
        sx, sy, WINDOW_W, WINDOW_H,
        nullptr, nullptr, hInstance, nullptr);

    if (!hWnd) {
        DeleteObject(hNavyBrush);
        return 1;
    }

    ShowWindow(hWnd, SW_SHOW);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    DeleteObject(hNavyBrush);
    CoUninitialize();
    return (int)msg.wParam;
}
