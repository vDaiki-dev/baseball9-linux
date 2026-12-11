#pragma once
// BASEBALL 9 - Linux Edition. Personal educational fan port.
// Original game/assets (c) Playus Soft. Code MIT. Not affiliated.
#include <SDL2/SDL.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <mutex>
#include <random>
#include <string>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include "../third_party/stb_image.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "../third_party/stb_truetype.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../third_party/stb_image_write.h"
#include "../third_party/stb_vorbis.c"

namespace b9 {

constexpr int SW = 1280;
constexpr int SH = 720;
constexpr float PI = 3.14159265358979323846f;

static std::mt19937 rng((unsigned)std::chrono::steady_clock::now().time_since_epoch().count());
static float frand(float a, float b) { return a + (b - a) * (rng() / (float)UINT32_MAX); }
static int irand(int a, int b) { return a + (int)(rng() % (unsigned)(b - a + 1)); }
static bool chance(float p) { return frand(0, 1) < p; }
static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }
static bool pointIn(const SDL_Rect& r, int x, int y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }
static bool fileExists(const std::string& p) { std::ifstream f(p); return f.good(); }

static std::vector<unsigned char> readFile(const std::string& p) {
    std::ifstream f(p, std::ios::binary);
    return std::vector<unsigned char>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

static std::string findAssetRoot() {
    const char* env = getenv("BASEBALL9_ASSETS");
    if (env && *env) return env;
    char* bp = SDL_GetBasePath();
    std::string base = bp ? bp : "";
    if (bp) SDL_free(bp);
    const char* rel[] = {"assets/", "../assets/", "../../assets/", "../share/baseball9/assets/", "../../share/baseball9/assets/"};
    for (const char* r : rel) {
        std::string p = base + r;
        if (fileExists(p + "bg/field.png")) return p;
    }
    if (fileExists("assets/bg/field.png")) return "assets/";
    return base + "assets/";
}

struct Tex { SDL_Texture* t = nullptr; int w = 0, h = 0; };

struct Assets {
    SDL_Renderer* r = nullptr;
    std::string root;
    std::map<std::string, Tex> cache;

    Assets(SDL_Renderer* rr, std::string ro) : r(rr), root(std::move(ro)) {}

    Tex* get(const std::string& rel) {
        auto it = cache.find(rel);
        if (it != cache.end()) return &it->second;
        Tex out;
        std::string path = root + rel;
        int w = 0, h = 0, n = 0;
        unsigned char* data = stbi_load(path.c_str(), &w, &h, &n, 4);
        if (!data) {
            SDL_Log("Missing asset: %s", path.c_str());
            cache[rel] = out;
            return &cache[rel];
        }
        SDL_Surface* s = SDL_CreateRGBSurfaceWithFormatFrom(data, w, h, 32, w * 4, SDL_PIXELFORMAT_RGBA32);
        if (s) {
            out.t = SDL_CreateTextureFromSurface(r, s);
            out.w = w; out.h = h;
            SDL_FreeSurface(s);
            if (out.t) SDL_SetTextureBlendMode(out.t, SDL_BLENDMODE_BLEND);
        }
        stbi_image_free(data);
        cache[rel] = out;
        return &cache[rel];
    }

    void draw(const std::string& rel, float x, float y, float w = -1, float h = -1,
              bool flip = false, Uint8 alpha = 255, double angle = 0.0) {
        Tex* t = get(rel);
        if (!t || !t->t) return;
        SDL_Rect dst{(int)x, (int)y, (int)(w < 0 ? t->w : w), (int)(h < 0 ? t->h : h)};
        if (alpha != 255) SDL_SetTextureAlphaMod(t->t, alpha);
        SDL_RendererFlip f = flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        SDL_RenderCopyEx(r, t->t, nullptr, &dst, angle, nullptr, f);
        if (alpha != 255) SDL_SetTextureAlphaMod(t->t, 255);
    }

    void cover(const std::string& rel, int x, int y, int w, int h) {
        Tex* t = get(rel);
        if (!t || !t->t) return;
        float sc = std::max((float)w / t->w, (float)h / t->h);
        int sw = (int)(w / sc), sh = (int)(h / sc);
        SDL_Rect src{(t->w - sw) / 2, (t->h - sh) / 2, sw, sh};
        SDL_Rect dst{x, y, w, h};
        SDL_RenderCopy(r, t->t, &src, &dst);
    }

    bool has(const std::string& rel) { Tex* t = get(rel); return t && t->t; }
};

struct Font {
    SDL_Texture* atlas = nullptr;
    static constexpr int AW = 1024, AH = 1024;
    stbtt_bakedchar cd[96]{};
    bool ok = false;

    bool load(SDL_Renderer* r, const std::string& path) {
        auto bytes = readFile(path);
        if (bytes.empty()) return false;
        std::vector<unsigned char> bitmap(AW * AH, 0);
        stbtt_BakeFontBitmap(bytes.data(), 0, 64.0f, bitmap.data(), AW, AH, 32, 96, cd);
        if (cd['A' - 32].x1 <= cd['A' - 32].x0) return false;
        SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, AW, AH, 32, SDL_PIXELFORMAT_RGBA32);
        if (!s) return false;
        Uint32* px = (Uint32*)s->pixels;
        for (int i = 0; i < AW * AH; ++i)
            px[i] = SDL_MapRGBA(s->format, 255, 255, 255, bitmap[i]);
        atlas = SDL_CreateTextureFromSurface(r, s);
        SDL_FreeSurface(s);
        if (atlas) SDL_SetTextureBlendMode(atlas, SDL_BLENDMODE_BLEND);
        ok = atlas != nullptr;
        return ok;
    }

    float width(const std::string& s, float size) const {
        float sc = size / 64.0f, best = 0, cur = 0;
        for (unsigned char ch : s) {
            if (ch == '\n') { best = std::max(best, cur); cur = 0; continue; }
            if (ch < 32 || ch > 126) continue;
            cur += cd[ch - 32].xadvance * sc;
        }
        return std::max(best, cur);
    }

    void draw(SDL_Renderer* r, const std::string& s, float x, float y, float size,
              SDL_Color col, int align = 0, bool shadow = false) {
        if (!atlas) return;
        if (align == 1) x -= width(s, size) * 0.5f;
        else if (align == 2) x -= width(s, size);
        for (int pass = 0; pass < (shadow ? 2 : 1); ++pass) {
            float cx = x, base = y + size * 0.80f;
            SDL_Color c = pass == 0 ? SDL_Color{0, 0, 0, 255} : col;
            if (pass == 0) { cx += 2; base += 2; }
            SDL_SetTextureColorMod(atlas, c.r, c.g, c.b);
            SDL_SetTextureAlphaMod(atlas, c.a);
            for (unsigned char ch : s) {
                if (ch == '\n') { cx = x; base += size * 1.15f; continue; }
                if (ch < 32 || ch > 126) continue;
                float qx = 0, qy = 0;
                stbtt_aligned_quad q;
                stbtt_GetBakedQuad(cd, AW, AH, ch - 32, &qx, &qy, &q, 1);
                SDL_Rect sr{(int)(q.s0 * AW), (int)(q.t0 * AH),
                            (int)((q.s1 - q.s0) * AW), (int)((q.t1 - q.t0) * AH)};
                float scale = size / 64.0f;
                SDL_Rect dr{(int)(cx + q.x0 * scale), (int)(base + q.y0 * scale),
                            (int)((q.x1 - q.x0) * scale), (int)((q.y1 - q.y0) * scale)};
                SDL_RenderCopy(r, atlas, &sr, &dr);
                cx += cd[ch - 32].xadvance * scale;
            }
        }
        SDL_SetTextureColorMod(atlas, 255, 255, 255);
        SDL_SetTextureAlphaMod(atlas, 255);
    }
};

