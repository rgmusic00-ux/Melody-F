// ============================================================================
//  MelodyForge - generador de melodias + acordes + bajo (VST3 / Standalone)
//  TODO EN UN SOLO ARCHIVO: escalas, motor, sintetizador, exportacion y GUI.
// ============================================================================
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <functional>
#include <vector>

namespace mf
{
// ----------------------------------------------------------------------------
//  Escalas (todas las que importan)
// ----------------------------------------------------------------------------
struct ScaleDef { const char* name; std::vector<int> iv; };

static const std::vector<ScaleDef>& scales()
{
    static const std::vector<ScaleDef> s = {
        { "Menor natural",          { 0, 2, 3, 5, 7, 8, 10 } },
        { "Mayor",                  { 0, 2, 4, 5, 7, 9, 11 } },
        { "Menor armonica",         { 0, 2, 3, 5, 7, 8, 11 } },
        { "Menor melodica",         { 0, 2, 3, 5, 7, 9, 11 } },
        { "Frigia",                 { 0, 1, 3, 5, 7, 8, 10 } },
        { "Frigia dominante",       { 0, 1, 4, 5, 7, 8, 10 } },
        { "Dorica",                 { 0, 2, 3, 5, 7, 9, 10 } },
        { "Lidia",                  { 0, 2, 4, 6, 7, 9, 11 } },
        { "Mixolidia",              { 0, 2, 4, 5, 7, 9, 10 } },
        { "Locria",                 { 0, 1, 3, 5, 6, 8, 10 } },
        { "Pentatonica menor",      { 0, 3, 5, 7, 10 } },
        { "Pentatonica mayor",      { 0, 2, 4, 7, 9 } },
        { "Blues",                  { 0, 3, 5, 6, 7, 10 } },
        { "Arabe (doble armonica)", { 0, 1, 4, 5, 7, 8, 11 } },
        { "Hungara menor",          { 0, 2, 3, 6, 7, 8, 11 } },
        { "Hirajoshi",              { 0, 2, 3, 7, 8 } },
        { "Tonos enteros",          { 0, 2, 4, 6, 8, 10 } },
        { "Disminuida",             { 0, 2, 3, 5, 6, 8, 9, 11 } },
        { "Cromatica",              { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } }
    };
    return s;
}

// ----------------------------------------------------------------------------
//  Modos de generacion (genero)
// ----------------------------------------------------------------------------
struct ModeDef { const char* name; int bpmLo; int bpmHi; int rhythm; bool seventh; int chordStyle; float densMul; };

static const std::array<ModeDef, 6>& modes()
{
    static const std::array<ModeDef, 6> m = {{
        { "Trap/R&B",  125, 145, 0, true,  0, 1.0f },
        { "Trap Dark", 130, 150, 0, false, 0, 1.0f },
        { "Drill",     140, 145, 1, false, 0, 1.0f },
        { "Reggaeton",  88, 100, 2, false, 1, 1.0f },
        { "Hip-Hop",    80,  95, 3, true,  0, 0.9f },
        { "Lo-Fi",      70,  90, 3, true,  0, 0.6f }
    }};
    return m;
}

// ----------------------------------------------------------------------------
//  Banco de timbres (bells, plucks, leads, keys, synths, pads) + bajo
// ----------------------------------------------------------------------------
struct Patch
{
    const char* name;
    float saw, sq, tri, sine;
    float fmIdx, fmRatio;
    float atk, dec, sus, rel;
    float cutoff, pluck, detune;
};

static const std::array<Patch, 17>& patches()
{
    static const std::array<Patch, 17> p = {{
        { "Bell 1",    0, 0, 0, 1,  1.5f, 3.5f,  .001f, 1.0f, 0.f,  .5f,  .7f, 0.f,  0.f },
        { "Bell 2",    0, 0, 0, 1,  2.2f, 2.0f,  .001f, 1.4f, 0.f,  .6f,  .7f, 0.f,  0.f },
        { "Bell 3",    0, 0, 0, 1,  1.0f, 5.19f, .001f, 1.8f, 0.f,  .8f,  .8f, 0.f,  0.f },
        { "Pluck 1",  .7f, 0, 0, .3f, 0, 1,      .001f, .25f, 0.f,  .12f, .22f, .5f, 0.f },
        { "Pluck 2",   0, .5f, .5f, 0, 0, 1,     .001f, .35f, 0.f,  .15f, .18f, .4f, 0.f },
        { "Pluck 3",   1, 0, 0, 0,  0, 1,        .001f, .18f, 0.f,  .1f,  .12f, .6f, 8.f },
        { "Lead 1",   .8f, .2f, 0, 0, 0, 1,      .005f, .2f,  .7f,  .2f,  .3f,  .15f, 10.f },
        { "Lead 2",    0, 1, 0, 0,  0, 1,        .003f, .2f,  .8f,  .15f, .25f, .1f, 6.f },
        { "Lead 3",    1, 0, 0, 0,  0, 1,        .01f,  .25f, .75f, .25f, .35f, .1f, 14.f },
        { "Key 1",     0, 0, .6f, .4f, 0, 1,     .002f, .8f,  .2f,  .3f,  .3f,  .3f, 0.f },
        { "Key 2",     0, 0, 0, 1,  1.2f, 1.0f,  .002f, 1.2f, .15f, .35f, .5f,  0.f, 0.f },
        { "Key 3",     0, 0, .5f, .5f, 0, 1,     .004f, .6f,  .3f,  .25f, .22f, .2f, 0.f },
        { "Synth 14", .6f, .4f, 0, 0, 0, 1,      .01f,  .4f,  .6f,  .3f,  .25f, .2f, 12.f },
        { "Pad 1",     1, 0, 0, 0,  0, 1,        .35f,  .5f,  .8f,  .8f,  .14f, 0.f, 14.f },
        { "Pad 2",    .5f, 0, .5f, 0, 0, 1,      .5f,   .6f,  .85f, 1.0f, .12f, 0.f, 9.f },
        { "Dark Pad",  0, .6f, 0, .4f, 0, 1,     .45f,  .6f,  .7f,  .9f,  .09f, 0.f, 7.f },
        { "Bass",      0, 0, 0, 1,  0, 1,        .003f, .9f,  .5f,  .15f, .2f,  0.f, 0.f }
    }};
    return p;
}
static const int kNumSounds = 16;   // el patch 16 (bajo) no se muestra en la GUI

struct Preset { const char* name; int chord; int mel; float cs; float ms; };

static const std::array<Preset, 12>& presets()
{
    static const std::array<Preset, 12> p = {{
        { "1 - Dark Bells",     15, 0,  .6f, .2f },
        { "2 - Soft Keys",      11, 9,  .5f, .3f },
        { "3 - Trap Pluck",     14, 3,  .5f, .2f },
        { "4 - Drill Lead",     15, 6,  .6f, .3f },
        { "5 - Reggaeton Pluck", 4, 5,  .3f, .2f },
        { "6 - Glass Bells",    13, 1,  .6f, .2f },
        { "7 - Hip-Hop Keys",    9, 10, .4f, .3f },
        { "8 - Lo-Fi EP",       10, 11, .6f, .4f },
        { "9 - Synth & Pad",    12, 10, .5f, .3f },
        { "10 - Epic Lead",     13, 7,  .5f, .3f },
        { "11 - Ice Bells",     14, 2,  .5f, .2f },
        { "12 - Night Drive",   12, 8,  .5f, .3f }
    }};
    return p;
}

// ----------------------------------------------------------------------------
//  Motor de generacion: melodia + acordes + bajo
// ----------------------------------------------------------------------------
struct Note { double start = 0; double length = 0; int pitch = 60; int velocity = 100; int layer = 0; int voice = 0; };
// layer: 0 = melodia, 1 = acordes, 2 = bajo

struct GenParams { int mode = 0; int scale = 0; int root = 0; int bars = 4; int seed = 1; float density = 0.5f; };

namespace detail
{
struct Slot { int step; int len; int degree; };

static const float* stepWeights (int g)
{
    static const float w[4][16] = {
        { 1.f,.15f,.3f,.7f,.35f,.2f,.8f,.15f,.9f,.2f,.5f,.15f,.7f,.2f,.4f,.25f },   // trap
        { 1.f,.1f,.2f,.8f,.15f,.2f,.8f,.1f,.55f,.15f,.2f,.75f,.1f,.2f,.7f,.15f },   // drill
        { 1.f,.1f,.25f,.9f,.1f,.25f,.9f,.1f,.85f,.1f,.25f,.9f,.1f,.25f,.8f,.2f },   // reggaeton
        { 1.f,.1f,.25f,.15f,.6f,.15f,.3f,.2f,.85f,.15f,.5f,.2f,.65f,.15f,.3f,.2f }  // hip-hop
    };
    return w[juce::jlimit (0, 3, g)];
}

static const float* moveProbs (int g)   // repetir, paso, salto de 2, salto grande
{
    static const float m[4][4] = {
        { .25f, .40f, .20f, .15f }, { .20f, .35f, .25f, .20f },
        { .15f, .50f, .25f, .10f }, { .20f, .45f, .25f, .10f }
    };
    return m[juce::jlimit (0, 3, g)];
}

static std::vector<Slot> makeBar (juce::Random& rng, int g, float density, int n, int nDeg)
{
    const float* w  = stepWeights (g);
    const float* mp = moveProbs (g);
    const float factor = 0.3f + density;

    std::vector<int> steps;
    for (int s = 0; s < 16; ++s)
        if (s == 0 || rng.nextFloat() < juce::jmin (1.f, w[s] * factor))
            steps.push_back (s);

    if (steps.size() < 3) { steps.push_back (8); steps.push_back (12); }
    std::sort (steps.begin(), steps.end());
    steps.erase (std::unique (steps.begin(), steps.end()), steps.end());

    static const int chord[3] = { 0, 2, 4 };
    const int octs = juce::jmax (1, nDeg / n);
    int cur = rng.nextInt (octs) * n + (chord[rng.nextInt (3)] % n);

    std::vector<Slot> out;
    for (size_t i = 0; i < steps.size(); ++i)
    {
        const int s = steps[i];
        const int next = (i + 1 < steps.size()) ? steps[i + 1] : 16;
        int len = next - s;
        if (len > 3 && rng.nextFloat() < 0.5f)
            len = 2 + rng.nextInt (len - 2);

        if (i > 0)
        {
            const float r = rng.nextFloat();
            int dir = rng.nextBool() ? 1 : -1;
            if (cur >= nDeg - 2) dir = -1; else if (cur <= 1) dir = 1;
            int mag;
            if      (r < mp[0])                 mag = 0;
            else if (r < mp[0] + mp[1])         mag = 1;
            else if (r < mp[0] + mp[1] + mp[2]) mag = 2;
            else                                mag = 3 + rng.nextInt (3);
            cur = juce::jlimit (0, nDeg - 1, cur + dir * mag);
        }
        out.push_back ({ s, len, cur });
    }
    return out;
}
} // namespace detail

static std::vector<Note> generate (const GenParams& gp)
{
    juce::Random rng ((juce::int64) gp.seed);
    const auto& md = modes()[(size_t) juce::jlimit (0, 5, gp.mode)];
    const auto& all = scales();
    const auto& sc = all[(size_t) juce::jlimit (0, (int) all.size() - 1, gp.scale)];
    const int n = (int) sc.iv.size();
    const int octs = 2;
    const int nDeg = n * octs;

    auto pitchOf = [&] (int deg, int base)
    {
        deg = juce::jmax (0, deg);
        return juce::jlimit (0, 127, base + (deg / n) * 12 + sc.iv[(size_t) (deg % n)]);
    };

    // progresion de acordes (indices de grado)
    static const int minorP[5][4] = { { 0,5,2,6 }, { 0,3,4,0 }, { 0,6,5,6 }, { 0,5,6,4 }, { 0,2,5,6 } };
    static const int majorP[4][4] = { { 0,4,5,3 }, { 0,5,3,4 }, { 0,3,4,3 }, { 1,4,0,5 } };
    const bool minorish = n >= 3 && sc.iv[2] == 3;
    const int* src = minorish ? minorP[rng.nextInt (5)] : majorP[rng.nextInt (4)];
    int prog[4];
    for (int i = 0; i < 4; ++i) prog[i] = src[i] % n;

    const int chordBase  = 12 * (3 + 1) + gp.root;   // C3
    const int bassBase   = 12 * (2 + 1) + gp.root;   // C2
    const int melodyBase = 12 * (4 + 1) + gp.root;   // C4

    std::vector<Note> notes;

    // ---- acordes y bajo ----
    for (int b = 0; b < gp.bars; ++b)
    {
        const int cd = prog[b % 4];
        std::vector<int> degs = { cd, cd + 2, cd + 4 };
        if (md.seventh) degs.push_back (cd + 6);

        if (md.chordStyle == 0)
        {
            for (size_t j = 0; j < degs.size(); ++j)
            {
                Note c;
                c.start = b * 4.0 + 0.012 * (double) j;
                c.length = 3.85;
                c.pitch = pitchOf (degs[j], chordBase);
                c.velocity = 62 + rng.nextInt (12);
                c.layer = 1; c.voice = (int) j;
                notes.push_back (c);
            }
            Note bs;
            bs.start = b * 4.0; bs.length = 2.4; bs.pitch = pitchOf (cd, bassBase);
            bs.velocity = 105; bs.layer = 2;
            notes.push_back (bs);
            if (rng.nextFloat() < 0.55f)
            {
                Note b2 = bs; b2.start = b * 4.0 + 2.5; b2.length = 1.2; b2.velocity = 92;
                notes.push_back (b2);
            }
        }
        else
        {
            static const int stabs[6] = { 0, 3, 6, 8, 11, 14 };
            for (int s : stabs)
                for (size_t j = 0; j < degs.size(); ++j)
                {
                    Note c;
                    c.start = b * 4.0 + s * 0.25;
                    c.length = 0.45;
                    c.pitch = pitchOf (degs[j], chordBase);
                    c.velocity = (s == 0 || s == 8) ? 88 : 72;
                    c.layer = 1; c.voice = (int) j;
                    notes.push_back (c);
                }
            static const int bassSteps[4] = { 0, 6, 8, 14 };
            for (int s : bassSteps)
            {
                Note bs;
                bs.start = b * 4.0 + s * 0.25; bs.length = 0.6; bs.pitch = pitchOf (cd, bassBase);
                bs.velocity = 100; bs.layer = 2;
                notes.push_back (bs);
            }
        }
    }

    // ---- melodia (acentos sobre notas del acorde) ----
    const auto motif = detail::makeBar (rng, md.rhythm, juce::jlimit (0.f, 1.f, gp.density * md.densMul), n, nDeg);

    auto snap = [&] (int d, const std::vector<int>& pcs)
    {
        for (int off = 0; off <= n; ++off)
            for (int sgn : { 1, -1 })
            {
                const int dd = d + sgn * off;
                if (dd < 0 || dd >= nDeg) continue;
                if (std::find (pcs.begin(), pcs.end(), dd % n) != pcs.end()) return dd;
            }
        return d;
    };

    for (int b = 0; b < gp.bars; ++b)
    {
        auto slots = motif;
        const int phase = b % 4;
        const float mut = phase == 0 ? 0.f : phase == 1 ? 0.25f : phase == 2 ? 0.1f : 0.4f;
        if (phase != 0)
            for (auto& sl : slots)
                if (rng.nextFloat() < mut)
                    sl.degree = juce::jlimit (0, nDeg - 1, sl.degree + (rng.nextBool() ? 1 : -1) * (1 + rng.nextInt (2)));

        const int cd = prog[b % 4];
        const std::vector<int> pcs = { cd % n, (cd + 2) % n, (cd + 4) % n };
        for (auto& sl : slots)
            if (sl.step % 4 == 0) sl.degree = snap (sl.degree, pcs);

        if (b == gp.bars - 1 && gp.bars > 1 && ! slots.empty())
            slots.back().degree = rng.nextInt (octs) * n;

        for (auto& sl : slots)
        {
            Note m;
            m.start = b * 4.0 + sl.step * 0.25;
            m.length = sl.len * 0.25 * 0.95;
            m.pitch = pitchOf (sl.degree, melodyBase);
            m.velocity = juce::jlimit (1, 127, (sl.step % 4 == 0) ? 100 + rng.nextInt (20) : 70 + rng.nextInt (30));
            m.layer = 0;
            notes.push_back (m);
        }
    }
    return notes;
}

// ----------------------------------------------------------------------------
//  Exportar MIDI (3 pistas: Melody, Chords, Bass)
// ----------------------------------------------------------------------------
static bool writeMidi (const std::vector<Note>& notes, double bpm, const juce::File& file)
{
    const int tpq = 960;
    juce::MidiFile mfile;
    mfile.setTicksPerQuarterNote (tpq);
    const char* names[3] = { "Melody", "Chords", "Bass" };

    for (int layer = 0; layer < 3; ++layer)
    {
        juce::MidiMessageSequence seq;
        if (layer == 0)
        {
            auto t = juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (1.0, bpm)));
            t.setTimeStamp (0); seq.addEvent (t);
            auto ts = juce::MidiMessage::timeSignatureMetaEvent (4, 4);
            ts.setTimeStamp (0); seq.addEvent (ts);
        }
        auto nm = juce::MidiMessage::textMetaEvent (3, names[layer]);
        nm.setTimeStamp (0); seq.addEvent (nm);

