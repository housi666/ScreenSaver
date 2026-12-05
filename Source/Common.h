// ScreenSaver v0.6.0 · Build 22 · 2026-12-05 · Pre-Alpha (Phase 2)
// Gemeinsame Teile: Einbindungen, Einstellungen, Monitore, Farbverläufe, LED-Matrix
#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX       // sonst kollidieren min/max-Makros mit std::min/std::max
#define NODRAWTEXT     // sonst wird DrawText zu DrawTextW und passt nicht zu Direct2D
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wincodec.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <d2d1.h>
#include <dwrite_3.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwctype>
#include <functional>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "Version.h"

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")

template <class T> static void SafeRelease (T*& p) { if (p) { p->Release(); p = nullptr; } }

// Ressourcen-Nummern (siehe app.rc)
enum { ResIcon = 1, ResFontRegular = 101, ResFontBold = 102, ResLogo = 103, ResAppLogo = 104 };

// ---------------------------------------------------------------------------------------------
// Einstellungen (Datei %APPDATA%\ScreenSaver\Einstellungen.ini)
// ---------------------------------------------------------------------------------------------
struct Settings
{
    int  mode       = 0;      // 0 Uhr, 1 Uhr und Datum, 2 Plasma, 3 Wellen, 4 Wechseln, 5 Laufschrift, 6 T.2.B
    std::wstring scrollText = L"HOUSI · SCREENSAVER";   // Text der Laufschrift (max. 200 Zeichen)
    int  scrollFont = 0;      // 0 Inter, 1 Over There, 2 Comic Sans MS, 3 Impact
    int  palette    = 0;      // 0 Regenbogen, 1 Feuer, 2 Eis, 3 Metal, 4 Grün
    int  speed      = 5;      // 1..10
    int  size       = 80;     // Gerätegrösse in Prozent des Bildschirms, 30..100
    bool secondsBar = true;   // Sekundenleiste in der untersten LED-Zeile
    bool pixelShift = true;   // Gerät wandert langsam (gegen Einbrennen)
    bool soundReact = true;   // auf den PC-Ton reagieren (Wellen echt, Farbverlauf im Takt)
    bool autoUpdate = false;  // beim Öffnen der Einstellungen einmal nach Updates suchen
    std::wstring monitors;    // ausgewählte Monitore (Gerätenamen, getrennt durch ';'), leer = nur Hauptmonitor
};

static const wchar_t* kModeNames[] = { L"Uhr", L"Uhr + Datum", L"Plasma", L"Wellen", L"Wechseln", L"Laufschrift", L"T.2.B" };
static const int kModeCount = 7;
static const wchar_t* kT2BText = L"T  .  2  .  B";  // fester Lauftext des Modus T.2.B (mit Punkten und Leerschlägen)
static const int kT2BFont = 3;                       // immer Impact (Index in kScrollFontNames)

static const wchar_t* kPaletteNames[] = { L"Regenbogen", L"Feuer", L"Eis", L"Metal", L"Grün und Petrol" };
static const int kPaletteCount = 5;

static std::wstring SettingsPath()
{
    wchar_t dir[MAX_PATH] = {};
    SHGetFolderPathW (nullptr, CSIDL_APPDATA, nullptr, 0, dir);
    std::wstring d = std::wstring (dir) + L"\\ScreenSaver";
    CreateDirectoryW (d.c_str(), nullptr);
    const std::wstring ini = d + L"\\Einstellungen.ini";
    // Übernahme der Einstellungen vom alten Namen "BildschirmschonerLED" (bis v0.3.1)
    if (GetFileAttributesW (ini.c_str()) == INVALID_FILE_ATTRIBUTES)
        CopyFileW ((std::wstring (dir) + L"\\BildschirmschonerLED\\Einstellungen.ini").c_str(), ini.c_str(), TRUE);

    // Datei als UTF-16 führen, damit die Laufschrift jedes Zeichen speichern kann
    // (Windows schreibt INI-Dateien nur dann in Unicode, wenn sie mit dieser Kennung beginnen)
    HANDLE f = CreateFileW (ini.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f != INVALID_HANDLE_VALUE)
    {
        const DWORD size = GetFileSize (f, nullptr);
        std::string old (size, '\0');
        DWORD got = 0;
        if (size > 0)
            ReadFile (f, old.data(), size, &got, nullptr);
        const bool isUtf16 = got >= 2 && (unsigned char) old[0] == 0xFF && (unsigned char) old[1] == 0xFE;
        if (! isUtf16)
        {
            std::wstring w;
            if (got > 0)
            {
                const int n = MultiByteToWideChar (CP_ACP, 0, old.data(), (int) got, nullptr, 0);
                w.resize ((size_t) n);
                MultiByteToWideChar (CP_ACP, 0, old.data(), (int) got, w.data(), n);
            }
            SetFilePointer (f, 0, nullptr, FILE_BEGIN);
            SetEndOfFile (f);
            DWORD wr = 0;
            const unsigned char bom[2] = { 0xFF, 0xFE };
            WriteFile (f, bom, 2, &wr, nullptr);
            if (! w.empty())
                WriteFile (f, w.data(), (DWORD) (w.size() * sizeof (wchar_t)), &wr, nullptr);
        }
        CloseHandle (f);
    }
    return ini;
}

