#include "editor.h"
#include <string>

namespace oh {

static std::wstring chord(const Values& values, int stage, int root, bool detail = false) {
    if (!stage) {
        return detail ? std::wstring(notes[pitchClass(root)]) + std::to_wstring(root / 12 - 1)
                      : L"Unison";
    }
    int mask = 0;
    for (int branch = 0; branch < branches; branch++) {
        int note = root + pitch(values[node(stage, branch)]);
        mask |= 1 << pitchClass(note);
    }
    for (int i = 0; i < 12; i++) {
        for (int third : {3, 4}) {
            int thirdNote = pitchClass(i + third), fifth = pitchClass(i + 7);
            if (mask == ((1 << i) | (1 << thirdNote) | (1 << fifth))) {
                if (detail) {
                    return std::wstring(notes[i]) + L"   ·   " + notes[fifth] + L"   ·   " +
                           notes[thirdNote];
                }
                return std::wstring(notes[i]) + (third == 3 ? L"m" : L"");
            }
        }
    }
    if (!detail) {
        return L"Cluster " + std::to_wstring(stage);
    }
    std::wstring name;
    for (int i = 0; i < 12; i++) {
        if (mask & (1 << i)) {
            if (!name.empty()) {
                name += L"  ";
            }
            name += notes[i];
        }
    }
    return name;
}

void Editor::paint(HDC dc, const RECT& rect, bool print) {
    // FL asks for the same pixels a lot while you drag the window.
    // Moving a window is a pretty expensive way to redraw a knob.
    if (!valid || dirty || print) {
        dirty = false;
        auto next = scene();
        bool ready = print || GetTickCount64() - lastDraw >= 16;
        if (!valid || (ready && !(next == shown))) {
            lastDraw = GetTickCount64();
            GdiFlush();
            render(next);
            shown = next;
            valid = true;
        }
    }
    BitBlt(dc, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, frame->dc,
           rect.left, rect.top, SRCCOPY);
}

static void drawHeader(Canvas& canvas, const EditorState& state, int root, int stage) {
    auto& graphics = canvas.graphics;
    const auto& values = state.values;
    bool follow = state.follow;

    for (int branch = 0; branch < 5; branch++) {
        Pen pen(colors[branch * 2], 2.3f);
        graphics.DrawBezier(&pen, 27.f, 33.f, 43.f, 33.f, 45.f, 17.f + branch * 8, 61.f,
                            17.f + branch * 8);
    }
    canvas.text(L"OpenHarmonic", 159, 31, 23, white, true);
    canvas.text(L"H A R M O N I C    T R E E", 149, 54, 10, muted, true);
    canvas.button(310, 16, 206, titles[indexOf(Patch, values[Patch])]);
    canvas.button(526, 16, 198, sounds[indexOf(Instrument, values[Instrument])]);
    canvas.button(739, 16, 95, values[Playing] > .5f ? L"Poly" : L"Legato");
    canvas.button(844, 16, 89, modes[indexOf(Clock, values[Clock])], true);
    canvas.button(943, 16, 92, follow ? L"Follow" : L"Full tree", follow);
    canvas.text(chord(values, stage, root).c_str(), 530, 83, 37, white, true);
    canvas.text(chord(values, stage, root, true).c_str(), 530, 115, 14, muted, true);
    wchar_t label[100];
    swprintf_s(label, L"%.1f BPM     /     %d beats", state.tempoTenths * .1, duration(values[Length]));
    canvas.text(label, 109, 104, 13, muted);
    canvas.button(887, 85, 148, L"Hold to audition", state.preview);
    for (int i = 0; i < 26; i++) {
        canvas.fill(887.f + i * 5.7f, 123, 4, 3, i < state.meter ? mint : line);
    }
}

struct Timeline {
    int root, stage;
    float position, cursor, treeLeft, columnWidth;
};

// A little gap between the bars makes repeated notes visible.
static void drawMelody(Canvas& canvas, const Song& song, const Timeline& timeline, int* keys) {
    const auto& [root, stage, position, cursor, treeLeft, columnWidth] = timeline;
    int current = song.at(position);
    float scale = columnWidth * stages / song.ticks;
    int tick = 0;
    constexpr int gold = 7;
    for (int i = 0; i < song.count; ++i) {
        auto tone = song.notes[i];
        float x = treeLeft + tick * scale;
        tick += tone.ticks;
        float end = treeLeft + tick * scale;
        if (end < 18 || x > 1042) {
            continue;
        }
        int interval = 12 + tone.semitones;
        float y = pitchY(float(interval));
        DWORD color = i == current ? white : alpha(colors[gold], i < current ? 248 : 154);
        canvas.stroke(x + 1, y, end - 1, y, color, 4);
        if (i == current) {
            canvas.haze(cursor, y, 20, colors[gold]);
            canvas.dot(cursor, y, 5, colors[gold]);
            canvas.dot(cursor, y, 2.5f, white);
            keys[std::clamp(root + interval, 0, 127)] = gold;
        }
    }
}

static void drawTree(Canvas& canvas, const EditorState& state, const Timeline& timeline, int* keys) {
    const auto& [root, stage, position, cursor, treeLeft, columnWidth] = timeline;
    wchar_t label[100];
    auto& graphics = canvas.graphics;
    const auto& values = state.values;
    bool live = state.position >= 0;
    bool follow = state.follow;
    int hoverId = state.hoverId, dragId = state.dragId;
    graphics.SetClip(RectF(18, 130, 1024, 328));
    auto song = songFor(indexOf(Patch, values[Patch]));
    float columns = song ? treeLeft - columnWidth * .5f : treeLeft;
    for (int i = song ? 1 : 0; i <= 8; i++) {
        float x = columns + i * columnWidth;
        if (x < 18 || x > 1040) {
            continue;
        }
        canvas.stroke(x, 162, x, 455, 0x23c0c5e3);
        canvas.text(chord(values, i, root).c_str(), x, 146, 13, stage == i ? white : muted, true);
    }
    for (int i = -24; i <= 36; i += 12) {
        canvas.stroke(25, pitchY(float(i)), 1035, pitchY(float(i)), 0x0dd5d9ff);
    }
    // Draw future and elapsed pitch curves separately around the cursor.
    const int first = std::clamp(int((8 - treeLeft) * 32 / columnWidth), 0, 256);
    const int last = std::clamp(int((1052 - treeLeft) * 32 / columnWidth) + 1, first, 256);
    const int at = std::clamp(int(position * 256), first, last);
    for (int branch = 0; branch < branches; branch++) {
        DWORD color = colors[branch];
        PointF points[257];
        // Keep the cursor split and both ends of each horizontal run.
        int count = 0, split = 0;
        for (int j = first; j <= last; j++) {
            float y = pitchY(path(values, branch, j / 256.f));
            if (j != at + 1 && count >= 2 && points[count - 1].Y == y && points[count - 2].Y == y) {
                --count;
            }
            if (j == at) {
                split = count;
            }
            points[count++] = {treeLeft + j * columnWidth / 32, y};
        }
        auto trace = [&](int from, int to, int opacity, float width) {
            if (to <= from) {
                return;
            }
            Pen pen(alpha(color, opacity), width);
            pen.SetLineJoin(LineJoinRound);
            graphics.DrawLines(&pen, points + from, to - from + 1);
        };
        trace(split, count - 1, live ? 88 : 177, 1.6f);
        trace(0, split, 22, 9);
        trace(0, split, 49, 4);
        trace(0, split, 253, 2.1f);
        if (!follow) {
            for (int column = 1; column <= 8; column++) {
                int id = node(column, branch);
                float x = columns + column * columnWidth, y = pitchY(float(pitch(values[id])));
                bool hot = hoverId == id || dragId == id;
                canvas.dot(x, y, hot ? 6.f : 3.3f, hot ? white : color);
                if (hot) {
                    swprintf_s(label, L"%+d", pitch(values[id]));
                    canvas.text(label, x - 18, y - 12, 13, white, true);
                }
            }
        }
    }
    canvas.stroke(cursor, 159, cursor, 455, 0x96ccedfc);
    std::fill_n(keys, 128, -1);
    for (int branch = 0; branch < branches; branch++) {
        float x = path(values, branch, position);
        int key = std::clamp(int(std::round(root + x)), 0, 127);
        keys[key] = branch;
        float y = pitchY(x);
        canvas.haze(cursor, y, 19, alpha(colors[branch], 167));
        canvas.dot(cursor, y, 5, colors[branch]);
        canvas.dot(cursor, y, 2.5f, white);
    }
    if (song) {
        drawMelody(canvas, *song, timeline, keys);
    }
    graphics.ResetClip();
}

static void drawKeyboard(Canvas& canvas, int root, const int* keys) {
    wchar_t label[100];
    // Six octaves centered around the played root.
    int low = root - root % 12 - 24;
    float keyWidth = 1008.f / 42;
    for (int pass = 0; pass < 2; pass++) {
        int whiteKeys = 0;
        for (int note = low; note < low + 72; note++) {
            int keyClass = pitchClass(note);
            bool black =
                keyClass == 1 || keyClass == 3 || keyClass == 6 || keyClass == 8 || keyClass == 10;
            if (black == bool(pass)) {
                int branch = note >= 0 && note < 128 ? keys[note] : -1;
                float x = 26 + whiteKeys * keyWidth - (black ? keyWidth * .32f : 0);
                float width = black ? keyWidth * .64f : keyWidth - 1.5f, height = black ? 34.f : 56.f;
                DWORD color = branch >= 0 ? colors[branch] : (black ? 0xff101120 : 0xff292c40);
                canvas.fill(x, 462, width, height, color);
                if (branch >= 0) {
                    canvas.haze(x + width / 2, 462 + height, 22, alpha(color, 100));
                }
                if (!keyClass && !black) {
                    swprintf_s(label, L"C%d", note / 12 - 1);
                    canvas.text(label, x + width / 2, 508, 10, branch >= 0 ? 0xff19152a : muted);
                }
            }
            if (!black) {
                whiteKeys++;
            }
        }
    }
}

static void drawStatus(Canvas& canvas, const EditorState& state, float position, int stage,
                       DWORD accent) {
    wchar_t label[100];
    bool follow = state.follow;
    canvas.fill(26, 533, 1008, 2, line);
    canvas.fill(26, 533, 1008 * position, 2, accent);
    canvas.dot(26 + 1008 * position, 534, 4, accent);
    canvas.text(L"CC1   /   GROWTH", 82, 553, 10, mint, true);
    if (isSong(indexOf(Patch, state.values[Patch]))) {
        canvas.text(follow ? L"Gold bars play the melody    ·    Switch to Full tree to edit chords"
                           : L"Gold bars play the melody    ·    Drag the dots to change the backing",
                    530, 553, 12, muted);
        swprintf_s(label, L"%d / 8     ·     %d active", stage, state.active);
    } else {
        canvas.text(follow
                        ? L"Follow playhead    ·    Switch to Full tree to edit"
                        : L"Drag a dot to retune   ·   Shift-drag to split   ·   Right-click to reset",
                    530, 553, 12, muted);
        swprintf_s(label, L"%d / 9     ·     %d active", stage + 1, state.active);
    }
    canvas.text(label, 964, 553, 12, muted);
}

static void drawKnobs(Canvas& canvas, const EditorState& state) {
    auto& graphics = canvas.graphics;
    wchar_t label[100];
    const auto& values = state.values;
    int dragId = state.dragId;
    graphics.SetSmoothingMode(SmoothingModeNone);
    canvas.fill(0, 573, editorWidth, 123, 0xff171827);
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);
    for (int i = 0; i < knobCount; i++) {
        int id = knobs[i];
        float x = 50 + i * 96.f, y = 626;
        DWORD color = colors[11 - i];
        canvas.text(labels[id], x, 593, 13, white, true);
        Pen base(line, 4.5f), ring(color, 4.5f);
        ring.SetStartCap(LineCapRound);
        ring.SetEndCap(LineCapRound);
        graphics.DrawArc(&base, x - 20, y - 20, 40.f, 40.f, 135.f, 270.f);
        graphics.DrawArc(&ring, x - 20, y - 20, 40.f, 40.f, 135.f, 270 * values[id]);
        float theta = pi * (.75f + values[id] * 1.5f);
        canvas.stroke(x + 7 * cosf(theta), y + 7 * sinf(theta), x + 14 * cosf(theta),
                      y + 14 * sinf(theta), white, 2);
        format(id, values[id], label, 100);
        canvas.text(label, x, 665, 13, dragId == id ? white : color, true);
    }
}

