#pragma once

#include <windows.h>
#include "vst3_c_api.h"
#include "audio/synth.h"
#include "presets/scenes.h"

namespace oh {

using Result = Steinberg_tresult;
using ID = Steinberg_TUID;
using Stream = Steinberg_IBStream;
using Handler = Steinberg_Vst_IComponentHandler;
using View = Steinberg_IPlugView;
using RectI = Steinberg_ViewRect;
using Arr = Steinberg_Vst_SpeakerArrangement;
using Byte = Steinberg_TBool;
constexpr Result ok = 0, no = 1, unknown = Steinberg_kNoInterface;

inline bool same(const char* a, const char* b) {
    return !memcmp(a, b, 16);
}

inline const ID classId = SMTG_INLINE_UID(0x7E6FCC1A, 0xF2C143D2, 0x86AE4E42, 0x5A9D41D3);
extern HINSTANCE instance;

struct Plugin;

template <class Interface> struct Port {
    Interface api;
    Plugin* owner;
};

struct Plugin {
    std::atomic<uint32_t> refs{1};
    Port<Steinberg_Vst_IComponent> component;
    Port<Steinberg_Vst_IAudioProcessor> processor;
    Port<Steinberg_Vst_IEditController> controller;
    Port<Steinberg_Vst_IMidiMapping> midi;
    Handler* host = nullptr;
    Params params{};
    Display display;
    Synth engine;
    float rate = 48000;
    Plugin();
    void process(const Steinberg_Vst_ProcessData& block);

    void setHost(Handler* handler) {
        if (handler) {
            handler->lpVtbl->addRef(handler);
        }
        if (host) {
            host->lpVtbl->release(host);
        }
        host = handler;
    }

    ~Plugin() {
        setHost(nullptr);
    }

    void drop() {
        if (!--refs) {
            delete this;
        }
    }

    Values snapshot() const {
        Values values;
        for (int i = 0; i < Count; i++) {
            values[i] = params[i].load(std::memory_order_relaxed);
        }
        return values;
    }

    Result set(uint32_t id, double value) {
        if (id >= Count || !std::isfinite(value)) {
            return no;
        }
        float normalized = float(std::clamp(value, 0., 1.));
        int steps = step(id);
        if (id == Patch) {
            normalized = sceneValue(indexOf(Patch, normalized));
        } else if (steps) {
            normalized = indexOf(id, normalized) / float(steps);
        }
        params[id] = normalized;
        return ok;
    }

    void begin(int id) {
        if (host) {
            host->lpVtbl->beginEdit(host, id);
        }
    }

    void edit(int id, float value) {
        set(id, value);
        if (host) {
            host->lpVtbl->performEdit(host, id, params[id]);
        }
    }

    void end(int id) {
        if (host) {
            host->lpVtbl->endEdit(host, id);
        }
    }

    void change(int id, float value) {
        begin(id);
        edit(id, value);
        end(id);
    }
};

View* makeView(Plugin*);

} // namespace oh