struct Sound { std::vector<float> pcm; };

struct Audio {
    SDL_AudioDeviceID dev = 0;
    std::mutex mtx;
    std::map<std::string, Sound> sounds;
    struct Voice { std::string key; size_t pos = 0; float vol = 1.0f; };
    std::vector<Voice> voices;
    std::string musicKey;
    size_t musicPos = 0;
    bool musicOn = false, musicLoop = true;
    float musicVol = 0.32f, sfxVol = 0.75f;

    ~Audio() { if (dev) SDL_CloseAudioDevice(dev); }

    static void cb(void* ud, Uint8* stream, int len) {
        Audio* a = (Audio*)ud;
        a->mix((int16_t*)stream, len / 4);
    }

    bool init() {
        SDL_AudioSpec want{}, have{};
        want.freq = 44100;
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = 1024;
        want.callback = cb;
        want.userdata = this;
        dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
        if (!dev) { SDL_Log("Audio device: %s", SDL_GetError()); return false; }
        SDL_PauseAudioDevice(dev, 0);
        return true;
    }

    static std::vector<float> toStereo(const short* data, int frames, int channels, int rate) {
        int outN = (int)((int64_t)frames * 44100 / rate);
        if (outN < 1 || !data) return {};
        std::vector<float> out((size_t)outN * 2);
        for (int i = 0; i < outN; ++i) {
            double sp = (double)i * rate / 44100.0;
            int i0 = (int)sp;
            int i1 = std::min(i0 + 1, frames - 1);
            float f = (float)(sp - i0);
            for (int c = 0; c < 2; ++c) {
                int sc = channels > 1 ? c : 0;
                float a = data[(size_t)i0 * channels + sc] / 32768.0f;
                float b = data[(size_t)i1 * channels + sc] / 32768.0f;
                out[(size_t)i * 2 + c] = a + (b - a) * f;
            }
        }
        return out;
    }