        for (auto& n : notes)
            if (n.layer == layer)
            {
                auto on = juce::MidiMessage::noteOn (layer + 1, n.pitch, (juce::uint8) n.velocity);
                on.setTimeStamp (n.start * tpq); seq.addEvent (on);
                auto off = juce::MidiMessage::noteOff (layer + 1, n.pitch, (juce::uint8) 0);
                off.setTimeStamp ((n.start + n.length) * tpq); seq.addEvent (off);
            }
        seq.sort();
        seq.updateMatchedPairs();
        mfile.addTrack (seq);
    }

    file.deleteFile();
    juce::FileOutputStream os (file);
    if (! os.openedOk()) return false;
    return mfile.writeTo (os);
}

// ----------------------------------------------------------------------------
//  Sintetizador (polifonico, 48 voces, usa el banco de timbres)
// ----------------------------------------------------------------------------
static float polyBlep (float t, float dt)
{
    if (t < dt)        { t /= dt;             return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

struct SynthVoice
{
    bool active = false, releasing = false;
    int layer = 0, note = -1, samplesLeft = -1, stage = 0;
    const Patch* p = nullptr;
    double ph = 0, ph2 = 0.37, phMod = 0, inc = 0, detuneRatio = 1.0;
    float env = 0, atkInc = 0, decCoef = 0, relCoef = 0, vel = 0, lp = 0, soft = 0;
    float pluckEnv = 1, pluckCoef = 0, fmEnv = 1, fmCoef = 0, gain = 1, pan = 0;
};

class Synth
{
public:
    void prepare (double sr) { sampleRate = sr; for (auto& v : voices) v = SynthVoice(); }

    void trigger (int layer, int patchIdx, float soft, float vol, float pan, int note, float vel, int lenSamples)
    {
        SynthVoice* t = nullptr;
        for (auto& v : voices) if (! v.active) { t = &v; break; }
        if (t == nullptr)
        {
            float best = 1e9f;
            for (auto& v : voices)
            {
                const float score = v.env + (v.releasing ? 0.f : 1.f);
                if (score < best) { best = score; t = &v; }
            }
        }
        const Patch& p = patches()[(size_t) juce::jlimit (0, 16, patchIdx)];
        *t = SynthVoice();
        t->active = true;
        t->layer = layer; t->note = note; t->p = &p;
        t->samplesLeft = lenSamples > 0 ? lenSamples : -1;
        t->inc = juce::MidiMessage::getMidiNoteInHertz (note) / sampleRate;
        t->detuneRatio = std::pow (2.0, (double) p.detune / 1200.0);
        t->soft = soft;
        const double atk = juce::jmax (0.0005, (double) p.atk + (double) soft * 0.10);
        t->atkInc = (float) (1.0 / (atk * sampleRate));
        t->decCoef = (float) std::exp (-1.0 / (juce::jmax (0.01, (double) p.dec) * sampleRate));
        t->relCoef = (float) std::exp (-1.0 / (juce::jmax (0.02, (double) p.rel) * sampleRate));
        t->pluckCoef = (float) std::exp (-1.0 / (0.12 * sampleRate));
        t->fmCoef = (float) std::exp (-1.0 / (juce::jmax (0.05, (double) p.dec * 0.6) * sampleRate));
        t->vel = vel * (1.0f - 0.3f * soft);
        t->gain = vol;
        t->pan = pan;
    }

    void releaseLive (int note)
    {
        for (auto& v : voices)
            if (v.active && v.layer == 0 && v.note == note && v.samplesLeft < 0) v.releasing = true;
    }
    void releaseAll() { for (auto& v : voices) if (v.active) v.releasing = true; }

    void render (float& outL, float& outR)
    {
        float l = 0.f, r = 0.f;
        for (auto& v : voices)
            if (v.active)
            {
                const float o = renderVoice (v);
                l += o * juce::jmin (1.0f, 1.0f - v.pan);
                r += o * juce::jmin (1.0f, 1.0f + v.pan);
            }
        outL = std::tanh (l * 0.45f);
        outR = std::tanh (r * 0.45f);
    }

private:
    float renderVoice (SynthVoice& v)
    {
        const Patch& p = *v.p;
        const float twoPi = juce::MathConstants<float>::twoPi;
        float s = 0.f;

        if (p.fmIdx > 0.f)
        {
            const float mod = std::sin (twoPi * (float) v.phMod);
            s = std::sin (twoPi * (float) v.ph + p.fmIdx * v.fmEnv * (1.f - 0.4f * v.soft) * mod);
            v.phMod += v.inc * (double) p.fmRatio;
            v.phMod -= std::floor (v.phMod);
            v.fmEnv *= v.fmCoef;
        }
        else
        {
            auto osc = [&] (double phase, double inc)
            {
                const float t = (float) phase, dt = (float) inc;
                float out = 0.f;
                if (p.saw > 0.f) out += p.saw * (2.f * t - 1.f - polyBlep (t, dt));
                if (p.sq > 0.f)
                {
                    float q = t < 0.5f ? 1.f : -1.f;
                    q += polyBlep (t, dt);
                    q -= polyBlep (std::fmod (t + 0.5f, 1.f), dt);
                    out += p.sq * q;
                }
                if (p.tri > 0.f)  out += p.tri * (4.f * std::abs (t - 0.5f) - 1.f);
                if (p.sine > 0.f) out += p.sine * std::sin (twoPi * t);
                return out;
            };
            s = osc (v.ph, v.inc);
            if (p.detune > 0.f)
            {
                s = 0.5f * (s + osc (v.ph2, v.inc * v.detuneRatio));
                v.ph2 += v.inc * v.detuneRatio;
                v.ph2 -= std::floor (v.ph2);
            }
        }
        v.ph += v.inc;
        v.ph -= std::floor (v.ph);

        if (v.samplesLeft > 0 && --v.samplesLeft == 0) v.releasing = true;

        if (! v.releasing)
        {
            if (v.stage == 0)
            {
                v.env += v.atkInc;
                if (v.env >= 1.f) { v.env = 1.f; v.stage = 1; }
            }
            else
            {
                v.env = p.sus + (v.env - p.sus) * v.decCoef;
                if (p.sus <= 0.f && v.env < 0.0008f) v.active = false;
            }
        }
        else
        {
            v.env *= v.relCoef;
            if (v.env < 0.0008f) v.active = false;
        }

        const float a = juce::jlimit (0.01f, 0.95f,
            p.cutoff * (1.f - 0.7f * v.soft) + p.pluck * v.pluckEnv * 0.5f * (1.f - 0.5f * v.soft));
        v.pluckEnv *= v.pluckCoef;
        v.lp += a * (s - v.lp);
        return v.lp * v.env * v.vel * v.gain;
    }

    std::array<SynthVoice, 48> voices;
    double sampleRate = 44100.0;
};
} // namespace mf

// ============================================================================
//  PROCESADOR
// ============================================================================
class MelodyForgeProcessor : public juce::AudioProcessor,
                             private juce::AudioProcessorValueTreeState::Listener,
                             private juce::AsyncUpdater
{
public:
    MelodyForgeProcessor();
    ~MelodyForgeProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MelodyForge"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // --- API usada por la GUI ---
    float get (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void setParam (const char* id, float plainValue);
    void generate (bool newSeed);
    std::vector<mf::Note> getMelody() const;
    double getLoopBeats() const { return loopBeats.load(); }
    double getBpm() const { return (double) get ("bpm"); }
    bool isPreviewing() const { return previewing.load(); }
    void setPreview (bool on);
    juce::File exportMidiTemp();
    juce::File exportWavTemp();
    bool exportMidiTo (const juce::File& f);
    bool exportWavTo (const juce::File& f);

    std::atomic<bool> running { false };
    std::atomic<double> playPpq { 0.0 };
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override;

    struct Event { int pos; int type; int note; float vel; int len; int layer; int voice; };
    void configFor (int layer, int& patch, float& soft, float& vol) const;
    static float panFor (int layer, int voice);

    mf::Synth synth;
    juce::SpinLock lock;
    std::vector<mf::Note> melody;
    std::atomic<double> loopBeats { 16.0 };
    int currentSeed = 1;
    int lastMode = 0;
    int lastPreset = 8;

    std::atomic<bool> previewing { false };
    double internalPpq = 0.0;
    bool wasRunning = false;
    double sampleRate = 44100.0;
};

// ============================================================================
//  GUI
// ============================================================================
namespace ui
{
static const juce::Colour kBg       (0xff0e0e10);
static const juce::Colour kPanel    (0xff151518);
static const juce::Colour kField    (0xff1b1b1f);
static const juce::Colour kText     (0xffe8e8ea);
static const juce::Colour kDim      (0xff7a7a82);
static const juce::Colour kMelody   (0xffe6e04a);
static const juce::Colour kBass     (0xff3a4558);
static const juce::Colour kGreen    (0xff3ddc84);
static juce::Colour chordColour (int voice)
{
    static const juce::Colour c[4] = { juce::Colour (0xffa78bfa), juce::Colour (0xff5fd1c8),
                                       juce::Colour (0xff8fd19e), juce::Colour (0xfff0a35e) };
    return c[voice & 3];
}
}

class PianoRoll : public juce::Component
{
public:
    explicit PianoRoll (MelodyForgeProcessor& p) : proc (p) {}

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff0a0a0c));
        g.fillRoundedRectangle (b, 8.0f);

        const auto notes = proc.getMelody();
        const double L = proc.getLoopBeats();
        if (notes.empty() || L <= 0.0) return;

        int lo = 127, hi = 0;
        for (auto& n : notes) { lo = juce::jmin (lo, n.pitch); hi = juce::jmax (hi, n.pitch); }
        lo -= 1; hi += 1;
        const float rowH = b.getHeight() / (float) (hi - lo + 1);

        for (int beat = 0; beat <= (int) L; ++beat)
        {
            const float x = b.getX() + (float) (beat / L) * b.getWidth();
            g.setColour (juce::Colours::white.withAlpha (beat % 4 == 0 ? 0.16f : 0.045f));
            g.drawVerticalLine ((int) x, b.getY(), b.getBottom());
            if (beat % 4 == 0 && beat < (int) L)
            {
                g.setColour (ui::kDim);
                g.setFont (11.0f);
                g.drawText (juce::String (beat / 4 + 1), (int) x + 5, (int) b.getY() + 3, 24, 12, juce::Justification::left);
            }
        }

        for (int layer = 2; layer >= 0; --layer)       // bajo, acordes, melodia encima
            for (auto& n : notes)
            {
                if (n.layer != layer) continue;
                const float x = b.getX() + (float) (n.start / L) * b.getWidth();
                const float w = (float) (n.length / L) * b.getWidth();
                const float y = b.getBottom() - (float) (n.pitch - lo + 1) * rowH;
                const float h = juce::jmax (3.0f, rowH - 1.5f);
                g.setColour (layer == 0 ? ui::kMelody : layer == 1 ? ui::chordColour (n.voice) : ui::kBass);
                g.fillRoundedRectangle (x, y, juce::jmax (3.0f, w - 1.0f), h, 2.5f);
            }

        if (proc.running.load())
        {
            const float x = b.getX() + (float) (proc.playPpq.load() / L) * b.getWidth();
            g.setColour (juce::Colours::white);
            g.drawVerticalLine ((int) x, b.getY(), b.getBottom());
        }
    }

