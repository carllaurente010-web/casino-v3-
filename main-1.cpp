#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <functional>
#include <memory>
#include <SDL3/SDL_main.h>


namespace gfx {

constexpr float kPi = 3.14159265358979f;

struct Color { float r, g, b, a; };

inline Color withA(Color c, float a) { c.a = a; return c; }
inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
inline Color lerp(const Color& a, const Color& b, float t) {
    return Color{a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t,
                 a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t};
}
inline float easeOutCubic(float t) { t = clamp01(t); float u = 1.f - t; return 1.f - u * u * u; }

const Color kGold{0.96f, 0.78f, 0.30f, 1.f};
const Color kGoldDark{0.62f, 0.42f, 0.10f, 1.f};
const Color kRed{0.70f, 0.07f, 0.12f, 1.f};
const Color kDeepRed{0.20f, 0.02f, 0.05f, 1.f};
const Color kBlack{0.03f, 0.02f, 0.03f, 1.f};
const Color kIvory{0.97f, 0.94f, 0.88f, 1.f};

inline SDL_Vertex vert(float x, float y, const Color& c) {
    SDL_Vertex v;
    v.position = SDL_FPoint{x, y};
    v.color = SDL_FColor{c.r, c.g, c.b, c.a};
    v.tex_coord = SDL_FPoint{0.f, 0.f};
    return v;
}

inline void setColor(SDL_Renderer* r, const Color& c) {
    SDL_SetRenderDrawColorFloat(r, c.r, c.g, c.b, c.a);
}

inline void fillRect(SDL_Renderer* r, SDL_FRect rc, const Color& c) {
    setColor(r, c);
    SDL_RenderFillRect(r, &rc);
}

inline void gradientRect(SDL_Renderer* r, const SDL_FRect& rc, const Color& top, const Color& bottom) {
    SDL_Vertex v[4] = {vert(rc.x, rc.y, top), vert(rc.x + rc.w, rc.y, top),
                       vert(rc.x, rc.y + rc.h, bottom), vert(rc.x + rc.w, rc.y + rc.h, bottom)};
    const int idx[6] = {0, 1, 2, 2, 1, 3};
    SDL_RenderGeometry(r, nullptr, v, 4, idx, 6);
}

inline void triangle(SDL_Renderer* r, float x1, float y1, const Color& c1, float x2, float y2,
                     const Color& c2, float x3, float y3, const Color& c3) {
    SDL_Vertex v[3] = {vert(x1, y1, c1), vert(x2, y2, c2), vert(x3, y3, c3)};
    SDL_RenderGeometry(r, nullptr, v, 3, nullptr, 0);
}

inline void fillCircle(SDL_Renderer* r, float cx, float cy, float rad, const Color& inner,
                       const Color& outer, int seg = 40) {
    seg = std::max(3, std::min(seg, 64));
    SDL_Vertex v[66];
    int idx[64 * 3];
    v[0] = vert(cx, cy, inner);
    for (int i = 0; i < seg; ++i) {
        float a = 2.f * kPi * (float)i / (float)seg;
        v[i + 1] = vert(cx + std::cos(a) * rad, cy + std::sin(a) * rad, outer);
        idx[i * 3] = 0;
        idx[i * 3 + 1] = i + 1;
        idx[i * 3 + 2] = 1 + (i + 1) % seg;
    }
    SDL_RenderGeometry(r, nullptr, v, seg + 1, idx, seg * 3);
}

inline void sector(SDL_Renderer* r, float cx, float cy, float rad, float a0, float a1,
                   const Color& c, int segs = 10) {
    segs = std::max(1, std::min(segs, 60));
    SDL_Vertex v[64];
    int idx[60 * 3];
    v[0] = vert(cx, cy, c);
    for (int i = 0; i <= segs; ++i) {
        float a = a0 + (a1 - a0) * (float)i / (float)segs;
        v[i + 1] = vert(cx + std::cos(a) * rad, cy + std::sin(a) * rad, c);
    }
    for (int i = 0; i < segs; ++i) {
        idx[i * 3] = 0;
        idx[i * 3 + 1] = i + 1;
        idx[i * 3 + 2] = i + 2;
    }
    SDL_RenderGeometry(r, nullptr, v, segs + 2, idx, segs * 3);
}

inline void ring(SDL_Renderer* r, float cx, float cy, float rad, float thick, const Color& c,
                 int seg = 48) {
    seg = std::max(3, std::min(seg, 64));
    SDL_Vertex v[128];
    int idx[64 * 6];
    float ro = rad + thick * 0.5f, ri = std::max(0.f, rad - thick * 0.5f);
    for (int i = 0; i < seg; ++i) {
        float a = 2.f * kPi * (float)i / (float)seg;
        float ca = std::cos(a), sa = std::sin(a);
        v[i * 2] = vert(cx + ca * ro, cy + sa * ro, c);
        v[i * 2 + 1] = vert(cx + ca * ri, cy + sa * ri, c);
        int n = (i + 1) % seg;
        idx[i * 6 + 0] = i * 2;
        idx[i * 6 + 1] = i * 2 + 1;
        idx[i * 6 + 2] = n * 2;
        idx[i * 6 + 3] = n * 2;
        idx[i * 6 + 4] = i * 2 + 1;
        idx[i * 6 + 5] = n * 2 + 1;
    }
    SDL_RenderGeometry(r, nullptr, v, seg * 2, idx, seg * 6);
}

inline void roundRect(SDL_Renderer* r, const SDL_FRect& rc, float rad, const Color& top,
                      const Color& bottom) {
    constexpr int kArc = 6;
    constexpr int kPts = 4 * (kArc + 1);
    rad = std::max(0.f, std::min(rad, std::min(rc.w, rc.h) * 0.5f));
    SDL_Vertex v[kPts + 1];
    int idx[kPts * 3];
    const float cxs[4] = {rc.x + rad, rc.x + rc.w - rad, rc.x + rc.w - rad, rc.x + rad};
    const float cys[4] = {rc.y + rad, rc.y + rad, rc.y + rc.h - rad, rc.y + rc.h - rad};
    const float starts[4] = {kPi, 1.5f * kPi, 0.f, 0.5f * kPi};
    v[0] = vert(rc.x + rc.w * 0.5f, rc.y + rc.h * 0.5f, lerp(top, bottom, 0.5f));
    int n = 1;
    for (int c = 0; c < 4; ++c) {
        for (int i = 0; i <= kArc; ++i) {
            float a = starts[c] + 0.5f * kPi * (float)i / (float)kArc;
            float px = cxs[c] + std::cos(a) * rad, py = cys[c] + std::sin(a) * rad;
            float t = rc.h > 0.f ? clamp01((py - rc.y) / rc.h) : 0.f;
            v[n++] = vert(px, py, lerp(top, bottom, t));
        }
    }
    for (int i = 0; i < kPts; ++i) {
        idx[i * 3] = 0;
        idx[i * 3 + 1] = 1 + i;
        idx[i * 3 + 2] = 1 + (i + 1) % kPts;
    }
    SDL_RenderGeometry(r, nullptr, v, kPts + 1, idx, kPts * 3);
}

inline void roundRect(SDL_Renderer* r, const SDL_FRect& rc, float rad, const Color& c) {
    roundRect(r, rc, rad, c, c);
}

inline void line(SDL_Renderer* r, float x1, float y1, float x2, float y2, float thick,
                 const Color& c) {
    float dx = x2 - x1, dy = y2 - y1;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.0001f) return;
    float nx = -dy / len * thick * 0.5f, ny = dx / len * thick * 0.5f;
    SDL_Vertex v[4] = {vert(x1 + nx, y1 + ny, c), vert(x1 - nx, y1 - ny, c),
                       vert(x2 + nx, y2 + ny, c), vert(x2 - nx, y2 - ny, c)};
    const int idx[6] = {0, 1, 2, 2, 1, 3};
    SDL_RenderGeometry(r, nullptr, v, 4, idx, 6);
}

