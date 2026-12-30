#include "vst3/plugin.h"
#include "playing.h"
#include <gdiplus.h>
#include <cstdio>
#include <cassert>
#include <vector>
#include <chrono>
#include <psapi.h>

using namespace oh;
using namespace Gdiplus;

#ifdef NDEBUG
#error The smoke host needs assertions enabled.
#endif

using Event = Steinberg_Vst_Event;

static Event pending[32];
static int eventCount = 0;
static Steinberg_Vst_IEventListVtbl events{
    nullptr,
    nullptr,
    nullptr,
    [](void*) { return eventCount; },
    [](void*, int i, Event* event) {
        *event = pending[i];
        return ok;
    },
    nullptr,
};

static void note(int pitch, bool down, int offset = 0) {
    assert(eventCount < int(std::size(pending)));
    Event& event = pending[eventCount++];
    event = {};
    event.type = down ? 0 : 1;
    event.sampleOffset = offset;
    if (down) {
        auto& noteData = event.Steinberg_Vst_Event_noteOn;
        noteData.pitch = short(pitch);
        noteData.noteId = pitch;
        noteData.velocity = .85f;
    } else {
        auto& noteData = event.Steinberg_Vst_Event_noteOff;
        noteData.pitch = short(pitch);
        noteData.noteId = pitch;
    }
}

static std::vector<unsigned char> state;
static size_t readOffset = 0;
static Steinberg_IBStreamVtbl streamTable{
    nullptr,
    nullptr,
    nullptr,
    [](void*, void* data, int n, int* size) {
        if (readOffset + n > state.size()) {
            return no;
        }
        memcpy(data, state.data() + readOffset, n);
        readOffset += n;
        if (readOffset == state.size()) {
            readOffset = 0;
        }
        *size = n;
        return ok;
    },
    [](void*, void* data, int n, int* size) {
        readOffset = 0;
        state.resize(n);
        memcpy(state.data(), data, n);
        *size = n;
        return ok;
    },
    nullptr,
    nullptr,
};

static void screen(Steinberg_Vst_IEditController* controller, const wchar_t* path = L"build/tree.png") {
    auto view = controller->lpVtbl->createView(controller, "editor");
    assert(view);
    RectI bounds;
    assert(view->lpVtbl->getSize(view, &bounds) == ok);
    assert(bounds.right == 1060 && bounds.bottom == 696);
    HWND parent = CreateWindowW(L"STATIC", L"Test", WS_POPUP, 0, 0, bounds.right, bounds.bottom,
                                nullptr, nullptr, nullptr, nullptr);
    assert(view->lpVtbl->attached(view, parent, "HWND") == ok);
    HWND window = GetWindow(parent, GW_CHILD);
    assert(window);
    HDC dc = GetDC(window), memoryDC = CreateCompatibleDC(dc);
    auto bitmap = CreateCompatibleBitmap(dc, bounds.right, bounds.bottom);
    auto old = SelectObject(memoryDC, bitmap);
    SendMessage(window, WM_PRINTCLIENT, WPARAM(memoryDC), PRF_CLIENT);
    SelectObject(memoryDC, old);
    CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
    {
        Bitmap image(bitmap, nullptr);
        assert(image.Save(path, &png) == Ok);
    }
    DeleteObject(bitmap);
    DeleteDC(memoryDC);
    ReleaseDC(window, dc);
    assert(view->lpVtbl->removed(view) == ok);
    view->lpVtbl->release(view);
    DestroyWindow(parent);
}

static void saveWav(const std::vector<short>& pcm, const char* file = "dist/OpenHarmonic.wav") {
    FILE* f = nullptr;
    fopen_s(&f, file, "wb");
    assert(f);
    uint32_t bytes = uint32_t(pcm.size() * 2);
    uint32_t header[] = {0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16,   0x20001,
                         48000,      192000,     0x100004,   0x61746164, bytes};
    fwrite(header, 1, sizeof header, f);
    fwrite(pcm.data(), 2, pcm.size(), f);
    fclose(f);
}