private:
    MelodyForgeProcessor& proc;
};

class ExportButton : public juce::Component
{
public:
    ExportButton (const juce::String& t) : text (t) {}
    std::function<juce::File()> makeFile;
    std::function<void()> onSave;

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (ui::kField);
        g.fillRoundedRectangle (b, 8.0f);
        g.setColour (juce::Colour (0xff2c2c32));
        g.drawRoundedRectangle (b, 8.0f, 1.0f);
        g.setColour (ui::kText);
        g.setFont (13.0f);
        g.drawText (text, getLocalBounds(), juce::Justification::centred);
    }
    void mouseDown (const juce::MouseEvent&) override { dragged = false; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragged && e.getDistanceFromDragStart() > 6 && makeFile)
        {
            dragged = true;
            auto f = makeFile();
            if (f != juce::File())
                juce::DragAndDropContainer::performExternalDragDropOfFiles (juce::StringArray (f.getFullPathName()), false, this);
        }
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! dragged && getLocalBounds().contains (e.getPosition()) && onSave) onSave();
    }
private:
    juce::String text;
    bool dragged = false;
};

class MelodyForgeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MelodyForgeEditor (MelodyForgeProcessor& p)
        : AudioProcessorEditor (&p), proc (p), piano (p), midiBtn ("MIDI"), wavBtn ("WAV")
    {
        auto fill = [this] (juce::ComboBox& cb, const char* id)
        {
            if (auto* pc = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
                cb.addItemList (pc->choices, 1);
            styleCombo (cb);
            addAndMakeVisible (cb);
        };
        fill (modeBox, "mode");   fill (scaleBox, "scale");  fill (rootBox, "root");
        fill (presetBox, "preset"); fill (chordBox, "chordsnd"); fill (melBox, "melsnd");

        modeA   = std::make_unique<ComboAttach> (proc.apvts, "mode",     modeBox);
        scaleA  = std::make_unique<ComboAttach> (proc.apvts, "scale",    scaleBox);
        rootA   = std::make_unique<ComboAttach> (proc.apvts, "root",     rootBox);
        presetA = std::make_unique<ComboAttach> (proc.apvts, "preset",   presetBox);
        chordA  = std::make_unique<ComboAttach> (proc.apvts, "chordsnd", chordBox);
        melA    = std::make_unique<ComboAttach> (proc.apvts, "melsnd",   melBox);

        auto knob = [this] (juce::Slider& s)
        {
            s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            s.setColour (juce::Slider::rotarySliderFillColourId, ui::kText);
            s.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff2c2c32));
            s.setColour (juce::Slider::thumbColourId, ui::kText);
            addAndMakeVisible (s);
        };
        auto bar = [this] (juce::Slider& s)
        {
            s.setSliderStyle (juce::Slider::LinearHorizontal);
            s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            s.setColour (juce::Slider::thumbColourId, ui::kText);
            s.setColour (juce::Slider::trackColourId, juce::Colour (0xff55555c));
            s.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff26262b));
            addAndMakeVisible (s);
        };
        knob (chordSoft); knob (melSoft); bar (chordVol); bar (melVol); bar (densSlider);
        chordSoftA = std::make_unique<SliderAttach> (proc.apvts, "chordsoft", chordSoft);
        melSoftA   = std::make_unique<SliderAttach> (proc.apvts, "melsoft",   melSoft);
        chordVolA  = std::make_unique<SliderAttach> (proc.apvts, "chordvol",  chordVol);
        melVolA    = std::make_unique<SliderAttach> (proc.apvts, "melvol",    melVol);
        densA      = std::make_unique<SliderAttach> (proc.apvts, "density",   densSlider);

        for (auto* b : { &chordPrev, &chordNext, &melPrev, &melNext })
        {
            b->setColour (juce::TextButton::buttonColourId, ui::kField);
            b->setColour (juce::TextButton::textColourOffId, ui::kText);
            addAndMakeVisible (*b);
        }
        chordPrev.onClick = [this] { stepCombo (chordBox, -1); };
        chordNext.onClick = [this] { stepCombo (chordBox, +1); };
        melPrev.onClick   = [this] { stepCombo (melBox, -1); };
        melNext.onClick   = [this] { stepCombo (melBox, +1); };

        genBtn.setColour (juce::TextButton::buttonColourId, juce::Colours::white);
        genBtn.setColour (juce::TextButton::textColourOffId, juce::Colours::black);
        genBtn.onClick = [this] { proc.generate (true); piano.repaint(); };
        addAndMakeVisible (genBtn);

        playBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xffb9b9bd));
        playBtn.setColour (juce::TextButton::textColourOffId, juce::Colours::black);
        playBtn.onClick = [this] { proc.setPreview (! proc.isPreviewing()); };
        addAndMakeVisible (playBtn);

        for (auto* b : { &minorBtn, &majorBtn })
        {
            b->setColour (juce::TextButton::buttonColourId, ui::kField);
            b->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff34343a));
            b->setColour (juce::TextButton::textColourOffId, ui::kDim);
            b->setColour (juce::TextButton::textColourOnId, ui::kText);
            addAndMakeVisible (*b);
        }
        minorBtn.onClick = [this] { proc.setParam ("scale", 0.0f); };
        majorBtn.onClick = [this] { proc.setParam ("scale", 1.0f); };

        midiBtn.makeFile = [this] { return proc.exportMidiTemp(); };
        wavBtn.makeFile  = [this] { return proc.exportWavTemp(); };
        midiBtn.onSave = [this] { saveDialog ("MIDI", "*.mid", "MelodyForge.mid", true); };
        wavBtn.onSave  = [this] { saveDialog ("WAV",  "*.wav", "MelodyForge.wav", false); };
        addAndMakeVisible (midiBtn);
        addAndMakeVisible (wavBtn);
        addAndMakeVisible (piano);

        setSize (980, 640);
        startTimerHz (15);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (ui::kBg);
        g.setColour (ui::kPanel);
        g.fillRoundedRectangle (10.0f, 56.0f, 360.0f, (float) getHeight() - 66.0f, 10.0f);

        g.setColour (ui::kText);
        g.setFont (20.0f);
        g.drawText ("MelodyForge", 24, 14, 200, 30, juce::Justification::centredLeft);
        g.setColour (ui::kDim);
        g.setFont (11.0f);
        g.drawText ("MELODY GENERATOR", 170, 14, 200, 30, juce::Justification::centredLeft);

        const bool run = proc.running.load();
        g.setColour (run ? ui::kGreen : juce::Colour (0xff44444a));
        g.fillEllipse ((float) getWidth() - 200.0f, 24.0f, 10.0f, 10.0f);
        g.setColour (ui::kDim);
        g.drawText (run ? "playing..." : "ready", getWidth() - 184, 14, 170, 30, juce::Justification::centredLeft);

        const auto& m = mf::modes()[(size_t) juce::jlimit (0, 5, (int) proc.get ("mode"))];
        g.setColour (ui::kDim);
        g.setFont (11.0f);
        g.drawText ("PIANO ROLL", 388, 62, 150, 20, juce::Justification::centredLeft);
        g.setColour (ui::kText);
        g.drawText (juce::String (m.bpmLo) + " - " + juce::String (m.bpmHi) + " BPM    (actual "
                        + juce::String ((int) proc.getBpm()) + ")",
                    540, 62, 280, 20, juce::Justification::centred);
        g.setColour (ui::kDim);
        g.drawText (juce::String (1 << (int) proc.get ("bars")) + " BARS  4/4", getWidth() - 170, 62, 150, 20,
                    juce::Justification::centredRight);

        for (auto& c : captions)
        {
            g.setColour (ui::kDim);
            g.setFont (10.0f);
            g.drawText (c.text, c.r, juce::Justification::centredLeft);
        }
    }

    void resized() override
    {
        captions.clear();
        const int x = 22, w = 336;
        auto cap = [this] (const juce::String& t, int cx, int cy, int cw)
        {
            captions.push_back ({ t, juce::Rectangle<int> (cx, cy, cw, 14) });
        };

        cap ("GENERATOR MODE", x, 66, w);       modeBox.setBounds (x, 82, w, 32);
        genBtn.setBounds (x, 124, w, 54);
        playBtn.setBounds (x, 186, w, 38);

        cap ("SCALE", x, 236, w);
        minorBtn.setBounds (x, 252, w / 2, 30);
        majorBtn.setBounds (x + w / 2, 252, w / 2, 30);
        rootBox.setBounds (x, 288, 70, 26);
        scaleBox.setBounds (x + 76, 288, w - 76, 26);

        cap ("PRESET", x, 322, w);              presetBox.setBounds (x, 338, w, 30);
        cap ("DENSITY", x, 376, w);             densSlider.setBounds (x, 392, w, 18);

        cap ("CHORD", x, 418, 100);
        chordPrev.setBounds (x, 434, 26, 32);
        chordBox.setBounds (x + 26, 434, 180, 32);
        chordNext.setBounds (x + 206, 434, 26, 32);
        chordVol.setBounds (x, 472, 232, 16);
        chordSoft.setBounds (x + 262, 428, 52, 52);
        cap ("SOFTNESS", x + 256, 482, 70);

        cap ("MELODY", x, 502, 100);
        melPrev.setBounds (x, 518, 26, 32);
        melBox.setBounds (x + 26, 518, 180, 32);
        melNext.setBounds (x + 206, 518, 26, 32);
        melVol.setBounds (x, 556, 232, 16);
        melSoft.setBounds (x + 262, 512, 52, 52);
        cap ("SOFTNESS", x + 256, 566, 70);

        midiBtn.setBounds (x, 586, w / 2 - 4, 36);
        wavBtn.setBounds (x + w / 2 + 4, 586, w / 2 - 4, 36);
        cap ("clic = guardar  |  arrastra = al DAW", x, 624, w);

        piano.setBounds (380, 86, getWidth() - 392, getHeight() - 96);
    }