inline SDL_FRect scaleRect(const SDL_FRect& r, float s) {
    return SDL_FRect{r.x + r.w * 0.5f * (1.f - s), r.y + r.h * 0.5f * (1.f - s), r.w * s, r.h * s};
}

// Uses SDL's built-in 8x8 debug font (SDL 3.2+). ASCII only. align: 0 left, 1 center, 2 right.
inline float textWidth(const std::string& s, float scale) {
    return (float)s.size() * (float)SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * scale;
}

inline float text(SDL_Renderer* r, const std::string& s, float x, float y, float scale,
                  const Color& c, int align = 0) {
    float w = textWidth(s, scale);
    if (align == 1) x -= w * 0.5f;
    else if (align == 2) x -= w;
    SDL_SetRenderScale(r, scale, scale);
    setColor(r, c);
    SDL_RenderDebugText(r, x / scale, y / scale, s.c_str());
    SDL_SetRenderScale(r, 1.f, 1.f);
    return w;
}

}  // namespace gfx


enum class Sfx { Tick, Click, Whoosh, Chime, Coin, Back, Count };

// Procedural audio: all sounds are synthesized at start-up, mixed on the main
// thread and streamed through an SDL3 audio stream (no asset files needed).
class Audio {
public:
    Audio() = default;
    ~Audio() { shutdown(); }
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    bool init();
    void shutdown();
    void update();  // call once per frame
    void play(Sfx s);
    void pause(bool p);
    bool ready() const { return ready_; }

