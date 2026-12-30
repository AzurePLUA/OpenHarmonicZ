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
    bool song = isSong(indexOf(Patch, values[Patch]));
    canvas.text(song ? L"S O N G    M O D E" : L"H A R M O N I C    T R E E", 149, 54, 10, muted, true);
    canvas.button(310, 16, 206, titles[indexOf(Patch, values[Patch])]);
    canvas.button(526, 16, 198, sounds[indexOf(Instrument, values[Instrument])]);
    canvas.button(739, 16, 95, values[Playing] > .5f ? L"Poly" : L"Legato");
    canvas.button(844, 16, 89, modes[indexOf(Clock, values[Clock])], true);
    canvas.button(943, 16, 92, follow ? L"Follow" : (song ? L"Full song" : L"Full tree"), follow);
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
    float position, cursor, treeLeft, width;
    const std::array<float, maxChords + 1>& columns;
    int count;
};

static void drawTree(Canvas& canvas, const EditorState& state, const Timeline& timeline, int* keys) {
    const auto& [root, stage, position, cursor, treeLeft, width, columns, count] = timeline;
    wchar_t label[100];
    auto& graphics = canvas.graphics;
    const auto& values = state.values;
    bool live = state.position >= 0;
    bool follow = state.follow;
    int hoverId = state.hoverId, dragId = state.dragId;
    graphics.SetClip(RectF(18, 130, 1024, 328));
    auto song = songFor(indexOf(Patch, values[Patch]));
    int hotColumn = hoverId >= Nodes ? 1 + (hoverId - Nodes) / branches : stage;
    if (hotColumn > count) {
        hotColumn = stage;
    }
    float lastLabel = -100;
    for (int i = song ? 1 : 0; i <= count; i++) {
        float x = columns[i];
        if (x < 18 || x > 1040) {
            continue;
        }
        if (song) {
            bool hot = i == hotColumn;
            canvas.stroke(x, 162, x, 455, hot ? 0x55c0c5e3 : 0x13c0c5e3);
            if (!hot && (x - lastLabel < 34 || std::abs(x - columns[hotColumn]) < 34)) {
                continue;
            }
            lastLabel = x;
            auto name = chord(values, i, root);
            if (name.size() > 3) {
                name = std::to_wstring(i);
            }
            canvas.text(name.c_str(), x, 146, 12, hot ? white : muted, true);
        } else {
            canvas.stroke(x, 162, x, 455, 0x23c0c5e3);
            canvas.text(chord(values, i, root).c_str(), x, 146, 13, stage == i ? white : muted, true);
        }
    }
    for (int i = -24; i <= 36; i += 12) {
        canvas.stroke(25, pitchY(float(i)), 1035, pitchY(float(i)), 0x0dd5d9ff);
    }
    // Draw future and elapsed pitch curves separately around the cursor.
    const int resolution = song ? 1024 : 256;
    const int first = std::clamp(int((8 - treeLeft) * resolution / width), 0, resolution);
    const int last = std::clamp(int((1052 - treeLeft) * resolution / width) + 1, first, resolution);
    const int at = std::clamp(int(position * resolution), first, last);
    ChordMotion motions[1025];
    if (song) {
        for (int j = first; j <= last; ++j) {
            motions[j] = motionAt(*song, j / float(resolution), values[Slide]);
        }
    }
    for (int branch = 0; branch < branches; branch++) {
        DWORD color = colors[branch];
        PointF points[1025];
        // Keep the cursor split and both ends of each horizontal run.
        int pointCount = 0, split = 0;
        for (int j = first; j <= last; j++) {
            float interval =
                song ? motions[j].pitchAt(values, branch) : path(values, branch, j / 256.f);
            float y = pitchY(interval);
            if (j != at + 1 && pointCount >= 2 && points[pointCount - 1].Y == y &&
                points[pointCount - 2].Y == y) {
                --pointCount;
            }
            if (j == at) {
                split = pointCount;
            }
            points[pointCount++] = {treeLeft + j * width / resolution, y};
        }
        auto trace = [&](int from, int to, int opacity, float width) {
            if (to <= from) {
                return;
            }
            Pen pen(alpha(color, opacity), width);
            pen.SetLineJoin(LineJoinRound);
            graphics.DrawLines(&pen, points + from, to - from + 1);
        };
        trace(split, pointCount - 1, live ? 88 : 177, 1.6f);
        trace(0, split, 22, 9);
        trace(0, split, 49, 4);
        trace(0, split, 253, 2.1f);
        if (!follow) {
            for (int column = 1; column <= count; column++) {
                int id = node(column, branch);
                float x = columns[column], y = pitchY(float(pitch(values[id])));
                bool hot = hoverId == id || dragId == id;
                canvas.dot(x, y, hot ? 6.f : (song ? 2.4f : 3.3f), hot ? white : color);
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
    if (auto song = songFor(indexOf(Patch, state.values[Patch]))) {
        canvas.text(follow ? L"Follow playhead    ·    Switch to Full song to edit"
                           : L"Drag a dot to retune    ·    Shift to split    ·    Click above a chord "
                             L"to change it",
                    530, 553, 12, muted);
        swprintf_s(label, L"%d / %d     ·     %d active", stage, song->count, state.active);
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
    auto song = songFor(indexOf(Patch, values[Patch]));
    if (song) {
        stage = song->stageAt(position);
    }
    DWORD accent = colors[(pitchClass(root) + stage * 3) % branches];
    frame->background(accent);
    Bitmap image(editorWidth, editorHeight, editorWidth * 4, PixelFormat32bppPARGB, (BYTE*)frame->bits);
    Graphics graphics(&image);
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);
    graphics.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    Canvas canvas(graphics);
    layout(song, position);
    float cursor = treeLeft + position * treeWidth;
    int keys[128];
    drawHeader(canvas, state, root, stage);
    Timeline timeline{root, stage, position, cursor, treeLeft, treeWidth, columns, columnCount};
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