private:
    using SliderAttach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttach  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    struct Caption { juce::String text; juce::Rectangle<int> r; };

    static void styleCombo (juce::ComboBox& cb)
    {
        cb.setColour (juce::ComboBox::backgroundColourId, ui::kField);
        cb.setColour (juce::ComboBox::textColourId, ui::kText);
        cb.setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff2c2c32));
        cb.setColour (juce::ComboBox::arrowColourId, ui::kDim);
    }
    static void stepCombo (juce::ComboBox& cb, int d)
    {
        const int n = cb.getNumItems();
        if (n > 0) cb.setSelectedItemIndex ((cb.getSelectedItemIndex() + d + n) % n, juce::sendNotificationSync);
    }
    void saveDialog (const char* title, const char* pattern, const char* defName, bool midi)
    {
        chooser = std::make_unique<juce::FileChooser> (title,
            juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (defName), pattern);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this, midi] (const juce::FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (f == juce::File()) return;
                                  if (midi) proc.exportMidiTo (f); else proc.exportWavTo (f);
                              });
    }
    void timerCallback() override
    {
        playBtn.setButtonText (proc.isPreviewing() ? "STOP" : "PLAY");
        const int sc = (int) proc.get ("scale");
        minorBtn.setToggleState (sc == 0, juce::dontSendNotification);
        majorBtn.setToggleState (sc == 1, juce::dontSendNotification);
        piano.repaint();
        repaint (0, 0, getWidth(), 90);
    }

    MelodyForgeProcessor& proc;
    PianoRoll piano;
    ExportButton midiBtn, wavBtn;

    juce::ComboBox modeBox, scaleBox, rootBox, presetBox, chordBox, melBox;
    juce::Slider chordSoft, melSoft, chordVol, melVol, densSlider;
    juce::TextButton genBtn { "GENERATE" }, playBtn { "PLAY" };
    juce::TextButton minorBtn { "MINOR" }, majorBtn { "MAJOR" };
    juce::TextButton chordPrev { "<" }, chordNext { ">" }, melPrev { "<" }, melNext { ">" };
    std::vector<Caption> captions;

    std::unique_ptr<ComboAttach> modeA, scaleA, rootA, presetA, chordA, melA;
    std::unique_ptr<SliderAttach> chordSoftA, melSoftA, chordVolA, melVolA, densA;
    std::unique_ptr<juce::FileChooser> chooser;
};