// Exercise the actual child window without opening or modifying a DAW project.
template <class Tick> static void benchmark(Steinberg_Vst_IEditController* controller, Tick tick) {
    auto parent = CreateWindowW(L"STATIC", L"Bench", WS_POPUP, 0, 0, 1100, 720, nullptr, nullptr,
                                nullptr, nullptr);
    assert(parent);
    HDC dc = CreateCompatibleDC(nullptr);
    auto bitmap = CreateBitmap(1060, 696, 1, 32, nullptr);
    auto old = SelectObject(dc, bitmap);
    assert(old);
    auto resources = []() {
        HANDLE h = GetCurrentProcess();
        PROCESS_MEMORY_COUNTERS_EX m{};
        K32GetProcessMemoryInfo(h, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m), sizeof m);
        printf("GDI %lu USER %lu private %zu KiB\n", GetGuiResources(h, 0), GetGuiResources(h, 1),
               m.PrivateUsage / 1024);
        return std::array<DWORD, 2>{GetGuiResources(h, 0), GetGuiResources(h, 1)};
    };
    auto cycle = [&](bool measure) {
        auto view = controller->lpVtbl->createView(controller, "editor");
        assert(view);
        assert(view->lpVtbl->attached(view, parent, "HWND") == ok);
        HWND w = GetWindow(parent, GW_CHILD);
        assert(w);
        auto paint = [&] {
            SendMessage(w, WM_PRINTCLIENT, WPARAM(dc), PRF_CLIENT);
            GdiFlush();
        };
        paint();
        if (measure) {
            auto time = [&](const char* label, int n, auto action) {
                auto start = std::chrono::steady_clock::now();
                for (int i = 0; i < n; i++) {
                    action(i);
                    paint();
                }
                printf(
                    "%s: %.3f ms/frame\n", label,
                    std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
                            .count() /
                        n);
            };
            time("Host repaint", 60, [](int) {});
            time("Playback", 60, [&](int) { tick(); });
            SendMessage(w, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(980, 30));
            time("Follow", 30, [&](int) { tick(); });
            resources();
        }
        assert(view->lpVtbl->removed(view) == ok);
        assert(!view->lpVtbl->release(view));
        assert(!GetWindow(parent, GW_CHILD));
    };
    cycle(true);
    for (int i = 0; i < 5; i++) {
        cycle(false);
    }
    auto before = resources();
    for (int i = 0; i < 50; i++) {
        cycle(false);
    }
    auto after = resources();
    assert(after[0] <= before[0] && after[1] <= before[1]);
    SelectObject(dc, old);
    DeleteObject(bitmap);
    DeleteDC(dc);
    DestroyWindow(parent);
}

struct TestHost {
    Steinberg_Vst_IComponent* component;
    Steinberg_Vst_IAudioProcessor* processor;
    Steinberg_Vst_IEditController* controller;
    static constexpr int block = 240;
    float left[block], right[block];
    float* bus[2] = {left, right};
    Steinberg_Vst_AudioBusBuffers output{};

    Steinberg_Vst_IEventList list{&events};
    Steinberg_Vst_ProcessData data{};

    TestHost(Steinberg_Vst_IComponent* instrument, Steinberg_Vst_IAudioProcessor* audio,
             Steinberg_Vst_IEditController* controls)
        : component(instrument), processor(audio), controller(controls) {
        output.numChannels = 2;
        output.Steinberg_Vst_AudioBusBuffers_channelBuffers32 = bus;
        data.numSamples = block;
        data.numOutputs = 1;
        data.outputs = &output;
        data.inputEvents = &list;
    }

    void set(uint32_t id, double value) {
        assert(controller->lpVtbl->setParamNormalized(controller, id, value) == ok);
    }

    void run() {
        assert(processor->lpVtbl->process(processor, &data) == ok);
        eventCount = 0;
    }

    void setup(double rate) {
        Steinberg_Vst_ProcessSetup config{0, 0, block, rate};
        assert(processor->lpVtbl->setupProcessing(processor, &config) == ok);
        assert(component->lpVtbl->setActive(component, 1) == ok);
        assert(processor->lpVtbl->setProcessing(processor, 1) == ok);
    }

    void stop() {
        assert(processor->lpVtbl->setProcessing(processor, 0) == ok);
        assert(component->lpVtbl->setActive(component, 0) == ok);
    }