static Settings LoadSettings()
{
    Settings s;
    const std::wstring p = SettingsPath();
    s.mode       = std::clamp ((int) GetPrivateProfileIntW (L"Anzeige", L"Modus", 0, p.c_str()), 0, 6);
    s.scrollFont = std::clamp ((int) GetPrivateProfileIntW (L"Laufschrift", L"Schrift", 0, p.c_str()), 0, 3);
    {
        wchar_t tb[512] = {};
        GetPrivateProfileStringW (L"Laufschrift", L"Text", L"\x01", tb, 512, p.c_str());
        if (std::wstring (tb) != L"\x01")
            s.scrollText = tb;
    }
    s.palette    = std::clamp ((int) GetPrivateProfileIntW (L"Anzeige", L"Palette", 0, p.c_str()), 0, kPaletteCount - 1);
    s.speed      = std::clamp ((int) GetPrivateProfileIntW (L"Anzeige", L"Tempo", 5, p.c_str()), 1, 10);
    s.size       = std::clamp ((int) GetPrivateProfileIntW (L"Anzeige", L"Groesse", 80, p.c_str()), 30, 100);
    s.secondsBar = GetPrivateProfileIntW (L"Anzeige", L"Sekundenleiste", 1, p.c_str()) != 0;
    s.pixelShift = GetPrivateProfileIntW (L"Anzeige", L"Verschieben", 1, p.c_str()) != 0;
    s.soundReact = GetPrivateProfileIntW (L"Anzeige", L"AufTonReagieren", 1, p.c_str()) != 0;
    s.autoUpdate = GetPrivateProfileIntW (L"Update", L"Automatisch", 0, p.c_str()) != 0;
    wchar_t buf[1024] = {};
    GetPrivateProfileStringW (L"Anzeige", L"Monitore", L"", buf, 1024, p.c_str());
    s.monitors = buf;
    return s;
}

static void SaveSettings (const Settings& s)
{
    const std::wstring p = SettingsPath();
    WritePrivateProfileStringW (L"Anzeige", L"Modus", std::to_wstring (s.mode).c_str(), p.c_str());
    WritePrivateProfileStringW (L"Laufschrift", L"Schrift", std::to_wstring (s.scrollFont).c_str(), p.c_str());
    WritePrivateProfileStringW (L"Laufschrift", L"Text", (L"\"" + s.scrollText + L"\"").c_str(), p.c_str());   // Anführungszeichen erhalten Leerzeichen
    WritePrivateProfileStringW (L"Anzeige", L"Palette", std::to_wstring (s.palette).c_str(), p.c_str());
    WritePrivateProfileStringW (L"Anzeige", L"Tempo", std::to_wstring (s.speed).c_str(), p.c_str());
    WritePrivateProfileStringW (L"Anzeige", L"Groesse", std::to_wstring (s.size).c_str(), p.c_str());
    WritePrivateProfileStringW (L"Anzeige", L"Sekundenleiste", s.secondsBar ? L"1" : L"0", p.c_str());
    WritePrivateProfileStringW (L"Anzeige", L"Verschieben", s.pixelShift ? L"1" : L"0", p.c_str());
    WritePrivateProfileStringW (L"Anzeige", L"AufTonReagieren", s.soundReact ? L"1" : L"0", p.c_str());
    WritePrivateProfileStringW (L"Anzeige", L"Monitore", s.monitors.c_str(), p.c_str());
    WritePrivateProfileStringW (L"Update", L"Automatisch", s.autoUpdate ? L"1" : L"0", p.c_str());
}