// ============================================================================
//  PROCESADOR: implementacion
// ============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout MelodyForgeProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    StringArray modeNames; for (auto& m : mf::modes()) modeNames.add (m.name);
    StringArray scaleNames; for (auto& s : mf::scales()) scaleNames.add (s.name);
    StringArray presetNames; for (auto& p : mf::presets()) presetNames.add (p.name);
    StringArray soundNames; for (int i = 0; i < mf::kNumSounds; ++i) soundNames.add (mf::patches()[(size_t) i].name);

    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 },     "Modo",    modeNames, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 },    "Escala",  scaleNames, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "root", 1 },     "Tonica",
           StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "bars", 1 },     "Compases",
           StringArray { "1", "2", "4", "8" }, 2));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "preset", 1 },   "Preset",  presetNames, 8));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chordsnd", 1 }, "Sonido acordes",  soundNames, 12));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "melsnd", 1 },   "Sonido melodia",  soundNames, 10));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "chordsoft", 1 }, "Softness acordes",
           NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.5f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "melsoft", 1 },   "Softness melodia",
           NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.3f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "chordvol", 1 },  "Volumen acordes",
           NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.7f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "melvol", 1 },    "Volumen melodia",
           NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.8f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "density", 1 },   "Densidad",
           NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.5f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "bpm", 1 },       "BPM",
           NormalisableRange<float> (60.0f, 200.0f, 1.0f), 140.0f));
    return l;
}

