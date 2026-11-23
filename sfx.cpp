// sfx.cpp - procedural chip-style sound effects (pulse + triangle + noise, bit-crushed, pitch-varied)
#include "game_internal.h"

// Chip character shared by every effect: pulse + triangle voices only, stepped (sample-and-hold) noise,
// then bit-crushed: 11 kHz sample hold, ~4-bit amplitude and a stepped volume envelope.
static const int   CHIP_HOLD = 4;           // keep every 4th sample (44.1 kHz -> ~11 kHz)
static const float CHIP_LEVELS = 7.f;       // amplitude steps each side of zero (~4 bit)
static const float CHIP_ENV_STEPS = 10.f;   // volume decays in 10 audible steps
static const int   CHIP_NOISE_HOLD = 6;     // noise changes every 6 samples (crunchy, not hissy)
static const float SFX_PITCH_SPREAD = 0.12f;   // every play is +-6% in pitch

// ── Procedural sound effects (no audio files needed) ──────────────────────────
// (Snd ids are declared in game.h)

static std::vector<sf::SoundBuffer> gBufs;
static std::deque<sf::Sound>        gVoices;
static bool gSfxReady = false;

// wave: 0 sine, 1 square, 2 saw, 3 triangle (sine and saw are played as triangle / 25% pulse).  noise: 0..1 mix.
static std::vector<std::int16_t> synth(float f0, float f1, float dur, int wave,
    float noise, float vol, float vibHz = 0.f, float vibDepth = 0.f)
{
    const unsigned SR = 44100;
    const std::size_t n = static_cast<std::size_t>(dur * SR);
    std::vector<std::int16_t> out(n);
    float phase = 0.f;
    std::uint32_t seed = 12345u;
    float held = 0.f, nz = 0.f;
    for (std::size_t i = 0; i < n; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(n);
        float f = f0 + (f1 - f0) * t;
        if (vibHz > 0.f) f *= 1.f + vibDepth * std::sin(6.2831853f * vibHz * t * dur);
        phase += f / SR;
        phase -= std::floor(phase);
        float w;
        switch (wave) {
        case 1:  w = phase < 0.5f ? 1.f : -1.f; break;       // square
        case 2:  w = phase < 0.25f ? 1.f : -1.f; break;      // 25% pulse (replaces saw)
        default: w = 4.f * std::abs(phase - 0.5f) - 1.f; break;   // triangle (replaces sine)
        }
        if (i % CHIP_NOISE_HOLD == 0) {
            seed = seed * 1664525u + 1013904223u;
            nz = static_cast<float>((seed >> 9) & 0xFFFF) / 32768.f - 1.f;
            nz = nz < 0.f ? -1.f : 1.f;                           // 1-bit noise like a chip noise channel
        }
        float s = w * (1.f - noise) + nz * noise;
        if (i % CHIP_HOLD == 0) held = s;                         // sample-and-hold
        float q = std::round(held * CHIP_LEVELS) / CHIP_LEVELS;   // amplitude steps
        float env = (1.f - t); env *= env;
        env = std::floor(env * CHIP_ENV_STEPS + 0.999f) / CHIP_ENV_STEPS;   // stepped envelope
        float atk = std::min(1.f, static_cast<float>(i) / (0.005f * SR));
        out[i] = static_cast<std::int16_t>(q * env * atk * vol * 32767.f);
    }
    return out;
}
static std::vector<std::int16_t> cat(std::vector<std::int16_t> a, const std::vector<std::int16_t>& b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

void sfxInit() {
    if (gSfxReady) return;
    gBufs.resize(SND_COUNT);
    auto add = [](int id, const std::vector<std::int16_t>& smp) {
        (void)gBufs[id].loadFromSamples(smp.data(), smp.size(), 1, 44100, { sf::SoundChannel::Mono });
        };
    add(SND_HIT, synth(240.f, 50.f, 0.22f, 1, 0.5f, 0.8f));
    add(SND_ORB, cat(synth(660.f, 660.f, 0.05f, 0, 0.f, 0.5f), synth(990.f, 990.f, 0.09f, 0, 0.f, 0.5f)));
    add(SND_ORB_SMALL, synth(1400.f, 1700.f, 0.05f, 0, 0.f, 0.35f));
    add(SND_ROLL, synth(250.f, 900.f, 0.16f, 0, 0.6f, 0.5f));
    add(SND_STEP, synth(1000.f, 350.f, 0.20f, 3, 0.05f, 0.55f, 18.f, 0.08f));
    add(SND_BTIME, synth(500.f, 90.f, 0.45f, 0, 0.05f, 0.6f, 9.f, 0.1f));
    add(SND_SACRIFICE, synth(180.f, 60.f, 0.30f, 2, 0.15f, 0.55f));
    add(SND_SHIELD, synth(1300.f, 1250.f, 0.28f, 3, 0.f, 0.55f));
    add(SND_CLEAR, synth(120.f, 1400.f, 0.55f, 0, 0.3f, 0.7f));
    add(SND_GRAZE, synth(2000.f, 2400.f, 0.03f, 0, 0.f, 0.3f));
    add(SND_LASTSTAND, cat(synth(300.f, 300.f, 0.12f, 1, 0.f, 0.5f), synth(150.f, 60.f, 0.45f, 2, 0.1f, 0.6f)));
    add(SND_DEATH, synth(300.f, 40.f, 0.9f, 2, 0.25f, 0.7f));
    add(SND_TYPE, synth(1200.f, 1000.f, 0.03f, 1, 0.15f, 0.3f));
    add(SND_BACKSPACE, synth(500.f, 300.f, 0.04f, 1, 0.1f, 0.3f));
    add(SND_START, cat(cat(synth(440.f, 440.f, 0.07f, 3, 0.f, 0.5f), synth(660.f, 660.f, 0.07f, 3, 0.f, 0.5f)),
        synth(880.f, 880.f, 0.15f, 3, 0.f, 0.55f)));
    add(SND_UI, synth(700.f, 500.f, 0.08f, 3, 0.f, 0.4f));
    add(SND_PICK, cat(cat(synth(520.f, 520.f, 0.06f, 0, 0.f, 0.5f), synth(780.f, 780.f, 0.06f, 0, 0.f, 0.5f)),
        synth(1170.f, 1170.f, 0.14f, 0, 0.f, 0.5f)));
    add(SND_READY, cat(synth(880.f, 880.f, 0.08f, 3, 0.f, 0.45f), synth(1320.f, 1320.f, 0.12f, 3, 0.f, 0.45f)));
    add(SND_SEND, synth(700.f, 450.f, 0.045f, 0, 0.1f, 0.35f));
    add(SND_LASER, synth(1800.f, 300.f, 0.25f, 2, 0.2f, 0.5f));
    add(SND_MINE, synth(180.f, 40.f, 0.3f, 0, 0.55f, 0.8f));
    add(SND_PHASE, synth(200.f, 600.f, 0.4f, 3, 0.1f, 0.55f, 6.f, 0.05f));
    add(SND_ORB_SPAWN, synth(1000.f, 1200.f, 0.05f, 0, 0.f, 0.2f));
    add(SND_SHRINK, synth(400.f, 150.f, 0.35f, 1, 0.1f, 0.5f));
    add(SND_REGEN, synth(600.f, 900.f, 0.1f, 0, 0.f, 0.3f));
    add(SND_PAUSE, synth(600.f, 400.f, 0.1f, 3, 0.f, 0.4f));
    add(SND_SLOW, synth(300.f, 150.f, 0.3f, 0, 0.2f, 0.35f, 5.f, 0.1f));
    add(SND_MIRROR, synth(1500.f, 2200.f, 0.12f, 3, 0.f, 0.45f));
    add(SND_VANISH, synth(900.f, 250.f, 0.35f, 0, 0.4f, 0.4f));
    add(SND_BURST, synth(500.f, 1400.f, 0.09f, 3, 0.2f, 0.4f));
    add(SND_LUCKY, synth(1200.f, 1900.f, 0.14f, 0, 0.f, 0.4f));
    add(SND_PANIC, cat(synth(880.f, 880.f, 0.10f, 1, 0.f, 0.5f), synth(660.f, 660.f, 0.10f, 1, 0.f, 0.5f)));
    for (int i = 0; i < 16; ++i) gVoices.emplace_back(gBufs[0]);
    gSfxReady = true;
}

void playSfx(int id, float vol) {
    if (!gSfxReady || gSfxMuted) return;
    // own tiny RNG so sound variation never touches the game's seeded random streams
    static std::uint32_t rs = 2463534242u;
    static float lastPitch = 1.f;
    float pitch;
    do {
        rs = rs * 1664525u + 1013904223u;
        pitch = (1.f - SFX_PITCH_SPREAD * 0.5f) + SFX_PITCH_SPREAD * (static_cast<float>((rs >> 8) & 0xFFFF) / 65535.f);
    } while (std::abs(pitch - lastPitch) < 0.025f);   // never the same pitch twice in a row
    lastPitch = pitch;
    for (auto& v : gVoices) {
        if (v.getStatus() != sf::SoundSource::Status::Playing) {
            v.setBuffer(gBufs[id]);
            v.setVolume(vol * 0.7f);
            v.setPitch(pitch);
            v.play();
            return;
        }
    }
}

// ── Menu tune ─────────────────────────────────────────────────────────────────────────────
// A slow, soft loop that plays behind the menu: Am - F - C - G twice (8 bars, 84 BPM), a triangle bass,
// a quiet arpeggio and a sparse pentatonic melody. Built from samples like the sound effects (no files).
static const float TUNE_BPM = 84.f;
static const float TUNE_VOLUME = 28.f;        // sf::Sound volume (0-100): tame on purpose
static const float TUNE_PEAK = 0.55f;
static const float TUNE_BASS_VOL = 0.30f, TUNE_ARP_VOL = 0.09f, TUNE_MELODY_VOL = 0.22f;

static std::vector<std::int16_t> buildMenuTune() {
    const float SR = 44100.f;
    const float eighth = 60.f / TUNE_BPM / 2.f;                 // seconds per eighth note
    const int bars = 8, slots = bars * 8;
    const std::size_t total = static_cast<std::size_t>(slots * eighth * SR);
    std::vector<float> mix(total, 0.f);
    auto freq = [](int n) { return 440.f * std::pow(2.f, (n - 69) / 12.f); };
    // one note: shape 0 = triangle, 1 = 25% pulse
    auto note = [&](int startSlot, float lenSlots, int midiNote, float vol, int shape) {
        const std::size_t s0 = static_cast<std::size_t>(startSlot * eighth * SR);
        const std::size_t n = static_cast<std::size_t>(lenSlots * eighth * SR);
        const float f = freq(midiNote);
        float phase = 0.f;
        for (std::size_t i = 0; i < n && s0 + i < total; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(n);
            phase += f / SR; phase -= std::floor(phase);
            const float w = shape == 0 ? 4.f * std::abs(phase - 0.5f) - 1.f : (phase < 0.25f ? 1.f : -1.f);
            const float atk = std::min(1.f, static_cast<float>(i) / (0.012f * SR));
            const float rel = std::min(1.f, (1.f - t) * 6.f);   // soft release
            const float dec = 0.55f + 0.45f * (1.f - t);        // gentle decay
            mix[s0 + i] += w * vol * atk * rel * dec;
        }
        };
    struct Chord { int bass; int arp[3]; };
    const Chord prog[4] = { { 45, { 57, 60, 64 } },    // Am
                            { 41, { 57, 60, 65 } },    // F
                            { 48, { 55, 60, 64 } },    // C
                            { 43, { 55, 59, 62 } } };  // G
    static const int arpOrder[8] = { 0, 1, 2, 1, 0, 1, 2, 1 };
    for (int bar = 0; bar < bars; ++bar) {
        const Chord& c = prog[bar % 4];
        note(bar * 8, 4.f, c.bass, TUNE_BASS_VOL, 0);
        note(bar * 8 + 4, 4.f, c.bass, TUNE_BASS_VOL * 0.8f, 0);
        for (int k = 0; k < 8; ++k) note(bar * 8 + k, 1.6f, c.arp[arpOrder[k]], TUNE_ARP_VOL, 1);
    }
    struct Mel { int bar, slot; float len; int midi; };   // sparse pentatonic phrases (A minor pentatonic)
    const Mel melody[] = {
        { 0, 0, 4, 76 }, { 0, 4, 2, 74 }, { 0, 6, 2, 72 },   // E D C
        { 1, 0, 4, 72 }, { 1, 4, 4, 69 },                    // C A
        { 2, 0, 4, 76 }, { 2, 4, 2, 79 }, { 2, 6, 2, 76 },   // E G E
        { 3, 0, 4, 74 },                                     // D
        { 4, 0, 2, 69 }, { 4, 2, 2, 72 }, { 4, 4, 4, 76 },   // A C E
        { 5, 0, 4, 77 }, { 5, 4, 2, 76 }, { 5, 6, 2, 72 },   // F E C
        { 6, 0, 2, 74 }, { 6, 2, 2, 76 }, { 6, 4, 4, 72 },   // D E C
        { 7, 0, 4, 71 }, { 7, 4, 4, 74 },                    // B D  (leads back to the start)
    };
    for (const Mel& m : melody) note(m.bar * 8 + m.slot, m.len, m.midi, TUNE_MELODY_VOL, 0);

    float peak = 0.001f;
    for (float v : mix) peak = std::max(peak, std::abs(v));
    std::vector<std::int16_t> out(total);
    float held = 0.f;
    for (std::size_t i = 0; i < total; ++i) {
        if (i % 2 == 0) held = mix[i] / peak * TUNE_PEAK;                 // light chip crush (shared character)
        const float q = std::round(held * 31.f) / 31.f;
        out[i] = static_cast<std::int16_t>(q * 32767.f);
    }
    return out;
}

static const float TUNE_FADE_IN = 2.5f;     // seconds to ease in
static const float TUNE_FADE_OUT = 0.6f;    // seconds to fade out

void menuTune(bool wanted, bool muted, float dt) {
    static sf::SoundBuffer buf;
    static std::unique_ptr<sf::Sound> snd;
    static bool tried = false;
    static float gain = 0.f;                // 0..1, eased
    if (wanted && !tried) {
        tried = true;
        const std::vector<std::int16_t> smp = buildMenuTune();
        if (buf.loadFromSamples(smp.data(), smp.size(), 1, 44100, { sf::SoundChannel::Mono })) {
            snd = std::make_unique<sf::Sound>(buf);
            snd->setLooping(true);
        }
    }
    if (!snd) return;
    gain = std::clamp(gain + (wanted ? dt / TUNE_FADE_IN : -dt / TUNE_FADE_OUT), 0.f, 1.f);
    const float eased = gain * gain * (3.f - 2.f * gain);   // smoothstep: no sudden start or stop
    snd->setVolume(muted ? 0.f : TUNE_VOLUME * eased);
    const bool playing = snd->getStatus() == sf::SoundSource::Status::Playing;
    if (gain > 0.f && !playing) snd->play();
    if (gain <= 0.f && playing) snd->stop();
}