    void checkEditor() {
        auto view = controller->lpVtbl->createView(controller, "editor");
        assert(view);
        HWND parent = CreateWindowW(L"STATIC", L"Controls", WS_POPUP, 0, 0, 1060, 696, nullptr, nullptr,
                                    nullptr, nullptr);
        assert(parent);
        assert(view->lpVtbl->attached(view, parent, "HWND") == ok);
        HWND panel = GetWindow(parent, GW_CHILD);
        assert(panel);

        auto click = [&](int x, int y) {
            SendMessage(panel, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
            SendMessage(panel, WM_LBUTTONUP, 0, MAKELPARAM(x, y));
        };
        auto value = [&](int id) {
            return controller->lpVtbl->getParamNormalized(controller, id);
        };

        click(780, 32);
        assert(value(Playing) == 1);
        click(780, 32);
        assert(value(Playing) == 0);

        click(530, 534);
        assert(value(Growth) == .5);
        SendMessage(panel, WM_RBUTTONDOWN, 0, MAKELPARAM(530, 534));
        assert(value(Growth) == 0);

        // The bottom dot in the first chord is twelve semitones down.
        // Drag it up a whole tone and make sure reset puts it back.
        int bass = node(1, 0);
        assert(pitch(float(value(bass))) == -12);
        SendMessage(panel, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(167, 382));
        SendMessage(panel, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(167, 372));
        SendMessage(panel, WM_LBUTTONUP, 0, MAKELPARAM(167, 372));
        assert(pitch(float(value(bass))) == -10);
        SendMessage(panel, WM_RBUTTONDOWN, 0, MAKELPARAM(167, 372));
        assert(pitch(float(value(bass))) == -12);

        // The last chord is well beyond the original eight columns.
        auto select = [&](int scene) {
            auto values = preset(scene);
            for (int i = 0; i < Count; ++i) {
                set(i, values[i]);
            }
        };
        select(JoyToTheWorld);
        HDC dc = GetDC(panel);
        SendMessage(panel, WM_PRINTCLIENT, WPARAM(dc), PRF_CLIENT);
        ReleaseDC(panel, dc);
        auto song = songFor(JoyToTheWorld);
        int x = int(std::round(46 + 968 * song->center(song->count)));
        int last = node(song->count, branches - 1);
        assert(pitch(float(value(last))) == 12);
        SendMessage(panel, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, 260));
        SendMessage(panel, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(x, 250));
        SendMessage(panel, WM_LBUTTONUP, 0, MAKELPARAM(x, 250));
        assert(pitch(float(value(last))) == 14);

        Stream stream{&streamTable};
        assert(component->lpVtbl->getState(component, &stream) == ok);
        select(CathedralBloom);
        assert(component->lpVtbl->setState(component, &stream) == ok);
        assert(pitch(float(value(last))) == 14);
        SendMessage(panel, WM_RBUTTONDOWN, 0, MAKELPARAM(x, 250));
        assert(pitch(float(value(last))) == 12);
        select(CathedralBloom);
        state.pop_back();
        assert(component->lpVtbl->setState(component, &stream) != ok);
        assert(value(Patch) == 0);
        puts("PASS: edit, reload and reset chord 57, reject truncated state");
        assert(view->lpVtbl->removed(view) == ok);
        view->lpVtbl->release(view);
        DestroyWindow(parent);
        puts("PASS: editor mode, Growth, pitch drag and reset");
    }

    void checkRecall() {
        Stream stream{&streamTable};
        assert(component->lpVtbl->getState(component, &stream) == ok);
        assert(state.size() == 456);
        set(Length, 0);
        set(node(2, 1), 1);
        assert(component->lpVtbl->setState(component, &stream) == ok);
        assert(controller->lpVtbl->getParamNormalized(controller, Length) == .75);
        assert(controller->lpVtbl->getParamNormalized(controller, node(2, 1)) == preset(0)[node(2, 1)]);
        set(Bend, .95);
        set(Pedal, 1);
        assert(component->lpVtbl->getState(component, &stream) == ok);
        assert(component->lpVtbl->setState(component, &stream) == ok);
        assert(controller->lpVtbl->getParamNormalized(controller, Bend) == .5);
        assert(controller->lpVtbl->getParamNormalized(controller, Pedal) == 0);
        state[0] = 0;
        assert(component->lpVtbl->setState(component, &stream) != ok);
        Steinberg_Vst_ParameterInfo param{};
        assert(controller->lpVtbl->getParameterInfo(controller, Instrument, &param) == ok &&
               param.stepCount == instruments - 1);
        const wchar_t* legacy[] = {L"Atlas Strings", L"Golden Brass", L"Vesper Choir",
                                   L"Prism Glass",   L"Silk Pluck",   L"Velvet Reed"};
        for (int i = 0; i < instruments; i++) {
            double value = i / double(instruments - 1);
            set(Instrument, value);
            assert(component->lpVtbl->getState(component, &stream) == ok);
            set(Instrument, i ? 0 : 1);
            assert(component->lpVtbl->setState(component, &stream) == ok);
            auto recalled = controller->lpVtbl->getParamNormalized(controller, Instrument);
            assert(fabs(recalled - value) < 1e-6);
            char16_t label[128]{};
            assert(controller->lpVtbl->getParamStringByValue(controller, Instrument, recalled, label) ==
                   ok);
            assert(!memcmp(label, sounds[i], (wcslen(sounds[i]) + 1) * 2));
            if (i % 5 == 0) {
                assert(!wcscmp(sounds[i], legacy[i / 5]));
            }
        }
        set(Instrument, 0);
        puts("PASS: all instrument names, original selections and state recall");
    }