static const char* kListenIds[] = { "mode", "scale", "root", "bars", "preset", "density" };

MelodyForgeProcessor::MelodyForgeProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (auto* id : kListenIds) apvts.addParameterListener (id, this);
    lastMode = (int) get ("mode");
    lastPreset = (int) get ("preset");
    generate (true);
}

MelodyForgeProcessor::~MelodyForgeProcessor()
{
    cancelPendingUpdate();
    for (auto* id : kListenIds) apvts.removeParameterListener (id, this);
}

bool MelodyForgeProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void MelodyForgeProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    synth.prepare (sr);
    wasRunning = false;
}

void MelodyForgeProcessor::setParam (const char* id, float plainValue)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
}

void MelodyForgeProcessor::handleAsyncUpdate()
{
    const int mode = (int) get ("mode");
    if (mode != lastMode)
    {
        lastMode = mode;
        const auto& m = mf::modes()[(size_t) juce::jlimit (0, 5, mode)];
        setParam ("bpm", (float) ((m.bpmLo + m.bpmHi) / 2));
    }
    const int preset = (int) get ("preset");
    if (preset != lastPreset)
    {
        lastPreset = preset;
        const auto& pr = mf::presets()[(size_t) juce::jlimit (0, 11, preset)];
        setParam ("chordsnd", (float) pr.chord);
        setParam ("melsnd", (float) pr.mel);
        setParam ("chordsoft", pr.cs);
        setParam ("melsoft", pr.ms);
    }
    generate (false);
}

