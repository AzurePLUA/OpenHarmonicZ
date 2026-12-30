#pragma once

#include "vst3/plugin.h"
#include "drawing.h"
#include <memory>

namespace oh {

inline constexpr const wchar_t* notes[] = {L"C",  L"C#", L"D",  L"Eb", L"E",  L"F",
                                           L"F#", L"G",  L"Ab", L"A",  L"Bb", L"B"};

inline float pitchY(float semitones) {
    return 321 - 5.05f * semitones;
}

inline int pitchClass(int n) {
    return (n % 12 + 12) % 12;
}

// Painting and hit testing must agree on which knob is which.
constexpr Param knobs[] = {Growth, Length, Slide,   Radiance, Drift, Width,
                           Space,  Attack, Release, Level,    Blend};
constexpr int knobCount = int(std::size(knobs));

struct EditorState {
    Values values;
    int root, active, meter, tempoTenths, hoverId, dragId;
    float position;
    bool preview, follow;

    bool operator==(const EditorState& other) const {
        return position == other.position && root == other.root && active == other.active &&
               meter == other.meter && tempoTenths == other.tempoTenths && hoverId == other.hoverId &&
               dragId == other.dragId && preview == other.preview && follow == other.follow &&
               values == other.values;
    }
};

struct Editor {
    View api;
    std::atomic<uint32_t> refs{1};
    Plugin* plugin;
    HWND window = nullptr;
    ULONG_PTR token = 0;
    bool follow = false;
    int dragId = -1, startY = 0, hoverId = -1;
    float initialValue = 0;
    std::array<float, maxChords + 1> columns{};
    int columnCount = 0;
    float treeLeft = 46, treeWidth = 968;
    void layout(const Song* song, float position);
    std::unique_ptr<Frame> frame;
    EditorState shown{};
    bool valid = false, dirty = false;

    std::array<bool, Count> draggedParams{};
    bool scrub = false;
    ULONGLONG lastDraw = 0;

    explicit Editor(Plugin* owner);
    ~Editor();
    void detach();
    EditorState scene() const;
    void refresh();
    void paint(HDC dc, const RECT& rect, bool print = false);
    void render(const EditorState& state);

    int columnAt(int x, float radius) const;
    int hit(int x, int y) const;
    void beginDrag(int x, int y, bool reset);
    void movePointer(int x, int y);
    int showMenu(HMENU popup);
    void chooseChord(int stage);
    void menu(int id);
    void finish();
    void mouse(UINT msg, int x, int y);
};

} // namespace oh