// ---------------------------------------------------------------------------------------------
// Monitore
// ---------------------------------------------------------------------------------------------
struct MonitorInfo
{
    RECT rect {};
    std::wstring device;
    bool primary = false;
};

static BOOL CALLBACK EnumMonProc (HMONITOR hm, HDC, LPRECT, LPARAM lp)
{
    MONITORINFOEXW mi {};
    mi.cbSize = sizeof (mi);
    if (GetMonitorInfoW (hm, &mi))
    {
        MonitorInfo m;
        m.rect = mi.rcMonitor;
        m.device = mi.szDevice;
        m.primary = (mi.dwFlags & MONITORINFOF_PRIMARY) != 0;
        ((std::vector<MonitorInfo>*) lp)->push_back (m);
    }
    return TRUE;
}

static std::vector<MonitorInfo> ListMonitors()
{
    std::vector<MonitorInfo> v;
    EnumDisplayMonitors (nullptr, nullptr, EnumMonProc, (LPARAM) &v);
    return v;
}

static bool IsMonitorSelected (const Settings& s, const MonitorInfo& m)
{
    if (s.monitors.empty())
        return m.primary;
    return (L";" + s.monitors + L";").find (L";" + m.device + L";") != std::wstring::npos;
}

// ---------------------------------------------------------------------------------------------
// Farben und Farbverläufe
// ---------------------------------------------------------------------------------------------
struct Col { float r, g, b; };

static Col FromHex (unsigned rgb) { return { ((rgb >> 16) & 255) / 255.f, ((rgb >> 8) & 255) / 255.f, (rgb & 255) / 255.f }; }
static Col Lerp (Col a, Col b, float k) { return { a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k }; }

static Col Hsv (float h, float s, float v)
{
    h = h - std::floor (h);
    const float x = h * 6.f;
    const int i = (int) x;
    const float f = x - i, p = v * (1.f - s), q = v * (1.f - s * f), t = v * (1.f - s * (1.f - f));
    switch (i % 6)
    {
        case 0: return { v, t, p };
        case 1: return { q, v, p };
        case 2: return { p, v, t };
        case 3: return { p, q, v };
        case 4: return { t, p, v };
        default: return { v, p, q };
    }
}

// t beliebig, wird zyklisch behandelt
static Col PaletteColour (int pal, float t)
{
    t -= std::floor (t);
    if (pal == 0)
        return Hsv (t, 0.85f, 1.f);

    static const std::vector<std::vector<unsigned>> stops =
    {
        { 0xff2a00, 0xff8a00, 0xffd23a, 0xff8a00 },             // Feuer
        { 0x4dd4ff, 0x2a6bff, 0x9040f0, 0x2a6bff },             // Eis
        { 0xff2d78, 0x8a1538, 0x9040f0, 0xd01fd0 },             // Metal
        { 0x3dff7a, 0x1ba3a8, 0x22b04a, 0x1ba3a8 }              // Grün und Petrol
    };
    const auto& st = stops[(size_t) std::clamp (pal - 1, 0, (int) stops.size() - 1)];
    const float x = t * (float) st.size();
    const int i = (int) x;
    const float k = x - (float) i;
    return Lerp (FromHex (st[(size_t) i % st.size()]), FromHex (st[(size_t) (i + 1) % st.size()]), k);
}

// ---------------------------------------------------------------------------------------------
// LED-Schrift 5 x 7 (Ziffern und Doppelpunkt) und LED-Matrix
// ---------------------------------------------------------------------------------------------
static const uint8_t kDigits[10][7] =
{
    { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E },   // 0
    { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E },   // 1
    { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F },   // 2
    { 0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E },   // 3
    { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 },   // 4
    { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E },   // 5
    { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E },   // 6
    { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 },   // 7
    { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E },   // 8
    { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C }    // 9
};

static constexpr int kRows = 16, kCols = 64;

// Messwerte des PC-Tons (siehe Audio.h); alles 0 = still oder ausgeschaltet
struct AudioFrame
{
    float  bands[16] = {};   // Frequenzbänder 0..1, links Bass, rechts Höhen
    float  level     = 0.f;  // Lautstärke 0..1
    float  beat      = 0.f;  // Bassschlag 1, klingt schnell ab
    float  presence  = 0.f;  // 0 = still, 1 = Ton läuft (weicher Übergang)
    double phase     = 0.0;  // aufsummierte Lautstärke (Sekunden bei voller Lautstärke), treibt den Farbverlauf
};