    void setMasterVolume(float v) { master_ = v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
    void setMusicVolume(float v) { musicVol_ = v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
    void setSfxVolume(float v) { sfxVol_ = v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }

private:
    static constexpr int kRate = 44100;
    struct Voice {
        const std::vector<int16_t>* buf = nullptr;
        size_t pos = 0;
    };
    void synthesize();
    void mixChunk();

    SDL_AudioStream* stream_ = nullptr;
    bool ready_ = false;
    bool paused_ = false;
    float master_ = 0.8f, musicVol_ = 0.5f, sfxVol_ = 0.9f;
    std::array<std::vector<int16_t>, (size_t)Sfx::Count> sfx_;
    std::vector<int16_t> music_;
    size_t musicPos_ = 0;
    std::array<Voice, 12> voices_;
    size_t nextVoice_ = 0;
};




namespace audio_detail {
constexpr float kTwoPi = 6.28318530718f;

std::vector<int16_t> make(int rate, float dur, const std::function<float(float)>& f) {
    const size_t n = (size_t)(dur * (float)rate);
    std::vector<int16_t> out(n);
    for (size_t i = 0; i < n; ++i) {
        float v = f((float)i / (float)rate);
        v = std::max(-1.f, std::min(1.f, v));
        out[i] = (int16_t)(v * 30000.f);
    }
    return out;
}
}  // namespace audio_detail
using namespace audio_detail;

inline bool Audio::init() {
    if (ready_) return true;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_Log("Audio disabled: %s", SDL_GetError());
        return false;
    }
    SDL_AudioSpec spec;
    SDL_zero(spec);
    spec.format = SDL_AUDIO_S16;
    spec.channels = 1;
    spec.freq = kRate;
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (!stream_) {
        SDL_Log("Audio disabled: %s", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return false;
    }
    synthesize();
    SDL_ResumeAudioStreamDevice(stream_);
    ready_ = true;
    return true;
}

inline void Audio::shutdown() {
    if (stream_) {
        SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
    }
    if (ready_) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        ready_ = false;
    }
}

inline void Audio::synthesize() {
    const int R = kRate;
    uint32_t rng = 12345u;
    auto noise = [&rng]() {
        rng = rng * 1664525u + 1013904223u;
        return ((float)(rng >> 8) / (float)(1u << 24)) * 2.f - 1.f;
    };
    auto blip = [](float t, float f, float decay) {
        return std::sin(kTwoPi * f * t) * std::exp(-t * decay);
    };

    sfx_[(size_t)Sfx::Tick] = make(R, 0.04f, [&](float t) { return 0.5f * blip(t, 1500.f, 90.f); });
    sfx_[(size_t)Sfx::Click] = make(R, 0.10f, [&](float t) {
        float a = blip(t, 700.f, 40.f);
        float b = t > 0.03f ? blip(t - 0.03f, 1050.f, 40.f) : 0.f;
        return 0.5f * (a + b);
    });
    sfx_[(size_t)Sfx::Back] = make(R, 0.12f, [&](float t) {
        float f = 620.f - 2000.f * t;
        return 0.45f * std::sin(kTwoPi * f * t) * std::exp(-t * 20.f);
    });
    float lp = 0.f;
    sfx_[(size_t)Sfx::Whoosh] = make(R, 0.35f, [&](float t) {
        float alpha = 0.02f + 0.3f * (t / 0.35f);
        lp += alpha * (noise() - lp);
        return lp * std::sin(3.14159265f * t / 0.35f) * 2.5f;
    });
    const float notes[4] = {523.25f, 659.25f, 783.99f, 1046.5f};
    sfx_[(size_t)Sfx::Chime] = make(R, 1.1f, [&](float t) {
        float s = 0.f;
        for (int i = 0; i < 4; ++i) {
            float lt = t - 0.09f * (float)i;
            if (lt < 0.f) continue;
            s += blip(lt, notes[i], 4.f) + 0.3f * blip(lt, notes[i] * 2.f, 6.f);
        }
        return 0.22f * s;
    });
    sfx_[(size_t)Sfx::Coin] = make(R, 0.45f, [&](float t) {
        float s = blip(t, 1318.5f, 9.f);
        if (t > 0.07f) s += blip(t - 0.07f, 1975.5f, 8.f);
        return 0.35f * s;
    });

    const float pad[5] = {110.f, 164.75f, 220.f, 277.25f, 329.5f};
    music_ = make(R, 4.f, [&](float t) {
        float s = 0.f;
        for (int i = 0; i < 5; ++i) {
            float trem = 0.7f + 0.3f * std::sin(kTwoPi * 0.5f * t + (float)i);
            s += std::sin(kTwoPi * pad[i] * t) * trem;
        }
        return 0.16f * s;
    });
}

inline void Audio::play(Sfx s) {
    if (!ready_ || s == Sfx::Count) return;
    Voice& v = voices_[nextVoice_];
    nextVoice_ = (nextVoice_ + 1) % voices_.size();
    v.buf = &sfx_[(size_t)s];
    v.pos = 0;
}

inline void Audio::pause(bool p) {
    if (!ready_ || p == paused_) return;
    paused_ = p;
    if (p) SDL_PauseAudioStreamDevice(stream_);
    else SDL_ResumeAudioStreamDevice(stream_);
}

inline void Audio::update() {
    if (!ready_ || paused_) return;
    const int targetBytes = kRate * 2 / 5;  // keep ~200 ms queued
    for (int guard = 0; guard < 32 && SDL_GetAudioStreamQueued(stream_) < targetBytes; ++guard)
        mixChunk();
}

inline void Audio::mixChunk() {
    constexpr int N = 512;
    float acc[N];
    int16_t out[N];
    std::fill(acc, acc + N, 0.f);
    if (!music_.empty()) {
        const float g = master_ * musicVol_ * 0.5f;
        for (int i = 0; i < N; ++i) {
            acc[i] += (float)music_[musicPos_] * g;
            if (++musicPos_ >= music_.size()) musicPos_ = 0;
        }
    }
    const float sg = master_ * sfxVol_;
    for (Voice& v : voices_) {
        if (!v.buf) continue;
        for (int i = 0; i < N && v.pos < v.buf->size(); ++i) acc[i] += (float)(*v.buf)[v.pos++] * sg;
        if (v.pos >= v.buf->size()) v.buf = nullptr;
    }
    for (int i = 0; i < N; ++i) out[i] = (int16_t)std::max(-32767.f, std::min(32767.f, acc[i]));
    SDL_PutAudioStreamData(stream_, out, (int)sizeof(out));
}



struct Input {
    float x = -1.f, y = -1.f;  // render-space pointer position
    bool down = false, pressed = false, released = false, touch = false, back = false;
    void beginFrame() { pressed = released = back = false; }
    bool inside(const SDL_FRect& r) const {
        return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
    }
};

struct App;

class Scene {
public:
    virtual ~Scene() = default;
    virtual void enter(App&) {}
    virtual void update(App& app, float dt) = 0;
    virtual void render(App& app) = 0;
};

struct App {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    Audio audio;
    Input input;
    int w = 1280, h = 720;
    float ui = 1.f;  // responsive UI unit: 1.0 == 1280x720 or 720x1280
    float time = 0.f;
    long long chips = 10000;  // fictional chips only

    std::unique_ptr<Scene> current, pending;
    float fade = 0.f;  // 1 = fully visible

    void changeScene(std::unique_ptr<Scene> s) {
        if (!pending) pending = std::move(s);
    }

