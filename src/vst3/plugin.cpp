#include "plugin.h"
#include "state.h"
#include <new>

namespace oh {

HINSTANCE instance;
using Data = Steinberg_Vst_ProcessData;
using Info = Steinberg_Vst_ParameterInfo;
using Bus = Steinberg_Vst_BusInfo;
using Routing = Steinberg_Vst_RoutingInfo;
using Setup = Steinberg_Vst_ProcessSetup;
using Context = Steinberg_FUnknown;

// Each interface has its own vtable pointer followed by its owner.
static Plugin* self(void* port) {
    Plugin* plugin;
    memcpy(&plugin, static_cast<char*>(port) + sizeof(void*), sizeof plugin);
    return plugin;
}

static Result query(void* port, const ID iid, void** object) {
    auto plugin = self(port);
    *object = nullptr;
    if (same(iid, Steinberg_FUnknown_iid) || same(iid, Steinberg_IPluginBase_iid) ||
        same(iid, Steinberg_Vst_IComponent_iid)) {
        *object = &plugin->component;
    } else if (same(iid, Steinberg_Vst_IAudioProcessor_iid)) {
        *object = &plugin->processor;
    } else if (same(iid, Steinberg_Vst_IEditController_iid)) {
        *object = &plugin->controller;
    } else if (same(iid, Steinberg_Vst_IMidiMapping_iid)) {
        *object = &plugin->midi;
    }
    if (!*object) {
        return unknown;
    }
    ++plugin->refs;
    return ok;
}

static uint32_t retain(void* port) {
    return ++self(port)->refs;
}

static uint32_t drop(void* port) {
    auto plugin = self(port);
    uint32_t left = --plugin->refs;
    if (!left) {
        delete plugin;
    }
    return left;
}

static Result init(void*, Context*) {
    return ok;
}

static Result terminatePlugin(void* port) {
    self(port)->setHost(nullptr);
    return ok;
}

static Result save(void* port, Stream* stream) {
    if (!stream) {
        return no;
    }
    State state;
    state.values = self(port)->snapshot();
    // A project should never reopen with a foot on the pedal.
    state.values[Pedal] = 0;
    state.values[Bend] = .5f;
    int bytes = 0;
    int size = treeBytes;
    if (isSong(indexOf(Patch, state.values[Patch]))) {
        state.tag = songTag;
        size = sizeof state;
    }
    Result result = stream->lpVtbl->write(stream, &state, size, &bytes);
    if (result != ok || bytes != size) {
        return no;
    }
    return ok;
}

static Result load(void* port, Stream* stream) {
    if (!stream) {
        return no;
    }
    State state;
    int bytes = 0;
    auto read = [&](void* dst, int size) {
        return stream->lpVtbl->read(stream, dst, size, &bytes) == ok && bytes == size;
    };
    if (!read(&state, treeBytes)) {
        return no;
    }
    if (state.tag == songTag) {
        if (!read(state.values.data() + TreeCount, sizeof state - treeBytes)) {
            return no;
        }
    } else if (state.tag != treeTag) {
        return no;
    }
    for (float value : state.values) {
        if (!std::isfinite(value) || value < 0 || value > 1) {
            return no;
        }
    }
    int scene = indexOf(Patch, state.values[Patch]);
    if (state.tag == treeTag && scene <= SlowAurora) {
        if (auto song = songFor(scene)) {
            migrateSong(state.values, scene, *song);
        }
    }
    for (int i = 0; i < Count; i++) {
        self(port)->set(i, state.values[i]);
    }
    return ok;
}

static int buses(void*, int type, int direction) {
    return (type == 0 && direction == 1) || (type == 1 && direction == 0);
}

static void string128(char16_t* dst, const wchar_t* src) {
    static_assert(sizeof(wchar_t) == sizeof(char16_t));
    const size_t length = std::min<size_t>(127, wcslen(src));
    memcpy(dst, src, length * sizeof(char16_t));
    dst[length] = 0;
}

static Steinberg_Vst_IComponentVtbl componentTable{
    query,
    retain,
    drop,
    init,
    terminatePlugin,
    [](void*, ID) { return no; },
    [](void*, int) { return ok; },
    buses,
    [](void*, int type, int direction, int i, Bus* b) {
        if (i || !buses(nullptr, type, direction)) {
            return no;
        }
        *b = {};
        b->mediaType = type;
        b->direction = direction;
        b->channelCount = type ? 16 : 2;
        b->flags = 1;
        string128(b->name, type ? L"MIDI In" : L"Stereo Out");
        return ok;
    },
    [](void*, Routing*, Routing*) { return no; },
    [](void*, int t, int d, int i, Byte) { return !i && buses(nullptr, t, d) ? ok : no; },
    [](void* port, Byte active) {
        auto plugin = self(port);
        if (active) {
            plugin->engine.reset(plugin->rate);
        }
        plugin->display.clearMeters();
        return ok;
    },
    load,
    save,
};

static Result process(void* port, Data* block) {
    self(port)->process(*block);
    return ok;
}

static Steinberg_Vst_IAudioProcessorVtbl audioTable{
    query,
    retain,
    drop,
    [](void*, Arr*, int inputCount, Arr* output, int outputCount) {
        bool stereo = output && outputCount == 1 && *output == Steinberg_Vst_SpeakerArr_kStereo;
        return inputCount == 0 && stereo ? ok : no;
    },
    [](void*, int direction, int i, Arr* a) {
        if (direction != 1 || i) {
            return no;
        }
        *a = Steinberg_Vst_SpeakerArr_kStereo;
        return ok;
    },
    [](void*, int size) { return size == 0 ? ok : no; },
    [](void*) { return 0u; },
    [](void* port, Setup* setup) {
        if (setup->symbolicSampleSize || !(setup->sampleRate >= 8000 && setup->sampleRate <= 768000)) {
            return no;
        }
        self(port)->rate = float(setup->sampleRate);
        return ok;
    },
    [](void* port, Byte on) {
        if (!on) {
            auto plugin = self(port);
            plugin->engine.silence();
            plugin->display.clearMeters();
        }
        return ok;
    },
    process,
    [](void* port) { return uint32_t(self(port)->rate * 18); },
};

static Result parameterInfo(void*, int i, Info* info) {
    if (i < 0 || i >= Count) {
        return no;
    }
    static const auto defaults = preset(CathedralBloom);
    *info = {};
    info->id = i;
    info->stepCount = step(i);
    info->defaultNormalizedValue = defaults[i];
    info->flags = i == Patch ? 0 : 1;
    wchar_t name[64];
    if (i >= Nodes) {
        swprintf_s(name, L"Stage %d Voice %02d", (i - Nodes) / branches + 1,
                   (i - Nodes) % branches + 1);
    } else {
        wcscpy_s(name, labels[i]);
    }
    string128(info->title, name);
    string128(info->shortTitle, name);
    return ok;
}

static double toPlainValue(void*, uint32_t id, double value) {
    if (id >= Nodes) {
        return value * 60 - 24;
    }
    int steps = step(id);
    if (steps) {
        return value * steps;
    }
    return value;
}

static double toNormalizedValue(void*, uint32_t id, double value) {
    if (id >= Nodes) {
        return (value + 24) / 60;
    }
    int steps = step(id);
    if (steps) {
        return value / steps;
    }
    return value;
}

static Steinberg_Vst_IEditControllerVtbl editTable{
    query,
    retain,
    drop,
    init,
    terminatePlugin,
    [](void*, Stream*) { return ok; },
    [](void*, Stream*) { return no; },
    [](void*, Stream*) { return no; },
    [](void*) { return int(Count); },
    parameterInfo,
    [](void*, uint32_t id, double value, char16_t* s) {
        if (id >= Count || !std::isfinite(value)) {
            return no;
        }
        wchar_t text[128];
        format(id, float(std::clamp(value, 0., 1.)), text);
        string128(s, text);
        return ok;
    },
    [](void*, uint32_t, char16_t*, double*) { return no; },
    toPlainValue,
    toNormalizedValue,
    [](void* port, uint32_t id) { return id < Count ? double(self(port)->params[id].load()) : 0.; },
    [](void* port, uint32_t id, double value) { return self(port)->set(id, value); },
    [](void* port, Handler* h) {
        self(port)->setHost(h);
        return ok;
    },
    [](void* port, const char* name) {
        return name && !strcmp(name, "editor") ? makeView(self(port)) : nullptr;
    },
};

static Result mapController(void*, int bus, short, short controller, uint32_t* id) {
    if (bus != 0) {
        return no;
    }
    switch (controller) {
        case Steinberg_Vst_ControllerNumbers_kCtrlModWheel:
            *id = Growth;
            break;
        case Steinberg_Vst_ControllerNumbers_kPitchBend:
            *id = Bend;
            break;
        case Steinberg_Vst_ControllerNumbers_kCtrlSustainOnOff:
            *id = Pedal;
            break;
        default:
            return no;
    }
    return ok;
}

static Steinberg_Vst_IMidiMappingVtbl midiTable{query, retain, drop, mapController};

Plugin::Plugin()
    : component{{&componentTable}, this}, processor{{&audioTable}, this},
      controller{{&editTable}, this}, midi{{&midiTable}, this} {
    auto resource = FindResourceW(instance, MAKEINTRESOURCEW(101), RT_RCDATA);
    if (resource && SizeofResource(instance, resource) == sizeof(Bank)) {
        engine.bank = static_cast<const Bank*>(LockResource(LoadResource(instance, resource)));
    }
    auto defaults = preset(CathedralBloom);
    for (int i = 0; i < Count; i++) {
        params[i] = defaults[i];
    }
}

static std::atomic<uint32_t> factoryRefs{1};
static Steinberg_IPluginFactory2Vtbl factoryTable{
    [](void* f, const ID iid, void** object) {
        *object = nullptr;
        if (!same(iid, Steinberg_FUnknown_iid) && !same(iid, Steinberg_IPluginFactory_iid) &&
            !same(iid, Steinberg_IPluginFactory2_iid)) {
            return unknown;
        }
        *object = f;
        ++factoryRefs;
        return ok;
    },
    [](void*) { return ++factoryRefs; },
    [](void*) { return --factoryRefs; },
    [](void*, Steinberg_PFactoryInfo* info) {
        *info = {};
        strcpy_s(info->vendor, "OpenHarmonicZ");
        return ok;
    },
    [](void*) { return 1; },
    [](void*, int i, Steinberg_PClassInfo* c) {
        if (i) {
            return no;
        }
        *c = {};
        memcpy(c->cid, classId, 16);
        c->cardinality = INT_MAX;
        strcpy_s(c->category, "Audio Module Class");
        strcpy_s(c->name, "OpenHarmonic");
        return ok;
    },
    [](void*, const char* cid, const char* iid, void** object) {
        *object = nullptr;
        if (!same(cid, classId)) {
            return unknown;
        }
        auto plugin = new (std::nothrow) Plugin;
        if (!plugin) {
            return no;
        }
        auto result = query(&plugin->component, iid, object);
        plugin->drop();
        return result;
    },
    [](void*, int i, Steinberg_PClassInfo2* c) {
        if (i) {
            return no;
        }
        *c = {};
        memcpy(c->cid, classId, 16);
        c->cardinality = INT_MAX;
        strcpy_s(c->category, "Audio Module Class");
        strcpy_s(c->name, "OpenHarmonic");
        strcpy_s(c->vendor, "OpenHarmonicZ");
        strcpy_s(c->subCategories, "Instrument|Synth");
        strcpy_s(c->version, "0.5.0");
        strcpy_s(c->sdkVersion, "VST 3.8.0");
        return ok;
    },
};
static Steinberg_IPluginFactory2 factory{&factoryTable};

} // namespace oh

BOOL WINAPI DllMain(HINSTANCE h, DWORD event, LPVOID) {
    if (event == DLL_PROCESS_ATTACH) {
        oh::instance = h;
    }
    return TRUE;
}

extern "C" __declspec(dllexport) bool InitDll() {
    return true;
}

extern "C" __declspec(dllexport) bool ExitDll() {
    return true;
}

extern "C" __declspec(dllexport) Steinberg_IPluginFactory2* GetPluginFactory() {
    ++oh::factoryRefs;
    return &oh::factory;
}