void Editor::render(const EditorState& state) {
    const auto& values = state.values;
    int root = state.root < 0 ? 48 : state.root;
    float position = state.position;
    if (position < 0) {
        position = values[Growth];
    }
    int stage = std::clamp(int(position * 8 + .045f + values[Slide] * .455f), 0, 8);
    if (isSong(indexOf(Patch, values[Patch]))) {
        stage = std::min(stages, 1 + int(position * stages));
    }
    DWORD accent = colors[(pitchClass(root) + stage * 3) % branches];
    frame->background(accent);
    Bitmap image(editorWidth, editorHeight, editorWidth * 4, PixelFormat32bppPARGB, (BYTE*)frame->bits);
    Graphics graphics(&image);
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);
    graphics.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    Canvas canvas(graphics);
    columnWidth = follow ? 235.f : 121.f;
    treeLeft = follow ? 380 - 8 * position * columnWidth : 46;
    float cursor = treeLeft + position * 8 * columnWidth;

    int keys[128];
    drawHeader(canvas, state, root, stage);
    Timeline timeline{root, stage, position, cursor, treeLeft, columnWidth};
    drawTree(canvas, state, timeline, keys);
    drawKeyboard(canvas, root, keys);
    drawStatus(canvas, state, position, stage, accent);
    // The backdrop ends above the knobs, so playback can reuse this strip.
    if (valid && state.dragId == shown.dragId && values[Blend] == shown.values[Blend] &&
        std::equal(values.begin(), values.begin() + Clock, shown.values.begin())) {
        return;
    }

    drawKnobs(canvas, state);
}

} // namespace oh