    void checkOldSong() {
        // Joy to the World in version 0.3 had eight backing columns.
        // Move the last bass dot up a tone in the old project.
        auto values = preset(JoyToTheWorld);
        int roots[] = {0, 0, 5, 0, 0, 0, -5, 0};
        for (int stage = 1; stage <= stages; ++stage) {
            int root = roots[stage - 1];
            int parts[] = {root - 12, root - 5, root, root + 4};
            for (int branch = 0; branch < branches; ++branch) {
                values[node(stage, branch)] = normPitch(parts[branch / 3]);
            }
        }
        values[node(8, 0)] = normPitch(-10);
        state.resize(456);
        uint32_t tag = 0x314D484F;
        memcpy(state.data(), &tag, sizeof tag);
        memcpy(state.data() + sizeof tag, values.data(), TreeCount * sizeof(float));
        readOffset = 0;
        Stream stream{&streamTable};
        assert(component->lpVtbl->setState(component, &stream) == ok);
        auto expected = preset(JoyToTheWorld);
        auto song = songFor(JoyToTheWorld);
        for (int stage = 1; stage <= song->count; ++stage) {
            for (int branch = 0; branch < branches; ++branch) {
                int id = node(stage, branch);
                int offset = branch == 0 && song->center(stage) >= .875f ? 2 : 0;
                auto value = controller->lpVtbl->getParamNormalized(controller, id);
                assert(pitch(float(value)) == pitch(expected[id]) + offset);
            }
        }
        puts("PASS: migrated version 0.3 backing edits to the matching chords");
    }

    void renderDefault() {
        std::vector<short> pcm;
        setup(48000);
        note(50, true, 100);
        double sum = 0, peak = 0, stereoDifference = 0, tail = 0;
        for (int i = 0; i < 4200; i++) {
            if (i == 3300) {
                note(50, false);
            }
            if (i == 1850) {
                screen(controller);
            }
            run();
            for (int j = 0; j < block; j++) {
                if (i == 0 && j < 100) {
                    assert(left[j] == 0 && right[j] == 0);
                }
                stereoDifference += fabs(left[j] - right[j]);
                for (float x : {left[j], right[j]}) {
                    assert(std::isfinite(x) && fabs(x) < 1);
                    sum += x * x;
                    peak = std::max<double>(peak, fabs(x));
                    pcm.push_back(short(x * 32767));
                    if (i > 4100) {
                        tail += fabs(x);
                    }
                }
            }
        }
        printf("21s render: peak %.3f RMS %.3f stereo delta %.4f final tail %.6f\n", peak,
               sqrt(sum / pcm.size()), stereoDifference / pcm.size(), tail / 48000);
        assert(peak > .1 && stereoDifference > 10 && tail / 48000 < .002);
        saveWav(pcm);
        stop();
    }

    void testEachInstrument() {
        double last = -1;
        for (int sound = 0; sound < instruments; sound++) {
            setup(44100);
            set(Instrument, sound / double(instruments - 1));
            set(Blend, 1);
            set(Clock, 1);
            note(48, true);
            double energy = 0;
            for (int i = 0; i < 200; i++) {
                if (i == 70) {
                    note(55, true);
                }
                if (i == 110) {
                    note(55, false);
                }
                set(Growth, i / 200.);
                run();
                for (auto x : left) {
                    energy += x * x;
                }
            }
            assert(energy > 1 && fabs(energy - last) > .001);
            printf("instrument %d energy %.4f\n", sound, energy);
            last = energy;
            stop();
        }
    }