    void updateMetrics() {
        int pw = 0, ph = 0;
        if (SDL_GetCurrentRenderOutputSize(renderer, &pw, &ph) && pw > 0 && ph > 0) {
            w = pw;
            h = ph;
        }
        float mn = (float)std::min(w, h), mx = (float)std::max(w, h);
        ui = std::max(0.4f, std::min(mn / 720.f, mx / 1280.f));
    }

    // Returns false when input should be ignored (during a transition).
    void stepScene(float dt) {
        if (pending) {
            fade -= dt / 0.2f;
            if (fade <= 0.f) {
                fade = 0.f;
                current = std::move(pending);
                pending.reset();
                current->enter(*this);
            }
        } else if (fade < 1.f) {
            fade = std::min(1.f, fade + dt / 0.28f);
        }
        if (pending || fade < 1.f) {
            input.pressed = input.released = input.back = false;
        }
        if (current) current->update(*this, dt);
    }

    void renderScene() {
        if (current) current->render(*this);
        if (fade < 1.f) {
            gfx::fillRect(renderer, SDL_FRect{0.f, 0.f, (float)w, (float)h},
                          gfx::Color{0.f, 0.f, 0.f, 1.f - fade});
        }
    }
};

inline std::string formatChips(long long v) {
    std::string s = std::to_string(v < 0 ? -v : v), out;
    int c = 0;
    for (int i = (int)s.size() - 1; i >= 0; --i) {
        out.insert(out.begin(), s[(size_t)i]);
        if (++c % 3 == 0 && i > 0) out.insert(out.begin(), ',');
    }
    return v < 0 ? "-" + out : out;
}

struct Button {
    SDL_FRect r{};
    std::string label;
    float hover = 0.f, press = 0.f;
    bool armed = false;

    bool update(App& a, float dt) {
        const bool in = a.input.inside(r);
        const bool hov = in && (!a.input.touch || a.input.down);
        const float k = std::min(1.f, dt * 14.f);
        hover += ((hov ? 1.f : 0.f) - hover) * k;
        press += (((armed && in) ? 1.f : 0.f) - press) * std::min(1.f, dt * 20.f);
        bool fired = false;
        if (a.input.pressed && in) {
            armed = true;
            a.audio.play(Sfx::Click);
        }
        if (a.input.released) {
            fired = armed && in;
            armed = false;
        }
        return fired;
    }

    void render(App& a) const {
        SDL_Renderer* rd = a.renderer;
        const float s = 1.f + 0.04f * hover - 0.06f * press;
        SDL_FRect b = gfx::scaleRect(r, s);
        const float rad = b.h * 0.3f;
        if (hover > 0.01f) {
            SDL_FRect g = gfx::scaleRect(b, 1.12f);
            gfx::roundRect(rd, g, rad * 1.3f, gfx::withA(gfx::kGold, 0.22f * hover));
        }
        gfx::roundRect(rd, gfx::scaleRect(b, 1.04f), rad, gfx::kBlack);
        gfx::roundRect(rd, b, rad, gfx::lerp(gfx::kGold, gfx::kIvory, 0.25f * hover), gfx::kGoldDark);
        float ts = std::min(b.h * 0.34f / 8.f * 2.f, b.w * 0.85f / (8.f * (float)std::max<size_t>(1, label.size())));
        gfx::text(rd, label, b.x + b.w * 0.5f, b.y + b.h * 0.5f - 4.f * ts, ts, gfx::kBlack, 1);
    }
};

class Background {
public:
    void init(uint32_t seed) {
        uint32_t s = seed ? seed : 1u;
        auto rnd = [&s]() {
            s ^= s << 13;
            s ^= s >> 17;
            s ^= s << 5;
            return (float)(s & 0xFFFFFFu) / (float)0x1000000;
        };
        for (Dust& d : dust_) {
            d.x = rnd();
            d.y = rnd();
            d.vy = 0.01f + rnd() * 0.03f;
            d.vx = (rnd() - 0.5f) * 0.01f;
            d.size = 1.f + rnd() * 2.5f;
            d.phase = rnd() * 6.28f;
            d.a = 0.25f + rnd() * 0.5f;
        }
    }

    void update(float dt) {
        for (Dust& d : dust_) {
            d.y -= d.vy * dt;
            d.x += d.vx * dt;
            if (d.y < -0.02f) d.y = 1.02f;
            if (d.x < -0.02f) d.x = 1.02f;
            if (d.x > 1.02f) d.x = -0.02f;
        }
    }