// Jede LED hat eine Helligkeit (0 = aus, 1 = voll) und optional eine eigene Position im Farbverlauf
struct LedMatrix
{
    float lv[kRows][kCols]  = {};
    float pos[kRows][kCols] = {};
    bool  customPos = false;      // true = pos[][] statt des Standard-Verlaufs verwenden

    void set (int r, int c, float v = 1.f)
    {
        if (r >= 0 && r < kRows && c >= 0 && c < kCols)
            lv[r][c] = std::max (lv[r][c], std::clamp (v, 0.f, 1.f));
    }

    void block (int r0, int c0, int scale)
    {
        for (int sy = 0; sy < scale; ++sy)
            for (int sx = 0; sx < scale; ++sx)
                set (r0 + sy, c0 + sx);
    }

    void digit (int d, int col0, int row0, int scale)
    {
        for (int y = 0; y < 7; ++y)
            for (int x = 0; x < 5; ++x)
                if (kDigits[d][y] & (0x10 >> x))
                    block (row0 + y * scale, col0 + x * scale, scale);
    }

    void colon (int col0, int row0, int scale)
    {
        for (int y : { 1, 5 })
            block (row0 + y * scale, col0, scale);
    }

    void dot (int col0, int row0, int scale)
    {
        block (row0 + 6 * scale, col0, scale);
    }
};

static void SecondsBar (LedMatrix& m, const SYSTEMTIME& st)
{
    const float secf = (float) st.wSecond + (float) st.wMilliseconds / 1000.f;
    const int n = (int) std::floor (secf / 60.f * (float) kCols);
    for (int c = 0; c < n; ++c)
        m.set (15, c);
}

// Uhr "HH:MM" in doppelter Grösse (Zeilen 1..14), Doppelpunkt blinkt, Sekundenleiste in Zeile 15
static void BuildClock (LedMatrix& m, const SYSTEMTIME& st, bool secondsBar)
{
    const int h = st.wHour, mi = st.wMinute;
    const int x = 7;
    m.digit (h / 10, x,      1, 2);
    m.digit (h % 10, x + 12, 1, 2);
    if (st.wMilliseconds < 600)
        m.colon (x + 24, 1, 2);
    m.digit (mi / 10, x + 28, 1, 2);
    m.digit (mi % 10, x + 40, 1, 2);
    if (secondsBar)
        SecondsBar (m, st);
}

// Datum "TT.MM" in doppelter Grösse, darunter die Sekundenleiste
static void BuildDate (LedMatrix& m, const SYSTEMTIME& st, bool secondsBar)
{
    const int d = st.wDay, mo = st.wMonth;
    const int x = 4;                      // 4 Ziffern à 12 + 2 Punkte à 4 = 56 Spalten
    m.digit (d / 10, x,      1, 2);
    m.digit (d % 10, x + 12, 1, 2);
    m.dot   (x + 24, 1, 2);
    m.digit (mo / 10, x + 28, 1, 2);
    m.digit (mo % 10, x + 40, 1, 2);
    m.dot   (x + 52, 1, 2);
    if (secondsBar)
        SecondsBar (m, st);
}

// Plasma: weich wabernde Helligkeit, Farbe folgt dem Wert
static void BuildPlasma (LedMatrix& m, float t)
{
    m.customPos = true;
    for (int r = 0; r < kRows; ++r)
        for (int c = 0; c < kCols; ++c)
        {
            const float x = (float) c / 8.f, y = (float) r / 4.f;
            float v = std::sin (x + t)
                    + std::sin ((y + t * 0.7f) * 1.3f)
                    + std::sin ((x + y + t * 0.5f) * 0.8f)
                    + std::sin (std::sqrt ((x - 4.f) * (x - 4.f) + (y - 2.f) * (y - 2.f)) * 1.5f - t * 1.2f);
            v = v * 0.125f + 0.5f;                       // 0..1
            m.lv[r][c]  = std::clamp ((v - 0.18f) * 1.35f, 0.f, 1.f);
            m.pos[r][c] = v * 0.9f;
        }
}

