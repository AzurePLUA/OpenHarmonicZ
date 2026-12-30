#include "plugin.h"
#include <xmmintrin.h>

namespace oh {

// Automation supplies a target for this block. Synth smooths the knobs.
static void readAutomation(Plugin& plugin, const Steinberg_Vst_ProcessData& block) {
    if (auto changes = block.inputParameterChanges) {
        int count = changes->lpVtbl->getParameterCount(changes);
        for (int i = 0; i < count; i++) {
            auto queue = changes->lpVtbl->getParameterData(changes, i);
            if (!queue) {
                continue;
            }
            int last = queue->lpVtbl->getPointCount(queue) - 1, offset;
            double value;
            if (last >= 0 && queue->lpVtbl->getPoint(queue, last, &offset, &value) == ok) {
                plugin.set(queue->lpVtbl->getParameterId(queue), value);
            }
        }
    }
    if (auto context = block.processContext;
        context && (context->state & Steinberg_Vst_ProcessContext_StatesAndFlags_kTempoValid) &&
        context->tempo >= 1 && context->tempo <= 1000) {
        plugin.engine.tempo = float(context->tempo);
    }
}

void Plugin::process(const Steinberg_Vst_ProcessData& block) {
    readAutomation(*this, block);
    auto events = block.inputEvents;
    int eventCount = events ? events->lpVtbl->getEventCount(events) : 0;
    const auto controls = snapshot();
    float** output = nullptr;
    if (block.numOutputs && block.outputs && block.outputs->numChannels == 2 &&
        !block.symbolicSampleSize) {
        output = block.outputs->Steinberg_Vst_AudioBusBuffers_channelBuffers32;
        block.outputs->silenceFlags = 0;
    }
    // The reverb gets very quiet. Keep tiny floats cheap while we work,
    // then give the host back its own floating point settings.
    constexpr unsigned flushDenormals = 0x8040;
    auto hostFlags = _mm_getcsr();
    _mm_setcsr(hostFlags | flushDenormals);
    int offset = 0;
    auto renderUntil = [&](int end) {
        if (output && output[0] && output[1] && end > offset) {
            engine.render(output[0] + offset, output[1] + offset, end - offset, controls, display);
        }
        offset = end;
    };

    // Render up to the note before touching the voice pool. Otherwise a
    // note halfway through the block would start half a block early.
    for (int i = 0; i < eventCount; i++) {
        Steinberg_Vst_Event event{};
        if (events->lpVtbl->getEvent(events, i, &event) != ok) {
            continue;
        }
        renderUntil(std::clamp(event.sampleOffset, offset, block.numSamples));
        if (event.type == Steinberg_Vst_Event_EventTypes_kNoteOnEvent) {
            auto& note = event.Steinberg_Vst_Event_noteOn;
            engine.start(note.pitch, note.velocity, note.noteId, note.channel, controls[Playing] > .5f);
        }
        if (event.type == Steinberg_Vst_Event_EventTypes_kNoteOffEvent) {
            auto& note = event.Steinberg_Vst_Event_noteOff;
            engine.stop(note.pitch, note.noteId, note.channel);
        }
    }
    renderUntil(block.numSamples);
    _mm_setcsr(hostFlags);
}

} // namespace oh