    bool loadWav(const std::string& path, Sound& snd) {
        auto b = readFile(path);
        if (b.size() < 44 || memcmp(b.data(), "RIFF", 4) || memcmp(b.data() + 8, "WAVE", 4)) return false;
        int fmt = 0, ch = 0, bits = 0, rate = 0;
        size_t dataOff = 0, dataLen = 0;
        for (size_t p = 12; p + 8 <= b.size();) {
            char id[5] = {0};
            memcpy(id, b.data() + p, 4);
            uint32_t sz = 0;
            memcpy(&sz, b.data() + p + 4, 4);
            size_t body = p + 8;
            if (!strcmp(id, "fmt ") && body + 16 <= b.size()) {
                uint16_t af = 0, nc = 0, bps = 0;
                uint32_t sr = 0;
                memcpy(&af, b.data() + body, 2);
                memcpy(&nc, b.data() + body + 2, 2);
                memcpy(&sr, b.data() + body + 4, 4);
                memcpy(&bps, b.data() + body + 14, 2);
                fmt = af; ch = nc; rate = (int)sr; bits = bps;
            } else if (!strcmp(id, "data")) {
                dataOff = body; dataLen = sz;
                break;
            }
            p = body + sz + (sz & 1);
        }
        if (!dataOff || fmt != 1 || ch < 1 || ch > 2 || rate < 1 || (bits != 16 && bits != 8)) return false;
        dataLen = std::min(dataLen, b.size() - dataOff);
        int bytes = bits / 8;
        int frames = (int)(dataLen / (bytes * ch));
        std::vector<short> pcm((size_t)frames * ch);
        for (int i = 0; i < frames * ch; ++i) {
            if (bits == 16) {
                int16_t v = 0;
                memcpy(&v, b.data() + dataOff + (size_t)i * 2, 2);
                pcm[i] = v;
            } else {
                pcm[i] = (short)((int)b[dataOff + i] - 128) * 256;
            }
        }
        snd.pcm = toStereo(pcm.data(), frames, ch, rate);
        return !snd.pcm.empty();
    }

    bool loadOgg(const std::string& path, Sound& snd) {
        int ch = 0, rate = 0;
        short* data = nullptr;
        int n = stb_vorbis_decode_filename(path.c_str(), &ch, &rate, &data);
        if (n <= 0 || !data) return false;
        snd.pcm = toStereo(data, n, ch, rate);
        free(data);
        return !snd.pcm.empty();
    }

    bool load(const std::string& key, const std::string& path) {
        Sound snd;
        bool ok = false;
        if (path.size() >= 4 && path.substr(path.size() - 4) == ".ogg") ok = loadOgg(path, snd);
        else ok = loadWav(path, snd);
        if (!ok) SDL_Log("Audio failed: %s", path.c_str());
        else sounds[key] = std::move(snd);
        return ok;
    }

    void playMusic(const std::string& key, bool loop = true) {
        std::lock_guard<std::mutex> lk(mtx);
        if (musicKey == key && musicOn) { musicLoop = loop; return; }
        if (!sounds.count(key)) return;
        musicKey = key; musicPos = 0; musicOn = true; musicLoop = loop;
    }
    void stopMusic() { std::lock_guard<std::mutex> lk(mtx); musicOn = false; }
    void playSfx(const std::string& key, float vol = 1.0f) {
        std::lock_guard<std::mutex> lk(mtx);
        if (!sounds.count(key) || voices.size() > 10) return;
        voices.push_back({key, 0, vol});
    }
    void setMusicVol(float v) { std::lock_guard<std::mutex> lk(mtx); musicVol = v; }
    void setSfxVol(float v) { std::lock_guard<std::mutex> lk(mtx); sfxVol = v; }

    void mix(int16_t* out, int frames) {
        std::lock_guard<std::mutex> lk(mtx);
        const Sound* mus = nullptr;
        if (musicOn) {
            auto it = sounds.find(musicKey);
            if (it != sounds.end()) mus = &it->second;
        }
        for (int i = 0; i < frames; ++i) {
            float l = 0, r = 0;
            if (mus && !mus->pcm.empty()) {
                if (musicPos + 1 < mus->pcm.size()) {
                    l += mus->pcm[musicPos] * musicVol;
                    r += mus->pcm[musicPos + 1] * musicVol;
                    musicPos += 2;
                } else if (musicLoop) {
                    musicPos = 0;
                } else {
                    musicOn = false; mus = nullptr;
                }
            }
            for (auto& v : voices) {
                auto it = sounds.find(v.key);
                if (it == sounds.end() || v.pos + 1 >= it->second.pcm.size()) continue;
                l += it->second.pcm[v.pos] * sfxVol * v.vol;
                r += it->second.pcm[v.pos + 1] * sfxVol * v.vol;
                v.pos += 2;
            }
            voices.erase(std::remove_if(voices.begin(), voices.end(), [&](const Voice& v) {
                auto it = sounds.find(v.key);
                return it == sounds.end() || v.pos >= it->second.pcm.size();
            }), voices.end());
            l = clampf(l, -1, 1); r = clampf(r, -1, 1);
            out[i * 2] = (int16_t)(l * 32767);
            out[i * 2 + 1] = (int16_t)(r * 32767);
        }
    }
};

} // namespace b9