// Wellen: 16 Balken wie ein Equalizer, Höhe aus überlagerten Wellen, oberste LED weich.
// Läuft PC-Ton (au->presence > 0), zeigen die Balken die echten Frequenzen (links Bass, rechts Höhen).
static void BuildWaves (LedMatrix& m, float t, const AudioFrame* au = nullptr)
{
    m.customPos = true;
    for (int b = 0; b < 16; ++b)
    {
        const float fb = (float) b;
        float h = 0.5f
                + 0.22f * std::sin (t * 1.9f + fb * 0.55f)
                + 0.16f * std::sin (t * 3.3f - fb * 0.9f)
                + 0.10f * std::sin (t * 5.7f + fb * 1.7f);
        if (au && au->presence > 0.f)
            h += (0.04f + 0.96f * au->bands[b] / std::max (au->presence, 0.001f) - h) * au->presence;
        h = std::clamp (h, 0.04f, 1.f) * (float) kRows;
        for (int r = 0; r < kRows; ++r)
        {
            const float fromBottom = (float) (kRows - 1 - r);
            const float v = std::clamp (h - fromBottom, 0.f, 1.f);
            for (int k = 0; k < 3; ++k)
            {
                const int c = b * 4 + k;
                m.set (r, c, v);
                m.pos[r][c] = fromBottom / (float) kRows * 0.7f + fb / 16.f * 0.2f;
            }
        }
    }
}

// Laufschrift: fertig gerasterter Text (Spalten x 16 Zeilen, siehe Gfx.h) läuft von rechts nach links durch
static void BuildScroll (LedMatrix& m, const std::vector<float>& strip, int cols, double t, int speed)
{
    if (cols <= 0 || (int) strip.size() < cols * kRows)
        return;
    const double cps = 6.0 + (double) speed * 2.0;                 // Spalten pro Sekunde
    const int period = cols + kCols;                                // Text kommt rechts herein und verlässt links
    const int off = (int) std::fmod (t * cps, (double) period);
    for (int c = 0; c < kCols; ++c)
    {
        const int sc = c + off - kCols;
        if (sc < 0 || sc >= cols)
            continue;
        for (int r = 0; r < kRows; ++r)
            m.set (r, c, strip[(size_t) (r * cols + sc)]);
    }
}

// Inhalt je Modus. t = Sekunden seit Start, speed 1..10
// strip = eigener Lauftext, strip2 = fester Lauftext T.2.B (beide fertig gerastert, siehe Gfx.h)
static void BuildContent (LedMatrix& m, int mode, double t, int speed, bool secondsBar,
                          const std::vector<float>* strip = nullptr, int stripCols = 0,
                          const std::vector<float>* strip2 = nullptr, int strip2Cols = 0,
                          const AudioFrame* au = nullptr)
{
    SYSTEMTIME st {};
    GetLocalTime (&st);
    // Animationszeit; mit PC-Ton läuft sie je nach Lautstärke bis dreimal so schnell
    const float at = (float) (t + (au ? au->phase * 2.0 : 0.0)) * (0.25f + (float) speed * 0.12f);

    if (mode == 4)
    {
        // Wechseln: Uhr 30 s, Plasma 20 s, Laufschrift 25 s (falls Text vorhanden), Uhr + Datum 30 s, Wellen 20 s, T.2.B 15 s
        int seq[6], dur[6], n = 0;
        auto add = [&] (int md, int d) { seq[n] = md; dur[n] = d; ++n; };
        add (0, 30); add (2, 20);
        if (strip && stripCols > 0) add (5, 25);
        add (1, 30); add (3, 20);
        if (strip2 && strip2Cols > 0) add (6, 15);
        int total = 0;
        for (int i = 0; i < n; ++i) total += dur[i];
        int s = (int) std::fmod (t, (double) total), i = 0;
        while (s >= dur[i]) { s -= dur[i]; ++i; }
        mode = seq[i];
    }

    switch (mode)
    {
        case 1:
            // 10 s Uhr, 5 s Datum
            if (std::fmod (t, 15.0) < 10.0) BuildClock (m, st, secondsBar);
            else                            BuildDate (m, st, secondsBar);
            break;
        case 2:  BuildPlasma (m, at); break;
        case 3:  BuildWaves (m, at, au); break;
        case 5:
            if (strip) BuildScroll (m, *strip, stripCols, t, speed);
            break;
        case 6:
            if (strip2) BuildScroll (m, *strip2, strip2Cols, t, speed);
            break;
        default: BuildClock (m, st, secondsBar); break;
    }
}