    void renderExamples() {
        std::vector<short> pcm;
        auto defaults = preset(0);
        for (int i = 0; i < Count; i++) {
            set(i, defaults[i]);
        }
        set(Attack, .12);
        set(Release, .14);
        set(Space, .17);
        set(Blend, 1);
        set(Clock, 1);
        for (int sound = 0; sound < instruments; sound++) {
            if (!isOriginalSound(sound)) {
                set(Instrument, sound / double(instruments - 1));
                setup(48000);
                note(55, true);
                double power = 0;
                for (int i = 0; i < 400; i++) {
                    if (i == 310) {
                        note(55, false);
                    }
                    run();
                    for (int j = 0; j < block; j++) {
                        for (float x : {left[j], right[j]}) {
                            assert(std::isfinite(x) && fabs(x) < 1);
                            power += x * x;
                            pcm.push_back(short(x * 32767));
                        }
                    }
                }
                assert(power > 1);
                stop();
            }
        }
        saveWav(pcm, "dist/OpenHarmonic-New-Instruments.wav");
    }

    void switchWhilePlaying() {
        setup(48000);
        note(48, true);
        for (int i = 0; i < instruments * 10; i++) {
            set(Instrument, (i / 10) / double(instruments - 1));
            run();
            for (int j = 0; j < block; j++) {
                assert(std::isfinite(left[j]) && std::isfinite(right[j]));
            }
        }
        stop();
        puts("PASS: held-note instrument changes and individual sound checks");
    }

    void testPolyphony() {
        setup(96000);
        set(Playing, 1);
        for (int i = 0; i < 12; i++) {
            note(30 + 5 * i, true);
        }
        auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < 400; i++) {
            run();
            for (auto x : left) {
                assert(std::isfinite(x) && fabs(x) < 1);
            }
        }
        printf("96 kHz, 8 simultaneous trees: %.3f s CPU wall time for 1 s audio\n",
               std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());
        stop();
    }

    void renderSongs() {
        std::vector<short> pcm;
        Stream stream{&streamTable};
        int count = 0;
        for (int scene = 0; scene < scenes; ++scene) {
            if (scene == Gladiators || scene == Lacrimosa) {
                saveWav(pcm, scene == Gladiators ? "dist/OpenHarmonic-Songs.wav"
                                                 : "dist/OpenHarmonic-Meme.wav");
                pcm.clear();
            }
            auto values = preset(scene);
            assert(indexOf(Patch, values[Patch]) == scene);
            if (scene <= SlowAurora) {
                assert(values[Patch] == scene / 12.f);
            }
            for (int i = 0; i < Count; ++i) {
                set(i, values[i]);
            }
            assert(component->lpVtbl->getState(component, &stream) == ok);
            assert(state.size() == (isSong(scene) ? 2808 : 456));
            set(Patch, 0);
            // Erase the dots so a failed restore cannot pass by coincidence.
            for (int id = Nodes; id < Count; ++id) {
                set(id, 0);
            }
            assert(component->lpVtbl->setState(component, &stream) == ok);
            auto recalled = controller->lpVtbl->getParamNormalized(controller, Patch);
            char16_t label[128]{};
            assert(controller->lpVtbl->getParamStringByValue(controller, Patch, recalled, label) == ok);
            assert(!memcmp(label, titles[scene], (wcslen(titles[scene]) + 1) * 2));
            assert(recalled == values[Patch]);
            auto song = songFor(scene);
            if (!song) {
                assert(recalled == (scene / 3) * .25);
                continue;
            }
            ++count;
            assert(duration(values[Length]) == song->beats);
            assert(song->stageAt(0) == 1 && song->stageAt(1) == song->count);
            for (int i = 1; i <= song->count; ++i) {
                assert(song->stageAt(song->center(i)) == i);
                auto chord = song->chords[i - 1];
                int mask = 0;
                int previous = -25;
                for (int branch = 0; branch < branches; ++branch) {
                    int id = node(i, branch);
                    int key = pitch(float(controller->lpVtbl->getParamNormalized(controller, id)));
                    assert(key == pitch(values[id]) && key <= chord.top);
                    if (song->voicing == Voicing::Spread) {
                        assert(key > previous);
                        previous = key;
                    }
                    mask |= 1 << ((key - chord.harmony.root + 36) % 12);
                }
                int third = chord.harmony.minor ? 3 : 4;
                assert(mask == (1 | (1 << third) | (1 << 7)));
                assert(pitch(values[node(i, branches - 1)]) == chord.top);
            }

            setup(48000);
            note(48, true);
            int held = song->beats * 100;
            double energy = 0;
            for (int i = 0; i < held + 200; ++i) {
                if (i == held) {
                    note(48, false);
                }
                run();
                if (scene == JoyToTheWorld && i == 460) {
                    screen(controller, L"build/song.png");
                } else if (scene == MountainKing && i == 550) {
                    screen(controller, L"build/aura.png");
                } else if (scene == FinalForm && i == 440) {
                    screen(controller, L"build/final-form.png");
                } else if (scene == Ascended && i == 760) {
                    screen(controller, L"build/ascended.png");
                } else if (scene == DomainExpansion && i == 330) {
                    screen(controller, L"build/domain.png");
                } else if (scene == Bumblebee && i == 350) {
                    screen(controller, L"build/meme.png");
                }
                for (int j = 0; j < block; ++j) {
                    for (float x : {left[j], right[j]}) {
                        assert(std::isfinite(x) && fabs(x) < 1);
                        energy += x * x;
                        pcm.push_back(short(x * 32767));
                    }
                }
            }
            assert(energy > 10);
            stop();
        }
        assert(count == 30);
        saveWav(pcm, "dist/OpenHarmonic-Aura.wav");
        puts("PASS: 13 legacy slots, 30 chord songs, voicings, timing and scene recall");
    }

    void benchmarkWindow(int scene) {
        auto defaults = preset(scene);
        for (int i = 0; i < Count; i++) {
            set(i, defaults[i]);
        }
        setup(48000);
        note(48, true);
        for (int i = 0; i < 1500; i++) {
            run();
        }
        benchmark(controller, [&] {
            for (int i = 0; i < 6; i++) {
                run();
            }
        });
        stop();
    }
};