    void render(SDL_Renderer* r, int wi, int hi, float t, float ui) const {
        using namespace gfx;
        const float w = (float)wi, h = (float)hi;
        gradientRect(r, SDL_FRect{0.f, 0.f, w, h}, Color{0.10f, 0.01f, 0.03f, 1.f}, Color{0.02f, 0.01f, 0.02f, 1.f});
        fillCircle(r, w * 0.5f, h * 0.55f, std::max(w, h) * 0.65f, Color{0.30f, 0.03f, 0.07f, 0.55f},
                   Color{0.30f, 0.03f, 0.07f, 0.f}, 48);

        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
        const Color cols[3] = {Color{1.f, 0.78f, 0.35f, 0.20f}, Color{1.f, 0.15f, 0.20f, 0.18f},
                               Color{1.f, 0.78f, 0.35f, 0.20f}};
        for (int i = 0; i < 3; ++i) {
            float cx = w * (0.2f + 0.3f * (float)i) + std::sin(t * 0.45f + (float)i * 2.1f) * w * 0.10f;
            float spread = w * 0.16f + std::sin(t * 0.7f + (float)i) * w * 0.02f;
            float bx = cx + std::sin(t * 0.3f + (float)i) * w * 0.12f;
            triangle(r, cx, -h * 0.05f, cols[i], bx - spread, h * 1.02f, withA(cols[i], 0.f), bx + spread,
                     h * 1.02f, withA(cols[i], 0.f));
        }
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

        for (const Dust& d : dust_) {
            float a = d.a * (0.5f + 0.5f * std::sin(t * 2.f + d.phase));
            float rad = d.size * ui * 2.f;
            fillCircle(r, d.x * w, d.y * h, rad, Color{1.f, 0.85f, 0.45f, a}, Color{1.f, 0.85f, 0.45f, 0.f}, 8);
        }
        gradientRect(r, SDL_FRect{0.f, 0.f, w, h * 0.22f}, Color{0.f, 0.f, 0.f, 0.65f}, Color{0.f, 0.f, 0.f, 0.f});
        gradientRect(r, SDL_FRect{0.f, h * 0.78f, w, h * 0.22f}, Color{0.f, 0.f, 0.f, 0.f}, Color{0.f, 0.f, 0.f, 0.65f});
    }

private:
    struct Dust { float x, y, vy, vx, size, phase, a; };
    std::array<Dust, 70> dust_{};
};


struct GameInfo {
    const char* name;
    const char* tag;
    gfx::Color accent;
};

inline const GameInfo kGames[10] = {
    {"BLACKJACK", "BEAT THE DEALER", {0.95f, 0.78f, 0.30f, 1.f}},
    {"POKER", "FIVE CARD DRAW", {0.90f, 0.20f, 0.25f, 1.f}},
    {"ROULETTE", "SPIN THE WHEEL", {0.85f, 0.15f, 0.20f, 1.f}},
    {"BACCARAT", "PLAYER OR BANKER", {0.95f, 0.78f, 0.30f, 1.f}},
    {"DICE", "CRAPS-INSPIRED", {0.95f, 0.45f, 0.20f, 1.f}},
    {"SLOTS", "MATCH THE REELS", {1.00f, 0.80f, 0.20f, 1.f}},
    {"WHEEL OF FORTUNE", "PUZZLE SPIN", {0.30f, 0.80f, 0.90f, 1.f}},
    {"HI-LO", "HIGHER OR LOWER", {0.30f, 0.85f, 0.45f, 1.f}},
    {"KENO", "PICK YOUR NUMBERS", {0.65f, 0.40f, 0.95f, 1.f}},
    {"LUCKY WHEEL", "SPIN TO WIN", {0.95f, 0.30f, 0.65f, 1.f}},
};

namespace icons {
using namespace gfx;

inline void card(SDL_Renderer* r, float cx, float cy, float s, const char* label, const Color& ink) {
    SDL_FRect b{cx - 0.65f * s, cy - 0.9f * s, 1.3f * s, 1.8f * s};
    roundRect(r, SDL_FRect{b.x - 2.f, b.y - 2.f, b.w + 4.f, b.h + 4.f}, s * 0.14f, kGoldDark);
    roundRect(r, b, s * 0.12f, kIvory, Color{0.85f, 0.80f, 0.72f, 1.f});
    float sc = s * 0.075f;
    text(r, label, cx, cy - 4.f * sc, sc, ink, 1);
}

inline void wheel(SDL_Renderer* r, float cx, float cy, float s, float rot, int n, const Color* pal, int np) {
    for (int i = 0; i < n; ++i) {
        float a0 = rot + 2.f * kPi * (float)i / (float)n, a1 = rot + 2.f * kPi * (float)(i + 1) / (float)n;
        sector(r, cx, cy, s, a0, a1, pal[i % np], 6);
    }
    ring(r, cx, cy, s, s * 0.09f, kGold, 40);
    fillCircle(r, cx, cy, s * 0.22f, kGold, kGoldDark, 20);
}

inline void draw(SDL_Renderer* r, int i, float cx, float cy, float s, float t, const Color& ac) {
    const Color red = kRed, blk{0.08f, 0.08f, 0.10f, 1.f};
    switch (i) {
        case 0: card(r, cx - s * 0.25f, cy, s, "21", blk); card(r, cx + s * 0.35f, cy + s * 0.05f, s * 0.9f, "A", red); break;
        case 1: card(r, cx - s * 0.3f, cy, s * 0.95f, "K", red); card(r, cx + s * 0.3f, cy, s * 0.95f, "A", blk); break;
        case 2: {
            const Color p[2] = {red, blk};
            wheel(r, cx, cy, s, t * 0.8f, 12, p, 2);
            float a = -t * 2.2f;
            fillCircle(r, cx + std::cos(a) * s * 0.62f, cy + std::sin(a) * s * 0.62f, s * 0.08f, kIvory, kIvory, 10);
            break;
        }
        case 3: card(r, cx, cy, s, "9", red); break;
        case 4: {
            float bob = std::sin(t * 2.f) * s * 0.06f;
            SDL_FRect d{cx - 0.75f * s, cy - 0.75f * s + bob, 1.5f * s, 1.5f * s};
            roundRect(r, d, s * 0.25f, kIvory, Color{0.82f, 0.78f, 0.70f, 1.f});
            const float o = 0.42f * s;
            const float px[5] = {-o, o, 0.f, -o, o}, py[5] = {-o, -o, 0.f, o, o};
            for (int k = 0; k < 5; ++k) fillCircle(r, cx + px[k], cy + py[k] + bob, s * 0.13f, blk, blk, 14);
            break;
        }
        case 5: {
            SDL_FRect f{cx - 1.1f * s, cy - 0.7f * s, 2.2f * s, 1.4f * s};
            roundRect(r, f, s * 0.2f, kGold, kGoldDark);
            roundRect(r, SDL_FRect{f.x + s * 0.1f, f.y + s * 0.1f, f.w - s * 0.2f, f.h - s * 0.2f}, s * 0.14f, Color{0.05f, 0.02f, 0.04f, 1.f});
            for (int k = 0; k < 3; ++k) {
                float oy = std::sin(t * 3.f + (float)k) * s * 0.06f;
                text(r, "7", cx + ((float)k - 1.f) * s * 0.65f, cy - 4.f * s * 0.14f + oy, s * 0.14f, k == 1 ? kGold : red, 1);
            }
            break;
        }
        case 6: {
            const Color p[4] = {ac, kRed, kGold, Color{0.1f, 0.1f, 0.14f, 1.f}};
            wheel(r, cx, cy, s, t * 0.4f, 8, p, 4);
            triangle(r, cx - s * 0.12f, cy - s * 1.12f, kIvory, cx + s * 0.12f, cy - s * 1.12f, kIvory, cx, cy - s * 0.8f, kIvory);
            break;
        }
        case 7: {
            float k = 0.5f + 0.5f * std::sin(t * 2.f);
            Color up = withA(Color{0.3f, 0.9f, 0.45f, 1.f}, 0.5f + 0.5f * k), dn = withA(kRed, 1.f - 0.5f * k);
            triangle(r, cx, cy - s * 0.95f, up, cx - s * 0.7f, cy - s * 0.1f, up, cx + s * 0.7f, cy - s * 0.1f, up);
            triangle(r, cx, cy + s * 0.95f, dn, cx - s * 0.7f, cy + s * 0.1f, dn, cx + s * 0.7f, cy + s * 0.1f, dn);
            break;
        }
        case 8: {
            for (int gy = 0; gy < 3; ++gy)
                for (int gx = 0; gx < 3; ++gx) {
                    int id = gy * 3 + gx;
                    bool hit = (id == 0 || id == 4 || id == 5 || id == 8);
                    float pulse = hit ? 0.8f + 0.2f * std::sin(t * 4.f + (float)id) : 0.f;
                    float px = cx + ((float)gx - 1.f) * s * 0.62f, py = cy + ((float)gy - 1.f) * s * 0.62f;
                    Color c = hit ? withA(kGold, pulse) : Color{0.25f, 0.18f, 0.30f, 1.f};
                    fillCircle(r, px, py, s * 0.24f, c, hit ? kGoldDark : c, 20);
                }
            break;
        }
        default: {
            const Color p[6] = {ac, kGold, Color{0.35f, 0.15f, 0.55f, 1.f}, kIvory, kRed, Color{0.1f, 0.1f, 0.14f, 1.f}};
            wheel(r, cx, cy, s, t * 1.4f, 12, p, 6);
            triangle(r, cx + s * 1.12f, cy - s * 0.12f, kIvory, cx + s * 1.12f, cy + s * 0.12f, kIvory, cx + s * 0.8f, cy, kIvory);
            break;
        }
    }
}

inline void chip(SDL_Renderer* r, float cx, float cy, float rad) {
    fillCircle(r, cx, cy, rad, kRed, Color{0.45f, 0.03f, 0.08f, 1.f}, 28);
    for (int i = 0; i < 8; ++i) {
        float a = 2.f * kPi * (float)i / 8.f;
        sector(r, cx, cy, rad, a - 0.12f, a + 0.12f, kIvory, 2);
    }
    fillCircle(r, cx, cy, rad * 0.72f, Color{0.55f, 0.04f, 0.09f, 1.f}, Color{0.40f, 0.02f, 0.06f, 1.f}, 28);
    ring(r, cx, cy, rad * 0.62f, rad * 0.08f, kGold, 28);
}
}  // namespace icons

class StubScene : public Scene {
public:
    explicit StubScene(int game) : game_(game) { bg_.init(77u + (uint32_t)game); }
    void update(App& a, float dt) override;
    void render(App& a) override;

private:
    int game_;
    Background bg_;
    Button back_;
};

class LobbyScene : public Scene {
public:
    LobbyScene() { bg_.init(2024u); }
    void enter(App& a) override { t_ = 0.f; a.audio.play(Sfx::Chime); }
    void update(App& a, float dt) override;
    void render(App& a) override;

private:
    struct Layout {
        SDL_FRect tiles[10];
        SDL_FRect pill;
        bool portrait = false;
    };
    Layout layout(const App& a) const;
    void drawTile(App& a, int i, const SDL_FRect& r) const;