void MelodyForgeProcessor::generate (bool newSeed)
{
    const int mode = (int) get ("mode");
    if (newSeed)
    {
        currentSeed = juce::Random::getSystemRandom().nextInt (0x7fffffff);
        const auto& m = mf::modes()[(size_t) juce::jlimit (0, 5, mode)];
        setParam ("bpm", (float) juce::Random::getSystemRandom().nextInt (juce::Range<int> (m.bpmLo, m.bpmHi + 1)));
    }

    mf::GenParams p;
    p.mode    = mode;
    p.scale   = (int) get ("scale");
    p.root    = (int) get ("root");
    p.bars    = 1 << (int) get ("bars");
    p.density = get ("density");
    p.seed    = currentSeed;

    auto notes = mf::generate (p);
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        melody.swap (notes);
    }
    loopBeats.store (p.bars * 4.0);
}

std::vector<mf::Note> MelodyForgeProcessor::getMelody() const
{
    const juce::SpinLock::ScopedLockType sl (const_cast<juce::SpinLock&> (lock));
    return melody;
}

void MelodyForgeProcessor::setPreview (bool on)
{
    if (on) internalPpq = 0.0;
    previewing.store (on);
}

void MelodyForgeProcessor::configFor (int layer, int& patch, float& soft, float& vol) const
{
    if (layer == 0)      { patch = (int) get ("melsnd");   soft = get ("melsoft");   vol = get ("melvol"); }
    else if (layer == 1) { patch = (int) get ("chordsnd"); soft = get ("chordsoft"); vol = get ("chordvol"); }
    else                 { patch = 16;                     soft = 0.0f;              vol = get ("chordvol") * 1.1f; }
}

