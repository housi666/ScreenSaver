// ScreenSaver v0.6.0 · Build 22 · 2026-12-05 · Pre-Alpha (Phase 2)
// Reaktion auf den PC-Ton: WASAPI-Loopback des Standard-Wiedergabegeräts (das, was aus den Lautsprechern kommt).
// Kein Mikrofon, keine Freigabe nötig. Der Ton wird nur gemessen (Frequenzbänder, Lautstärke, Bassschlag),
// nie aufgenommen, gespeichert oder gesendet. Läuft in einem eigenen Thread, startet erst bei Bedarf.
#pragma once
#include "Common.h"
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <ksmedia.h>

static bool gAudioAllowed = true;      // false in der kleinen Vorschau im Windows-Dialog (/p)

namespace audio
{
    static constexpr int N = 2048;     // FFT-Länge (bei 48 kHz ca. 43 ms, Auflösung ca. 23 Hz)

    static std::thread       worker;
    static std::atomic<bool> running { false };
    static std::mutex        mx;
    static AudioFrame        shared;

    // Einfache FFT (Radix 2, an Ort und Stelle)
    static void Fft (std::vector<float>& re, std::vector<float>& im)
    {
        const int n = (int) re.size();
        for (int i = 1, j = 0; i < n; ++i)
        {
            int bit = n >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) { std::swap (re[i], re[j]); std::swap (im[i], im[j]); }
        }
        for (int len = 2; len <= n; len <<= 1)
        {
            const float ang = -6.2831853f / (float) len;
            const float wr = std::cos (ang), wi = std::sin (ang);
            for (int i = 0; i < n; i += len)
            {
                float cr = 1.f, ci = 0.f;
                for (int k = 0; k < len / 2; ++k)
                {
                    const int a = i + k, b = i + k + len / 2;
                    const float tr = re[b] * cr - im[b] * ci, ti = re[b] * ci + im[b] * cr;
                    re[b] = re[a] - tr; im[b] = im[a] - ti;
                    re[a] += tr;        im[a] += ti;
                    const float nr = cr * wr - ci * wi;
                    ci = cr * wi + ci * wr;
                    cr = nr;
                }
            }
        }
    }

    // Auswertung: aus den letzten N Abtastwerten Bänder, Lautstärke, Bassschlag
    struct Analyzer
    {
        std::vector<float> ring = std::vector<float> (N, 0.f);
        int   head = 0;
        float rate = 48000.f;
        std::vector<float> win, re, im;
        float bands[16] = {};
        float level = 0.f, beat = 0.f, presence = 0.f;
        float peakDb = -30.f, bassAvg = 0.f, sinceBeat = 1.f, silentFor = 10.f;
        double phase = 0.0;

        Analyzer()
        {
            win.resize (N);
            for (int i = 0; i < N; ++i)
                win[(size_t) i] = 0.5f - 0.5f * std::cos (6.2831853f * (float) i / (float) (N - 1));   // Hann
            re.resize (N);
            im.resize (N);
        }

        void push (float s)
        {
            ring[(size_t) head] = s;
            head = (head + 1) % N;
        }

        void clear() { std::fill (ring.begin(), ring.end(), 0.f); }

        void step (float dt)
        {
            double sum = 0.0;
            for (int i = 0; i < N; ++i)
            {
                const float s = ring[(size_t) ((head + i) % N)];
                sum += (double) s * s;
                re[(size_t) i] = s * win[(size_t) i];
                im[(size_t) i] = 0.f;
            }
            const float rms = (float) std::sqrt (sum / N);
            Fft (re, im);

            // 16 Bänder logarithmisch von 40 Hz bis 16 kHz
            const float binHz = rate / (float) N;
            float bandDb[16], maxDb = -200.f, bassPow = 0.f;
            int lastBin = 0;
            for (int b = 0; b < 16; ++b)
            {
                const float f0 = 40.f * std::pow (400.f, (float) b / 16.f);
                const float f1 = 40.f * std::pow (400.f, (float) (b + 1) / 16.f);
                int i0 = std::max ((int) (f0 / binHz), lastBin + 1);
                int i1 = std::max ((int) (f1 / binHz), i0);
                i1 = std::min (i1, N / 2 - 1);
                i0 = std::min (i0, i1);
                lastBin = i1;
                float p = 0.f;
                for (int i = i0; i <= i1; ++i)
                    p = std::max (p, re[(size_t) i] * re[(size_t) i] + im[(size_t) i] * im[(size_t) i]);
                if (b < 3)
                    bassPow += p;
                // Höhen haben in Musik weniger Energie: leicht anheben, damit die rechten Balken auch tanzen
                bandDb[b] = 10.f * std::log10 (p + 1e-12f) + (float) b * 0.9f;
                maxDb = std::max (maxDb, bandDb[b]);
            }

            const bool silent = rms < 0.0003f;
            silentFor = silent ? silentFor + dt : 0.f;
            const float targetPresence = silentFor < 1.2f ? 1.f : 0.f;
            presence += (targetPresence - presence) * std::min (1.f, dt * (targetPresence > presence ? 4.f : 1.2f));

            // automatische Verstärkung: Spitze folgt sofort nach oben, sinkt langsam
            if (! silent)
                peakDb = std::max (maxDb, peakDb - dt * 6.f);
            const float range = 42.f;
            for (int b = 0; b < 16; ++b)
            {
                const float v = silent ? 0.f : std::clamp ((bandDb[b] - (peakDb - range)) / range, 0.f, 1.f);
                bands[b] = v > bands[b] ? v : std::max (v, bands[b] - dt * 2.4f);   // schnell hoch, weich runter
            }

            // Lautstärke: -50 dBFS = 0, -6 dBFS = 1
            const float db = 20.f * std::log10 (rms + 1e-9f);
            const float lv = std::clamp ((db + 50.f) / 44.f, 0.f, 1.f);
            level += (lv - level) * std::min (1.f, dt * (lv > level ? 12.f : 3.f));
            phase += (double) (dt * level);

            // Bassschlag: Bass deutlich über dem gleitenden Mittel, höchstens alle 0,22 s
            sinceBeat += dt;
            if (! silent && bassAvg > 0.f && bassPow > bassAvg * 1.7f && sinceBeat > 0.22f)
            {
                beat = 1.f;
                sinceBeat = 0.f;
            }
            bassAvg += (bassPow - bassAvg) * std::min (1.f, dt * 1.5f);
            beat *= std::exp (-dt * 7.f);
        }

        void publish()
        {
            std::lock_guard<std::mutex> lk (mx);
            for (int b = 0; b < 16; ++b)
                shared.bands[b] = bands[b] * presence;
            shared.level = level * presence;
            shared.beat = beat * presence;
            shared.presence = presence;
            shared.phase = phase;
        }
    };

    enum class SampleKind { Float32, Int16, Int24, Int32, Unknown };

    static SampleKind KindOf (const WAVEFORMATEX* wf)
    {
        WORD tag = wf->wFormatTag;
        if (tag == WAVE_FORMAT_EXTENSIBLE && wf->cbSize >= 22)
        {
            const auto* ex = (const WAVEFORMATEXTENSIBLE*) wf;
            if (IsEqualGUID (ex->SubFormat, KSDATAFORMAT_SUBTYPE_IEEE_FLOAT)) tag = WAVE_FORMAT_IEEE_FLOAT;
            else if (IsEqualGUID (ex->SubFormat, KSDATAFORMAT_SUBTYPE_PCM))   tag = WAVE_FORMAT_PCM;
        }
        if (tag == WAVE_FORMAT_IEEE_FLOAT && wf->wBitsPerSample == 32) return SampleKind::Float32;
        if (tag == WAVE_FORMAT_PCM && wf->wBitsPerSample == 16) return SampleKind::Int16;
        if (tag == WAVE_FORMAT_PCM && wf->wBitsPerSample == 24) return SampleKind::Int24;
        if (tag == WAVE_FORMAT_PCM && wf->wBitsPerSample == 32) return SampleKind::Int32;
        return SampleKind::Unknown;
    }

    static float ReadSample (const BYTE* p, SampleKind k)
    {
        switch (k)
        {
            case SampleKind::Float32: { float f; std::memcpy (&f, p, 4); return f; }
            case SampleKind::Int16:   { int16_t v; std::memcpy (&v, p, 2); return (float) v / 32768.f; }
            case SampleKind::Int24:   { const int32_t v = (int32_t) ((uint32_t) p[0] << 8 | (uint32_t) p[1] << 16 | (uint32_t) p[2] << 24) >> 8; return (float) v / 8388608.f; }
            case SampleKind::Int32:   { int32_t v; std::memcpy (&v, p, 4); return (float) v / 2147483648.f; }
            default: return 0.f;
        }
    }

    // Wartet in kleinen Schritten, damit das Beenden schnell geht
    static void Nap (int ms)
    {
        for (int i = 0; i < ms / 20 && running; ++i)
            Sleep (20);
    }

    static void Run()
    {
        CoInitializeEx (nullptr, COINIT_MULTITHREADED);
        Analyzer an;
        LARGE_INTEGER freq, prev, now;
        QueryPerformanceFrequency (&freq);
        QueryPerformanceCounter (&prev);

        while (running)
        {
            IMMDeviceEnumerator* en = nullptr;
            IMMDevice* dev = nullptr;
            IAudioClient* ac = nullptr;
            IAudioCaptureClient* cap = nullptr;
            WAVEFORMATEX* wf = nullptr;
            LPWSTR devId = nullptr;
            bool ok = SUCCEEDED (CoCreateInstance (__uuidof (MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof (IMMDeviceEnumerator), (void**) &en))
                   && SUCCEEDED (en->GetDefaultAudioEndpoint (eRender, eConsole, &dev))
                   && SUCCEEDED (dev->GetId (&devId))
                   && SUCCEEDED (dev->Activate (__uuidof (IAudioClient), CLSCTX_ALL, nullptr, (void**) &ac))
                   && SUCCEEDED (ac->GetMixFormat (&wf))
                   && SUCCEEDED (ac->Initialize (AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 2000000, 0, wf, nullptr))
                   && SUCCEEDED (ac->GetService (__uuidof (IAudioCaptureClient), (void**) &cap))
                   && SUCCEEDED (ac->Start());

            const SampleKind kind = wf ? KindOf (wf) : SampleKind::Unknown;
            if (ok && kind != SampleKind::Unknown)
            {
                an.rate = (float) wf->nSamplesPerSec;
                const int ch = std::max<int> (1, wf->nChannels);
                const int bps = wf->wBitsPerSample / 8;
                const int stride = wf->nBlockAlign;
                float sinceData = 0.f, sinceCheck = 0.f;

                while (running)
                {
                    Sleep (15);
                    UINT32 pkt = 0;
                    HRESULT hr = cap->GetNextPacketSize (&pkt);
                    while (SUCCEEDED (hr) && pkt > 0)
                    {
                        BYTE* data = nullptr;
                        UINT32 frames = 0;
                        DWORD flags = 0;
                        hr = cap->GetBuffer (&data, &frames, &flags, nullptr, nullptr);
                        if (FAILED (hr))
                            break;
                        const bool silentPkt = (flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0;
                        for (UINT32 f = 0; f < frames; ++f)
                        {
                            float s = 0.f;
                            if (! silentPkt)
                                for (int c = 0; c < ch; ++c)
                                    s += ReadSample (data + (size_t) f * stride + (size_t) c * bps, kind);
                            an.push (s / (float) ch);
                        }
                        cap->ReleaseBuffer (frames);
                        sinceData = 0.f;
                        hr = cap->GetNextPacketSize (&pkt);
                    }
                    if (FAILED (hr))
                        break;                                   // Gerät weg oder gewechselt: neu verbinden

                    QueryPerformanceCounter (&now);
                    const float dt = std::clamp ((float) (now.QuadPart - prev.QuadPart) / (float) freq.QuadPart, 0.f, 0.25f);
                    prev = now;

                    // Spielt nichts, liefert Windows gar keine Pakete: dann gilt es als still
                    sinceData += dt;
                    if (sinceData > 0.15f)
                        an.clear();

                    an.step (dt);
                    an.publish();

                    // alle 2 s prüfen, ob ein anderes Wiedergabegerät zum Standard wurde
                    sinceCheck += dt;
                    if (sinceCheck > 2.f)
                    {
                        sinceCheck = 0.f;
                        IMMDevice* d2 = nullptr;
                        LPWSTR id2 = nullptr;
                        bool changed = false;
                        if (SUCCEEDED (en->GetDefaultAudioEndpoint (eRender, eConsole, &d2)) && SUCCEEDED (d2->GetId (&id2)))
                            changed = std::wcscmp (id2, devId) != 0;
                        if (id2) CoTaskMemFree (id2);
                        SafeRelease (d2);
                        if (changed)
                            break;
                    }
                }
                ac->Stop();
            }

            if (wf) CoTaskMemFree (wf);
            if (devId) CoTaskMemFree (devId);
            SafeRelease (cap);
            SafeRelease (ac);
            SafeRelease (dev);
            SafeRelease (en);

            if (running)
            {
                // kein Gerät oder Fehler: als still melden und später nochmals versuchen
                an.clear();
                an.step (0.5f);
                an.publish();
                Nap (1000);
                QueryPerformanceCounter (&prev);
            }
        }
        CoUninitialize();
    }
}

// Startet oder beendet die Messung je nach Schalter (wird bei jedem Bild aufgerufen)
static void AudioEnsure (bool on)
{
    on = on && gAudioAllowed;
    if (on && ! audio::worker.joinable())
    {
        audio::running = true;
        audio::worker = std::thread (audio::Run);
    }
    else if (! on && audio::worker.joinable())
    {
        audio::running = false;
        audio::worker.join();
        std::lock_guard<std::mutex> lk (audio::mx);
        audio::shared = AudioFrame {};
    }
}

static void AudioShutdown() { AudioEnsure (false); }

static AudioFrame AudioGet()
{
    std::lock_guard<std::mutex> lk (audio::mx);
    return audio::shared;
}
