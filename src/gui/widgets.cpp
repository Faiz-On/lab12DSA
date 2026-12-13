#include "gui/widgets.hpp"

#include <algorithm>

#include "gui/theme.hpp"

namespace gui {

namespace {
Font gFont, gBold;   // regular and bold UI fonts
Texture2D gSprites[2];   // Engineer, Scout (same order as the actor ids)

// Load a character sprite from the assets folder next to the exe (or the working directory).
Texture2D loadSprite(const char* file) {
    std::string path = std::string(GetApplicationDirectory()) + "assets/" + file;
    if (!FileExists(path.c_str())) path = std::string("assets/") + file;
    if (!FileExists(path.c_str())) return Texture2D{};
    Image img = LoadImage(path.c_str());
    if (!img.data) return Texture2D{};
    ImageAlphaCrop(&img, 0.1f);                                          // trim the empty margins
    ImageResize(&img, std::max(1, img.width * 256 / img.height), 256);   // the originals are huge
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    return t;
}

// Load a Windows font; fall back to raylib's built-in one if it is missing.
Font loadFont(const char* path) {
    if (!FileExists(path)) return GetFontDefault();
    Font f = LoadFontEx(path, 64, nullptr, 0);
    GenTextureMipmaps(&f.texture);
    SetTextureFilter(f.texture, TEXTURE_FILTER_TRILINEAR);   // smooth when scaled down
    return f;
}
} // namespace

void loadFonts() {
    gFont = loadFont("C:/Windows/Fonts/trebuc.ttf");
    gBold = loadFont("C:/Windows/Fonts/trebucbd.ttf");
}

void unloadFonts() {
    UnloadFont(gFont);
    UnloadFont(gBold);
}

void loadSprites() {
    gSprites[0] = loadSprite("engineer.png");
    gSprites[1] = loadSprite("scout.png");
}

void unloadSprites() {
    for (Texture2D& t : gSprites) {
        if (t.id) UnloadTexture(t);
    }
}

bool hasSprite(int actor) { return actor < 2 && gSprites[actor].id; }

// ---------------------------------------------------------------- text
float textWidth(const std::string& s, int size, bool bold) {
    return MeasureTextEx(bold ? gBold : gFont, s.c_str(), size + 2.0f, 0).x;
}

void text(const std::string& s, float x, float y, int size, Color c, bool bold) {
    DrawTextEx(bold ? gBold : gFont, s.c_str(), {x, y - 1}, size + 2.0f, 0, c);
}

void textCenter(const std::string& s, float cx, float cy, int size, Color c) {
    text(s, cx - textWidth(s, size, true) / 2, cy - size / 2.0f, size, c, true);
}

std::string fit(const std::string& s, int px, int size) {
    if (textWidth(s, size) <= px) return s;
    std::string t = s;
    while (!t.empty() && textWidth(t + "...", size) > px) t.pop_back();
    return t + "...";
}

// ---------------------------------------------------------------- shapes
// filled rectangle with rounded corners of the given radius in pixels
void rounded(Rectangle r, float radius, Color c) {
    float roundness = 2 * radius / std::min(r.width, r.height);
    DrawRectangleRounded(r, std::min(roundness, 1.0f), 8, c);
}

void box(Rectangle r, Color fill, float radius) {
    rounded(r, radius, kDark);
    rounded({r.x + 3, r.y + 3, r.width - 6, r.height - 6}, radius - 3, fill);
}

void shine(Rectangle r) {
    rounded({r.x + 7, r.y + 5, r.width - 14, r.height * 0.28f}, r.height * 0.14f, Fade(kWhite, 0.35f));
}

void window(Rectangle r, const char* title, Color bar) {
    rounded({r.x + 7, r.y + 7, r.width, r.height}, 16, Fade(kDark, 0.8f));
    box(r, kLilac, 16);

    rounded({r.x, r.y, r.width, 36}, 16, kDark);
    DrawRectangleRec({r.x, r.y + 18, r.width, 18}, kDark);         // square bottom corners
    rounded({r.x + 3, r.y + 3, r.width - 6, 30}, 13, bar);
    DrawRectangleRec({r.x + 3, r.y + 18, r.width - 6, 15}, bar);
    rounded({r.x + 12, r.y + 6, r.width - 112, 7}, 4, Fade(kWhite, 0.2f));
    text(title, r.x + 14, r.y + 8, 18, kWhite, true);

    const Color dots[3] = {kYellow, kMint, kPink};
    const char* icons[3] = {"-", "o", "x"};
    for (int i = 0; i < 3; ++i) {
        Rectangle b{r.x + r.width - 86 + i * 26, r.y + 7, 22, 22};
        box(b, dots[i], 7);
        textCenter(icons[i], b.x + 11, b.y + 10, 12, kDark);
    }
}

bool button(Rectangle r, const char* label, bool enabled, bool active) {
    bool hover = enabled && CheckCollisionPointRec(GetMousePosition(), r);
    bool down = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    bool pressed = hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    Color fill = kOrange;
    if (hover) fill = kYellow;
    if (active) fill = kMagenta;
    if (!enabled) fill = {204, 188, 228, 255};
    if (enabled) rounded({r.x + 4, r.y + 4, r.width, r.height}, 11, kDark);
    if (down) { r.x += 2; r.y += 2; }                              // pushed in
    box(r, fill, 11);
    if (enabled) shine(r);
    textCenter(label, r.x + r.width / 2, r.y + r.height / 2, 16, active ? kWhite : enabled ? kDark : kGray);
    return pressed;
}

// ---------------------------------------------------------------- game pieces
// a small robot avatar, like a desktop profile picture
void robotIcon(float cx, float cy, float size, int actor, bool selected) {
    if (hasSprite(actor)) {
        const Texture2D& t = gSprites[actor];
        const float h = size * 1.25f;
        const float w = h * t.width / t.height;
        Rectangle dst{cx - w / 2, cy - h / 2, w, h};
        if (selected) rounded({dst.x - 6, dst.y - 4, w + 12, h + 8}, size * 0.3f, kYellow);
        DrawEllipse(static_cast<int>(cx), static_cast<int>(dst.y + h - 2), w * 0.45f, h * 0.06f, kActor[actor]);   // route colour
        DrawTexturePro(t, {0, 0, static_cast<float>(t.width), static_cast<float>(t.height)}, dst, {0, 0}, 0, WHITE);
        return;
    }
    Rectangle body{cx - size / 2, cy - size / 2, size, size};
    if (selected) rounded({body.x - 6, body.y - 6, size + 12, size + 12}, size * 0.3f, kYellow);
    DrawRectangleRec({cx - 2, body.y - size * 0.12f, 4, size * 0.14f}, kDark);          // antenna
    DrawCircleV({cx, body.y - size * 0.12f}, size * 0.07f, kDark);
    DrawCircleV({cx, body.y - size * 0.12f}, size * 0.045f, kMint);
    box(body, kActor[actor], size * 0.24f);
    rounded({body.x + 6, body.y + 5, size - 12, size * 0.12f}, size * 0.06f, Fade(kWhite, 0.35f));
    box({cx - size * 0.36f, cy - size * 0.28f, size * 0.72f, size * 0.38f}, kWhite, size * 0.16f);  // face
    DrawCircleV({cx - size * 0.14f, cy - size * 0.1f}, size * 0.07f, kDark);
    DrawCircleV({cx + size * 0.14f, cy - size * 0.1f}, size * 0.07f, kDark);
    DrawCircleV({cx - size * 0.12f, cy - size * 0.12f}, size * 0.025f, kWhite);
    DrawCircleV({cx + size * 0.16f, cy - size * 0.12f}, size * 0.025f, kWhite);
    textCenter(kLetters[actor], cx, cy + size * 0.27f, static_cast<int>(size * 0.26f), kWhite);
}

// walls look like a small brick block
void wallTile(Rectangle r) {
    box(r, {112, 74, 184, 255}, 10);                                 // dark lower edge
    Rectangle top{r.x + 3, r.y + 3, r.width - 6, r.height - 10};
    rounded(top, 7, kPurple);
    const Color mortar{116, 78, 188, 255};
    const float h = top.height / 4;
    for (int row = 1; row < 4; ++row) DrawRectangleRec({top.x, top.y + row * h, top.width, 2}, mortar);
    for (int row = 0; row < 4; ++row) {
        float offset = row % 2 ? 0.25f : 0.5f;
        for (float f = offset; f < 1.0f; f += 0.5f) DrawRectangleRec({top.x + top.width * f, top.y + row * h, 2, h}, mortar);
    }
    rounded({top.x + 5, top.y + 3, top.width - 10, 5}, 3, Fade(kWhite, 0.25f));
}

// floor tiles have a dotted pattern and a glossy top
void floorTile(Rectangle r, Color fill) {
    box(r, fill, 10);
    const float step = (r.width - 16) / 4;
    for (int i = 1; i < 4; ++i) {
        for (int j = 1; j < 4; ++j) DrawCircleV({r.x + 8 + i * step, r.y + 8 + j * step}, 1.5f, Fade(kDark, 0.13f));
    }
    rounded({r.x + 8, r.y + 6, r.width - 16, 6}, 3, Fade(kWhite, 0.6f));
}

void drawBackground() {
    ClearBackground(kTeal);
    DrawRectangleGradientV(0, 0, kWinW, kWinH, {20, 188, 196, 255}, {4, 142, 166, 255});
    for (int x = 0; x < kWinW; x += 40) DrawLine(x, 0, x, kWinH, Fade(kWhite, 0.28f));
    for (int y = 0; y < kWinH; y += 40) DrawLine(0, y, kWinW, y, Fade(kWhite, 0.28f));
    for (int x = 0; x < kWinW; x += 40) {
        for (int y = 0; y < kWinH; y += 40) DrawCircle(x, y, 2.5f, Fade(kWhite, 0.55f));
    }
}

} // namespace gui