float MelodyForgeProcessor::panFor (int layer, int voice)
{
    if (layer != 1) return 0.0f;
    static const float pans[4] = { -0.35f, 0.0f, 0.35f, 0.0f };
    return pans[voice & 3];
}

juce::File MelodyForgeProcessor::exportMidiTemp()
{
    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory)
                 .getChildFile ("MelodyForge_" + juce::String (currentSeed) + ".mid");
    mf::writeMidi (getMelody(), getBpm(), f);
    return f;
}

juce::File MelodyForgeProcessor::exportWavTemp()
{
    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory)
                 .getChildFile ("MelodyForge_" + juce::String (currentSeed) + ".wav");
    return exportWavTo (f) ? f : juce::File();
}

bool MelodyForgeProcessor::exportMidiTo (const juce::File& f)
{
    return mf::writeMidi (getMelody(), getBpm(), f.withFileExtension ("mid"));
}

bool MelodyForgeProcessor::exportWavTo (const juce::File& fileIn)
{
    const auto f = fileIn.withFileExtension ("wav");
    const auto notes = getMelody();
    if (notes.empty()) return false;

    const double sr = 44100.0, bpm = getBpm();
    const double secPerBeat = 60.0 / bpm;
    const int total = (int) ((loopBeats.load() * secPerBeat + 2.5) * sr);

    struct Ev { int pos; mf::Note n; };
    std::vector<Ev> ev;
    for (auto& n : notes) ev.push_back ({ (int) (n.start * secPerBeat * sr), n });
    std::sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.pos < b.pos; });

    mf::Synth s;
    s.prepare (sr);
    juce::AudioBuffer<float> buf (2, total);
    buf.clear();
    float* L = buf.getWritePointer (0);
    float* R = buf.getWritePointer (1);

    size_t ei = 0;
    for (int i = 0; i < total; ++i)
    {
        while (ei < ev.size() && ev[ei].pos <= i)
        {
            const auto& n = ev[ei++].n;
            int patch; float soft, vol;
            configFor (n.layer, patch, soft, vol);
            s.trigger (n.layer, patch, soft, vol, panFor (n.layer, n.voice), n.pitch,
                       (float) n.velocity / 127.0f, juce::jmax (1, (int) (n.length * secPerBeat * sr)));
        }
        s.render (L[i], R[i]);
    }

    const float peak = buf.getMagnitude (0, total);
    if (peak > 0.0001f) buf.applyGain (0.89f / peak);

    f.deleteFile();
    std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
    if (os == nullptr) return false;
    juce::WavAudioFormat fmt;
    std::unique_ptr<juce::AudioFormatWriter> writer (fmt.createWriterFor (os.get(), sr, 2u, 24, juce::StringPairArray(), 0));
    if (writer == nullptr) return false;
    os.release();
    return writer->writeFromAudioSampleBuffer (buf, 0, total);
}

void MelodyForgeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const int n = buffer.getNumSamples();

    double bpm = getBpm();
    bool hostPlaying = false, havePpq = false;
    double ppq = 0.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            hostPlaying = pos->getIsPlaying();
            if (auto p = pos->getPpqPosition()) { ppq = *p; havePpq = true; }
        }

    bool run = false;
    if (hostPlaying && havePpq) run = true;
    else if (previewing.load()) { ppq = internalPpq; run = true; }

    if (! run && wasRunning) synth.releaseAll();
    wasRunning = run;
    running.store (run);

    std::array<Event, 512> events;
    int ec = 0;

    if (run)
    {
        const double L = loopBeats.load();
        const double blockBeats = (double) n / sampleRate * bpm / 60.0;
        const double p0 = ppq, p1 = ppq + blockBeats;
        playPpq.store (std::fmod (std::max (0.0, ppq), L));

        const juce::SpinLock::ScopedTryLockType tl (lock);
        if (tl.isLocked())
        {
            const long k0 = (long) std::floor (p0 / L);
            for (long k = k0; k <= k0 + 1; ++k)
                for (auto& nt : melody)
                {
                    const double a = (double) k * L + nt.start;
                    if (a >= p0 && a < p1 && ec < 500)
                    {
                        const int pos = juce::jlimit (0, n - 1, (int) ((a - p0) / blockBeats * n));
                        const int len = (int) (nt.length * 60.0 / bpm * sampleRate);
                        events[(size_t) ec++] = { pos, 0, nt.pitch, (float) nt.velocity / 127.0f, len, nt.layer, nt.voice };
                    }
                }
        }
        if (! hostPlaying) internalPpq += blockBeats;
    }

    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (ec >= 510) break;
        if (m.isNoteOn())        events[(size_t) ec++] = { meta.samplePosition, 0, m.getNoteNumber(), m.getFloatVelocity(), -1, 0, 0 };
        else if (m.isNoteOff())  events[(size_t) ec++] = { meta.samplePosition, 1, m.getNoteNumber(), 0.f, 0, 0, 0 };
        else if (m.isAllNotesOff() || m.isAllSoundOff()) events[(size_t) ec++] = { meta.samplePosition, 2, 0, 0.f, 0, 0, 0 };
    }
    std::sort (events.begin(), events.begin() + ec, [] (const Event& a, const Event& b) { return a.pos < b.pos; });

    int patchL[3]; float softL[3], volL[3];
    for (int layer = 0; layer < 3; ++layer) configFor (layer, patchL[layer], softL[layer], volL[layer]);

    float* left = buffer.getWritePointer (0);
    float* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    int ei = 0;
    for (int i = 0; i < n; ++i)
    {
        while (ei < ec && events[(size_t) ei].pos <= i)
        {
            const auto& e = events[(size_t) ei++];
            if (e.type == 0)      synth.trigger (e.layer, patchL[e.layer], softL[e.layer], volL[e.layer],
                                                 panFor (e.layer, e.voice), e.note, e.vel, e.len);
            else if (e.type == 1) synth.releaseLive (e.note);
            else                  synth.releaseAll();
        }
        float l = 0.f, r = 0.f;
        synth.render (l, r);
        left[i] = l;
        if (right != nullptr) right[i] = r;
    }
}

void MelodyForgeProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("seed", currentSeed, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void MelodyForgeProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentSeed = (int) vt.getProperty ("seed", 1);
            apvts.replaceState (vt);
            lastMode = (int) get ("mode");
            lastPreset = (int) get ("preset");
            generate (false);
        }
}

juce::AudioProcessorEditor* MelodyForgeProcessor::createEditor() { return new MelodyForgeEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MelodyForgeProcessor(); }