    Background bg_;
    float t_ = 0.f;
    float hover_[10] = {};
    float press_[10] = {};
    int armed_ = -1;
    int lastHover_ = -1;
};

inline LobbyScene::Layout LobbyScene::layout(const App& a) const {
    Layout L;
    const float ui = a.ui, w = (float)a.w, h = (float)a.h;
    L.portrait = h > w;
    const float margin = 24.f * ui, gap = 16.f * ui;
    const float headerH = L.portrait ? 200.f * ui : 124.f * ui;
    if (L.portrait) L.pill = SDL_FRect{(w - 320.f * ui) * 0.5f, 112.f * ui, 320.f * ui, 62.f * ui};
    else L.pill = SDL_FRect{w - margin - 300.f * ui, 26.f * ui, 300.f * ui, 62.f * ui};
    const int cols = L.portrait ? 2 : 5, rows = 10 / cols;
    const float tw = (w - 2.f * margin - gap * (float)(cols - 1)) / (float)cols;
    const float th = (h - headerH - margin - gap * (float)(rows - 1)) / (float)rows;
    for (int i = 0; i < 10; ++i) {
        int cx = i % cols, cy = i / cols;
        L.tiles[i] = SDL_FRect{margin + (float)cx * (tw + gap), headerH + (float)cy * (th + gap), tw, th};
    }
    return L;
}

inline void LobbyScene::update(App& a, float dt) {
    t_ += dt;
    bg_.update(dt);
    const Layout L = layout(a);
    int hov = -1;
    for (int i = 0; i < 10; ++i)
        if (a.input.inside(L.tiles[i]) && (!a.input.touch || a.input.down)) hov = i;
    if (hov != lastHover_ && hov >= 0 && !a.input.touch) a.audio.play(Sfx::Tick);
    lastHover_ = hov;

    int hit = -1;
    for (int i = 0; i < 10; ++i)
        if (a.input.inside(L.tiles[i])) hit = i;
    if (a.input.pressed && hit >= 0) {
        armed_ = hit;
        a.audio.play(Sfx::Click);
    }
    for (int i = 0; i < 10; ++i) {
        const float k = std::min(1.f, dt * 12.f);
        hover_[i] += ((i == hov ? 1.f : 0.f) - hover_[i]) * k;
        press_[i] += (((armed_ == i && hit == i && a.input.down) ? 1.f : 0.f) - press_[i]) * k;
    }
    if (a.input.released) {
        if (armed_ >= 0 && armed_ == hit) {
            a.audio.play(Sfx::Whoosh);
            a.changeScene(std::make_unique<StubScene>(armed_));
        }
        armed_ = -1;
    }
}

inline void LobbyScene::drawTile(App& a, int i, const SDL_FRect& base) const {
    using namespace gfx;
    SDL_Renderer* rd = a.renderer;
    const float ui = a.ui;
    float p = easeOutCubic((t_ - 0.05f * (float)i) / 0.5f);
    SDL_FRect r = scaleRect(base, (0.92f + 0.08f * p) * (1.f + 0.04f * hover_[i] - 0.05f * press_[i]));
    r.y += (1.f - p) * 40.f * ui;
    const GameInfo& g = kGames[i];

    roundRect(rd, SDL_FRect{r.x + 4.f * ui, r.y + 8.f * ui, r.w, r.h}, 18.f * ui, Color{0.f, 0.f, 0.f, 0.45f});
    if (hover_[i] > 0.01f)
        roundRect(rd, scaleRect(r, 1.08f), 24.f * ui, withA(g.accent, 0.28f * hover_[i]));
    roundRect(rd, r, 18.f * ui, lerp(kGold, g.accent, 0.35f), kGoldDark);
    SDL_FRect in{r.x + 2.5f * ui, r.y + 2.5f * ui, r.w - 5.f * ui, r.h - 5.f * ui};
    roundRect(rd, in, 16.f * ui, Color{0.17f + 0.08f * hover_[i], 0.05f, 0.08f, 1.f}, Color{0.05f, 0.015f, 0.03f, 1.f});
    gradientRect(rd, SDL_FRect{in.x + 14.f * ui, in.y + 3.f * ui, in.w - 28.f * ui, 2.f * ui},
                 withA(kGold, 0.0f), withA(kGold, 0.0f));

    const bool wide = r.w > r.h * 1.3f;
    const std::string name = g.name, tag = g.tag;
    float ix, iy, isz, tx, ty, tmaxW;
    if (wide) {
        isz = r.h * 0.30f;
        ix = r.x + r.h * 0.5f;
        iy = r.y + r.h * 0.5f;
        tx = r.x + r.h * 0.98f;
        tmaxW = r.x + r.w - 12.f * ui - tx;
        ty = r.y + r.h * 0.5f;
    } else {
        isz = std::min(r.w * 0.27f, r.h * 0.26f);
        ix = r.x + r.w * 0.5f;
        iy = r.y + r.h * 0.40f;
        tx = ix;
        tmaxW = r.w - 16.f * ui;
        ty = r.y + r.h * 0.74f;
    }
    icons::draw(rd, i, ix, iy, isz, t_, g.accent);
    const float ns = std::min(2.6f * ui, tmaxW / (8.f * (float)name.size()));
    const float ts = std::min(1.5f * ui, tmaxW / (8.f * (float)tag.size()));
    const int al = wide ? 0 : 1;
    text(rd, name, tx + 1.5f, ty - 12.f * ui * 1.f + 1.5f, ns, Color{0.f, 0.f, 0.f, 0.8f}, al);
    text(rd, name, tx, ty - 12.f * ui, ns, kGold, al);
    text(rd, tag, tx, ty + 12.f * ui + ns * 4.f, ts, Color{0.80f, 0.70f, 0.62f, 0.9f}, al);
}

inline void LobbyScene::render(App& a) {
    using namespace gfx;
    SDL_Renderer* rd = a.renderer;
    bg_.render(rd, a.w, a.h, a.time, a.ui);
    const Layout L = layout(a);
    const float ui = a.ui, w = (float)a.w;
    const float ts = 5.5f * ui;
    const std::string title = "NEON ROYALE";
    const float tx = L.portrait ? w * 0.5f : 24.f * ui;
    const int al = L.portrait ? 1 : 0;
    const float ty = 24.f * ui;
    const float pulse = 0.5f + 0.5f * std::sin(a.time * 2.f);
    for (int k = 0; k < 4; ++k) {
        float ox = (k % 2 ? 3.f : -3.f) * ui, oy = (k < 2 ? 3.f : -3.f) * ui;
        text(rd, title, tx + ox, ty + oy, ts, Color{1.f, 0.1f, 0.2f, 0.10f + 0.12f * pulse}, al);
    }
    text(rd, title, tx + 3.f * ui, ty + 3.f * ui, ts, kDeepRed, al);
    text(rd, title, tx, ty, ts, kGold, al);
    text(rd, "PREMIUM CASINO  -  FICTIONAL CHIPS ONLY", tx, ty + 56.f * ui, 1.5f * ui, Color{0.85f, 0.75f, 0.65f, 0.85f}, al);

    roundRect(rd, SDL_FRect{L.pill.x - 2.f * ui, L.pill.y - 2.f * ui, L.pill.w + 4.f * ui, L.pill.h + 4.f * ui}, L.pill.h * 0.5f, kGoldDark, kGold);
    roundRect(rd, L.pill, L.pill.h * 0.5f, Color{0.10f, 0.02f, 0.04f, 1.f}, Color{0.03f, 0.01f, 0.02f, 1.f});
    icons::chip(rd, L.pill.x + L.pill.h * 0.5f, L.pill.y + L.pill.h * 0.5f, L.pill.h * 0.36f);
    text(rd, formatChips(a.chips), L.pill.x + L.pill.w - L.pill.h * 0.45f, L.pill.y + L.pill.h * 0.5f - 4.f * 2.6f * ui, 2.6f * ui, kGold, 2);

    for (int i = 0; i < 10; ++i) drawTile(a, i, L.tiles[i]);
}

inline void StubScene::update(App& a, float dt) {
    bg_.update(dt);
    const float ui = a.ui;
    back_.label = "BACK TO LOBBY";
    const float bw = std::min((float)a.w - 40.f * ui, 360.f * ui), bh = 72.f * ui;
    back_.r = SDL_FRect{((float)a.w - bw) * 0.5f, (float)a.h - bh - 40.f * ui, bw, bh};
    if (back_.update(a, dt) || a.input.back) {
        a.audio.play(Sfx::Back);
        a.changeScene(std::make_unique<LobbyScene>());
    }
}

inline void StubScene::render(App& a) {
    using namespace gfx;
    bg_.render(a.renderer, a.w, a.h, a.time, a.ui);
    const float ui = a.ui, cx = (float)a.w * 0.5f, cy = (float)a.h * 0.42f;
    const GameInfo& g = kGames[game_];
    icons::draw(a.renderer, game_, cx, cy - 90.f * ui, 110.f * ui, a.time, g.accent);
    const std::string n = g.name;
    const float ns = std::min(5.f * ui, ((float)a.w - 40.f * ui) / (8.f * (float)n.size()));
    text(a.renderer, n, cx + 3.f, cy + 80.f * ui + 3.f, ns, kDeepRed, 1);
    text(a.renderer, n, cx, cy + 80.f * ui, ns, kGold, 1);
    const std::string msg = "THIS TABLE OPENS IN STAGE 3";
    const float ms = std::min(2.f * ui, ((float)a.w - 40.f * ui) / (8.f * (float)msg.size()));
    text(a.renderer, msg, cx, cy + 80.f * ui + ns * 8.f + 24.f * ui, ms, Color{0.85f, 0.75f, 0.65f, 0.9f}, 1);
    back_.render(a);
}




int main(int, char**) {
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight Portrait PortraitUpsideDown");
    SDL_SetAppMetadata("Neon Royale", "0.1", "com.neonroyale.game");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    App app;
    app.window = SDL_CreateWindow("Neon Royale", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!app.window) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    app.renderer = SDL_CreateRenderer(app.window, nullptr);
    if (!app.renderer) {
        SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
        SDL_DestroyWindow(app.window);
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderVSync(app.renderer, 1);
    SDL_SetRenderDrawBlendMode(app.renderer, SDL_BLENDMODE_BLEND);
    app.audio.init();  // non-fatal if no audio device

    app.current = std::make_unique<LobbyScene>();
    app.current->enter(app);
    app.updateMetrics();

    bool running = true, background = false;
    Uint64 prev = SDL_GetTicksNS();

    while (running) {
        app.input.beginFrame();
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
                case SDL_EVENT_QUIT: running = false; break;
                case SDL_EVENT_WILL_ENTER_BACKGROUND:
                    background = true;
                    app.audio.pause(true);
                    break;
                case SDL_EVENT_DID_ENTER_FOREGROUND:
                    background = false;
                    app.audio.pause(false);
                    prev = SDL_GetTicksNS();
                    break;
                case SDL_EVENT_KEY_DOWN:
                    if (e.key.key == SDLK_ESCAPE || e.key.key == SDLK_AC_BACK) app.input.back = true;
                    break;
                case SDL_EVENT_MOUSE_MOTION:
                    SDL_ConvertEventToRenderCoordinates(app.renderer, &e);
                    app.input.x = e.motion.x;
                    app.input.y = e.motion.y;
                    app.input.touch = (e.motion.which == SDL_TOUCH_MOUSEID);
                    break;
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                case SDL_EVENT_MOUSE_BUTTON_UP:
                    if (e.button.button == SDL_BUTTON_LEFT) {
                        SDL_ConvertEventToRenderCoordinates(app.renderer, &e);
                        app.input.x = e.button.x;
                        app.input.y = e.button.y;
                        app.input.touch = (e.button.which == SDL_TOUCH_MOUSEID);
                        if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                            app.input.down = true;
                            app.input.pressed = true;
                        } else {
                            app.input.down = false;
                            app.input.released = true;
                        }
                    }
                    break;
                default: break;
            }
        }
        if (background) {
            SDL_Delay(100);
            continue;
        }

        const Uint64 now = SDL_GetTicksNS();
        float dt = (float)((double)(now - prev) / 1e9);
        prev = now;
        dt = std::min(dt, 0.05f);
        app.time += dt;
        app.updateMetrics();

        app.stepScene(dt);
        app.audio.update();

        gfx::setColor(app.renderer, gfx::kBlack);
        SDL_RenderClear(app.renderer);
        app.renderScene();
        SDL_RenderPresent(app.renderer);
    }

    app.current.reset();
    app.pending.reset();
    app.audio.shutdown();
    SDL_DestroyRenderer(app.renderer);
    SDL_DestroyWindow(app.window);
    SDL_Quit();
    return 0;
}