int main(int argc, char** argv) {
    testTree();
    testPlaying();
    testSongClock();
    testOnlyDotsPlay();
    testSpreadChords();
    testVoices();

    auto dll = LoadLibraryA(argc > 1 ? argv[1] : "dist\\OpenHarmonic.vst3");
    assert(dll);

    using DllFunction = bool (*)();
    auto init = reinterpret_cast<DllFunction>(GetProcAddress(dll, "InitDll"));
    auto shutdown = reinterpret_cast<DllFunction>(GetProcAddress(dll, "ExitDll"));
    assert(init && shutdown && init());
    using FactoryFunction = Steinberg_IPluginFactory2* (*)();
    auto getFactory = reinterpret_cast<FactoryFunction>(GetProcAddress(dll, "GetPluginFactory"));
    assert(getFactory);
    auto factory = getFactory();

    Steinberg_PClassInfo2 info{};
    assert(factory->lpVtbl->getClassInfo2(factory, 0, &info) == ok);
    printf("%s %s %s\n", info.name, info.version, info.subCategories);
    Steinberg_Vst_IComponent* component = nullptr;
    assert(factory->lpVtbl->createInstance(factory, info.cid, Steinberg_Vst_IComponent_iid,
                                           (void**)&component) == ok);
    component->lpVtbl->initialize(component, nullptr);
    Steinberg_Vst_IEditController* controller = nullptr;
    Steinberg_Vst_IAudioProcessor* processor = nullptr;
    Steinberg_Vst_IMidiMapping* midi = nullptr;
    auto query = [&](const ID iid, void* ptr) {
        assert(component->lpVtbl->queryInterface(component, iid, (void**)ptr) == ok);
    };
    query(Steinberg_Vst_IAudioProcessor_iid, &processor);
    query(Steinberg_Vst_IEditController_iid, &controller);
    query(Steinberg_Vst_IMidiMapping_iid, &midi);

    assert(same(info.cid, classId));
    assert(controller->lpVtbl->getParameterCount(controller) == Count);

    uint32_t id;
    assert(midi->lpVtbl->getMidiControllerAssignment(midi, 0, 0, 1, &id) == ok && id == Growth);
    assert(midi->lpVtbl->getMidiControllerAssignment(midi, 0, 0, 129, &id) == ok && id == Bend);
    assert(midi->lpVtbl->getMidiControllerAssignment(midi, 0, 0, 64, &id) == ok && id == Pedal);

    TestHost host(component, processor, controller);
    host.checkRecall();
    host.checkEditor();
    host.renderDefault();
    host.testEachInstrument();
    host.renderExamples();
    host.switchWhilePlaying();
    host.testPolyphony();
    host.checkOldSong();
    host.renderSongs();
    if (argc > 1) {
        host.benchmarkWindow(CathedralBloom);
        host.benchmarkWindow(JoyToTheWorld);
    }

    midi->lpVtbl->release(midi);
    controller->lpVtbl->release(controller);
    processor->lpVtbl->release(processor);
    component->lpVtbl->terminate(component);
    component->lpVtbl->release(component);
    factory->lpVtbl->release(factory);
    assert(shutdown());
    FreeLibrary(dll);
    puts("PASS");
}
