#include "editor.h"
#include <windowsx.h>
#include <string>

namespace oh {

static constexpr wchar_t windowClass[] = L"OpenHarmonicTreeV1";

Editor::~Editor() {
    detach();
    if (token) {
        GdiplusShutdown(token);
    }
    plugin->drop();
}

void Editor::detach() {
    if (window) {
        DestroyWindow(window);
    }
    frame.reset();
    UnregisterClass(windowClass, instance);
}

EditorState Editor::scene() const {
    auto& display = plugin->display;
    EditorState state;
    state.values = plugin->snapshot();
    state.root = display.root.load();
    state.active = display.active.load();
    state.meter = int(ceilf(display.peak.load() * 26));
    state.tempoTenths = int(roundf(display.tempo.load() * 10));
    state.hoverId = hoverId;
    state.dragId = dragId;
    state.position = display.position.load();
    state.preview = display.preview.load();
    state.follow = follow;
    return state;
}

void Editor::refresh() {
    if (dirty || !IsWindowVisible(window)) {
        return;
    }
    if (!valid || !(scene() == shown)) {
        dirty = true;
        InvalidateRect(window, nullptr, FALSE);
    }
}

void Editor::layout(const Song* song, float position) {
    columnCount = song ? song->count : stages;
    treeWidth = follow ? (song ? columnCount * 110.f : 1880.f) : 968.f;
    treeLeft = follow ? 380 - position * treeWidth : 46;
    columns[0] = treeLeft;
    for (int i = 1; i <= columnCount; ++i) {
        float time = song ? song->center(i) : i / float(stages);
        columns[i] = treeLeft + time * treeWidth;
    }
}

int Editor::columnAt(int x, float radius) const {
    int nearest = 0;
    for (int stage = 1; stage <= columnCount; ++stage) {
        float distance = std::abs(x - columns[stage]);
        if (distance < radius) {
            radius = distance;
            nearest = stage;
        }
    }
    return nearest;
}

int Editor::hit(int x, int y) const {
    if (y >= 575 && x >= 2 && x < 2 + knobCount * 96) {
        int i = (x - 2) / 96;
        return knobs[i];
    }
    if (y >= 524 && y <= 543) {
        return Growth;
    }
    if (!follow && y >= 153 && y <= 453) {
        if (int stage = columnAt(x, 10)) {
            float distance = 9;
            int best = -1;
            for (int branch = 0; branch < branches; branch++) {
                int id = node(stage, branch);
                float diff = std::abs(y - pitchY(float(pitch(plugin->params[id]))));
                if (diff < distance) {
                    distance = diff;
                    best = id;
                }
            }
            return best;
        }
    }
    return -1;
}

int Editor::showMenu(HMENU popup) {
    POINT pt;
    GetCursorPos(&pt);
    int selection =
        TrackPopupMenu(popup, TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, window, nullptr) - 1;
    DestroyMenu(popup);
    return selection;
}

void Editor::chooseChord(int stage) {
    HMENU popup = CreatePopupMenu();
    auto values = plugin->snapshot();
    int root = plugin->display.root.load();
    if (root < 0) {
        root = 48;
    }
    for (int i = 0; i < 24; i++) {
        std::wstring label =
            std::wstring(notes[pitchClass(root + i)]) + (i >= 12 ? L" minor" : L" major");
        AppendMenuW(popup, MF_STRING | (i == 12 ? MF_MENUBARBREAK : 0), i + 1, label.c_str());
    }

    int selection = showMenu(popup);
    if (selection < 0) {
        return;
    }
    auto song = songFor(indexOf(Patch, values[Patch]));
    bool spread = song && song->voicing == Voicing::Spread;
    Chord chord{selection % 12, selection >= 12};
    int top = pitch(values[node(stage, branches - 1)]);
    SongChord replacement{chord, spreadTop(chord, top), 1};
    for (int branch = 0; branch < branches; branch++) {
        int i = node(stage, branch);
        int note = spread ? songPitch(replacement, branch, Voicing::Spread)
                          : voiceChord(values, stage, branch, chord.root, chord.minor);
        float dest = normPitch(note);
        if (dest != values[i]) {
            plugin->change(i, dest);
        }
    }
}

void Editor::menu(int id) {
    HMENU popup = CreatePopupMenu();
    int selected = indexOf(id, plugin->params[id]);
    auto item = [&](int i) {
        wchar_t label[128];
        format(id, id == Patch ? sceneValue(i) : float(i) / step(id), label);
        AppendMenuW(popup, MF_STRING | (selected == i ? MF_CHECKED : 0), i + 1, label);
    };

    if (id == Instrument) {
        auto family = [&](const wchar_t* title, std::initializer_list<Sound> list,
                          bool column = false) {
            AppendMenuW(popup, MF_STRING | MF_GRAYED | (column ? MF_MENUBARBREAK : 0), 0, title);
            for (auto i : list) {
                item(i);
            }
        };
        family(L"STRINGS", {Atlas, Cello, Viola});
        family(L"WINDS AND BRASS", {Flute, Bassoon, Velvet, Golden, Trumpet, Horn});
        family(L"VOICES AND SYNTHS", {Vesper, Voices, Aurora, Square, Saw});
        family(L"KEYS AND ORGANS", {Felt, Tines, Drawbars, Pipes}, true);
        family(L"BELLS AND MALLETS", {Prism, Celesta, Vibes, Marimba});
        family(L"PLUCKS AND BASS", {Silk, Nylon, Harp, Bass});
    } else if (id == Patch) {
        AppendMenuW(popup, MF_GRAYED, 0, L"HARMONIC TREES");
        for (auto scene : {CathedralBloom, SolarFanfare, GlassOrchard, EventHorizon, SlowAurora}) {
            item(scene);
        }
        AppendMenuW(popup, MF_GRAYED, 0, L"CHRISTMAS");
        for (auto scene : {JoyToTheWorld, SilentNight, WeThreeKings, GoodKingWenceslas}) {
            item(scene);
        }
        AppendMenuW(popup, MF_GRAYED, 0, L"CLASSICS");
        for (auto scene : {FurElise, OdeToJoy, Entertainer, Twinkle}) {
            item(scene);
        }
        AppendMenuW(popup, MF_GRAYED | MF_MENUBARBREAK, 0, L"MEME");
        for (int scene = Gladiators; scene < Lacrimosa; ++scene) {
            item(scene);
        }
        AppendMenuW(popup, MF_GRAYED | MF_MENUBARBREAK, 0, L"AURA");
        for (int scene = Lacrimosa; scene < scenes; ++scene) {
            item(scene);
        }
    } else {
        for (int i = 0; i <= step(id); i++) {
            item(i);
        }
    }

    int selection = showMenu(popup);
    if (selection < 0) {
        return;
    }
    if (id != Patch) {
        plugin->change(id, float(selection) / step(id));
        return;
    }
    auto values = preset(selection);
    auto song = songFor(selection);
    int limit = song ? Nodes + branches * song->count : TreeCount;
    for (int i = 0; i < limit; i++) {
        if (i != Patch && i != Bend && i != Pedal && i != Playing && plugin->params[i] != values[i]) {
            plugin->change(i, values[i]);
        }
    }
    // Switch clocks once all of the new destinations are in place.
    if (selection != selected) {
        plugin->change(Patch, values[Patch]);
    }
}

void Editor::finish() {
    for (int i = 0; i < Count; i++) {
        if (draggedParams[i]) {
            plugin->end(i);
            draggedParams[i] = false;
        }
    }
    plugin->display.preview = false;
    dragId = -1;
}

void Editor::mouse(UINT msg, int x, int y) {
    // A host can deliver the first click before the first paint.
    if (!valid) {
        auto song = songFor(indexOf(Patch, plugin->params[Patch]));
        layout(song, plugin->params[Growth]);
    }
    if (msg == WM_LBUTTONUP) {
        finish();
        if (GetCapture() == window) {
            ReleaseCapture();
        }
        return;
    }
    if (msg == WM_MOUSEMOVE) {
        movePointer(x, y);
        return;
    }
    if (y >= 16 && y <= 48) {
        if (x >= 310 && x <= 516) {
            menu(Patch);
        } else if (x >= 526 && x <= 724) {
            menu(Instrument);
        } else if (x >= 739 && x <= 834) {
            plugin->change(Playing, 1 - plugin->params[Playing]);
        } else if (x >= 844 && x <= 933) {
            menu(Clock);
        } else if (x >= 943 && x <= 1035) {
            follow = !follow;
        }
        return;
    }

    if (y >= 132 && y <= 157) {
        if (int stage = columnAt(x, 44)) {
            chooseChord(stage);
        }
        return;
    }

    if (x >= 887 && x <= 1035 && y >= 85 && y <= 117) {
        SetCapture(window);
        plugin->display.preview = true;
        return;
    }
    beginDrag(x, y, msg == WM_RBUTTONDOWN);
}

void Editor::movePointer(int x, int y) {
    int id = hit(x, y);
    hoverId = id >= Nodes ? id : -1;
    if (columnCount > stages && y >= 132 && y <= 157) {
        if (int stage = columnAt(x, 44)) {
            hoverId = node(stage, 0);
        }
    }
    if (dragId < 0) {
        return;
    }
    float value;
    if (scrub) {
        value = (x - 26) / 1008.f;
    } else {
        float dragHeight = dragId >= Nodes ? 303.f : 150.f;
        value = initialValue + (startY - y) / dragHeight;
    }

    for (int i = 0; i < Count; i++) {
        if (draggedParams[i]) {
            plugin->edit(i, value);
        }
    }
}

void Editor::beginDrag(int x, int y, bool reset) {
    dragId = hit(x, y);
    if (dragId < 0) {
        return;
    }
    if (reset) {
        int sceneIndex = indexOf(Patch, plugin->params[Patch]);
        auto defaults = preset(sceneIndex);
        // If the song doubled this part, put the whole dot back together.
        if (dragId >= Nodes && isSong(sceneIndex) && !(GetKeyState(VK_SHIFT) & 0x8000)) {
            float current = plugin->params[dragId];
            int stage = 1 + (dragId - Nodes) / branches;
            for (int branch = 0; branch < branches; ++branch) {
                int id = node(stage, branch);
                if (plugin->params[id] == current && defaults[id] == defaults[dragId]) {
                    plugin->change(id, defaults[id]);
                }
            }
        } else {
            plugin->change(dragId, defaults[dragId]);
        }
        dragId = -1;
        return;
    }
    initialValue = plugin->params[dragId];
    startY = y;
    scrub = y <= 543 && dragId == Growth;

    // A single dot can be a small crowd. Shift lets you pick one voice out.
    draggedParams[dragId] = true;
    if (dragId >= Nodes && !(GetKeyState(VK_SHIFT) & 0x8000)) {
        int stage = 1 + (dragId - Nodes) / branches;
        for (int branch = 0; branch < branches; branch++) {
            if (plugin->params[node(stage, branch)] == initialValue) {
                draggedParams[node(stage, branch)] = true;
            }
        }
    }
    SetCapture(window);
    for (int i = 0; i < Count; i++) {
        if (draggedParams[i]) {
            plugin->begin(i);
        }
    }
    if (scrub) {
        movePointer(x, y);
    }
}

static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_NCCREATE) {
        auto editor = static_cast<Editor*>(reinterpret_cast<CREATESTRUCT*>(lParam)->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, LONG_PTR(editor));
        editor->window = hwnd;
    }
    auto editor = reinterpret_cast<Editor*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    if (!editor) {
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    switch (msg) {
        case WM_PRINTCLIENT:
            editor->paint((HDC)wParam, {0, 0, editorWidth, editorHeight}, true);
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            editor->paint(dc, ps.rcPaint);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_TIMER:
            editor->refresh();
            return 0;
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MOUSEMOVE:
        case WM_LBUTTONUP:
            editor->mouse(msg, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            editor->refresh();
            return 0;
        case WM_CAPTURECHANGED:
            editor->finish();
            editor->refresh();
            return 0;
        case WM_NCDESTROY:
            KillTimer(hwnd, 1);
            editor->finish();
            editor->window = nullptr;
            editor->valid = editor->dirty = false;
            editor->frame.reset();
            SetWindowLongPtr(hwnd, GWLP_USERDATA, 0);
            break;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

static Result supported(void*, const char* type) {
    return type && !strcmp(type, "HWND") ? ok : no;
}

static Result attach(void* ptr, void* parent, const char* type) {
    Editor* editor = (Editor*)ptr;
    if (!parent || supported(ptr, type) != ok || editor->window || !editor->token) {
        return no;
    }
    editor->frame.reset(new (std::nothrow) Frame);
    if (!editor->frame || !editor->frame->previousBitmap) {
        return no;
    }
    WNDCLASS wc{};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = windowClass;
    if (!RegisterClass(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return no;
    }
    HWND hwnd =
        CreateWindowEx(0, windowClass, L"OpenHarmonic", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0,
                       editorWidth, editorHeight, (HWND)parent, nullptr, instance, editor);
    if (!hwnd || !SetTimer(hwnd, 1, 33, nullptr)) {
        editor->detach();
        return no;
    }
    return ok;
}

static Result sizeOfView(void*, RectI* r) {
    *r = {0, 0, editorWidth, editorHeight};
    return ok;
}

static Result keyEvent(void*, char16_t, short, short) {
    return no;
}

static Steinberg_IPlugViewVtbl viewTable{
    [](void* view, const ID iid, void** object) {
        *object = nullptr;
        if (!same(iid, Steinberg_FUnknown_iid) && !same(iid, Steinberg_IPlugView_iid)) {
            return unknown;
        }
        ++((Editor*)view)->refs;
        *object = view;
        return ok;
    },
    [](void* view) { return ++((Editor*)view)->refs; },
    [](void* view) {
        auto editor = (Editor*)view;
        uint32_t remaining = --editor->refs;
        if (!remaining) {
            delete editor;
        }
        return remaining;
    },
    supported,
    attach,
    [](void* view) {
        ((Editor*)view)->detach();
        return ok;
    },
    [](void*, float) { return no; },
    keyEvent,
    keyEvent,
    sizeOfView,
    [](void*, RectI*) { return ok; },
    [](void*, Byte) { return ok; },
    [](void*, Steinberg_IPlugFrame*) { return ok; },
    [](void*) { return no; },
    sizeOfView,
};

Editor::Editor(Plugin* owner) : api{&viewTable}, plugin(owner) {
    ++plugin->refs;
    GdiplusStartupInput input;
    GdiplusStartup(&token, &input, nullptr);
}

View* makeView(Plugin* plugin) {
    return &(new Editor(plugin))->api;
}

} // namespace oh
