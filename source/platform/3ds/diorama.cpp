#include "diorama.h"

#include <cmath>
#include <cstring>
#include <vector>

// The level's data as the game's map code reads it (hm64-decomp, src/system/map.c).
// RDRAM is in host-order words.
namespace {

constexpr uint32_t kMainMap = 0x8013DC40;       // MainMap
constexpr uint32_t kMapWithSeason = 0x80205635; // gMapWithSeasonIndex
constexpr uint32_t kWorldAngleY = 0x80170450;   // currentWorldRotationAngles.y
constexpr uint32_t kCoreObjects = 0x80181BA0;   // coreMapObjects[]
constexpr uint32_t kBaseMap = 0x80170458;       // gBaseMapIndex
constexpr uint32_t kMapState = kMainMap + 0x1A608;

const uint8_t* g_m = nullptr;
bool in_ram(uint32_t a, uint32_t n) { return (a >> 24) == 0x80 && (a & 0xFFFFFF) + n <= 0x800000; }
uint8_t rd8(uint32_t a) { return g_m[(a & 0x7FFFFF) ^ 3]; }
uint32_t rd32(uint32_t a) { uint32_t v; memcpy(&v, g_m + (a & 0x7FFFFC), 4); return v; }
uint16_t rd16(uint32_t a) { return (uint16_t)(rd8(a) << 8 | rd8(a + 1)); }
uint16_t rd16le(uint32_t a) { return (uint16_t)(rd8(a) | rd8(a + 1) << 8); }
float rdf(uint32_t a) { uint32_t v = rd32(a); float f; memcpy(&f, &v, 4); return f; }

// What the picture was made for; another key makes another picture.
struct Key {
    uint32_t mesh = 0, grid = 0;
    int level = -1, w = 0, h = 0, angle = 0;
    bool operator==(const Key& o) const { return mesh == o.mesh && grid == o.grid && level == o.level && w == o.w && h == o.h && angle == o.angle; }
};

// A texture made small: the average of each square of `shrink` x `shrink` texels, so
// that the picture's few pixels per tile show the texture's colours without noise.
struct Small {
    bool ready = false;
    int w = 0, h = 0, shrink = 1;
    std::vector<uint32_t> px;           // 0xAARRGGBB
};

struct View {
    float cos_y = 1, sin_y = 0, scale = 1, ox = 0, oy = 0;
};

std::vector<uint16_t> g_back, g_front;
std::vector<int16_t> g_depth;
std::vector<Small> g_tex, g_obj_tex;
Key g_key, g_shown;
View g_view, g_shown_view;
float g_org_x = 0, g_org_z = 0, g_shown_org_x = 0, g_shown_org_z = 0;
int g_next = 0, g_settled = 0;
bool g_working = false;

constexpr float kTile = 32.0f;
constexpr float kDown = 0.70710678f;    // the camera looks down at 45 degrees
constexpr int kMargin = 5;

uint16_t to565(uint32_t c) { 
    const uint16_t p = (uint16_t)((c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x001F));
    return p != 0 ? p : 0x0020;         // 0 is where the level is not
}

// Level coordinates (the grid's first square around 0, 0) to pixels, and the depth.
void view_point(const View& v, float x, float y, float z, float* px, float* py, float* depth) {
    const float rx = x * v.cos_y + z * v.sin_y, rz = -x * v.sin_y + z * v.cos_y;
    *px = v.ox + rx * v.scale;
    *py = v.oy + (rz * kDown - y * kDown) * v.scale;
    if (depth != nullptr) *depth = (rz * kDown + y * kDown);
}

bool load_texture(Small& t, uint32_t textures, uint32_t palettes, int index, float grow) {
    if (t.ready) return !t.px.empty();
    t.ready = true;
    if (!in_ram(textures + index * 4, 4) || !in_ram(palettes + index * 4, 4)) return false;
    const uint32_t tx = textures + rd32(textures + index * 4), pal = palettes + rd32(palettes + index * 4) + 4;
    if (!in_ram(tx, 8) || !in_ram(pal, 32)) return false;
    const int w = rd16le(tx + 4), h = rd16le(tx + 6);
    const bool ci4 = (rd16(tx + 2) >> 4 & 0xF) == 1 || (rd8(tx + 2) >> 4) == 1 || (rd8(tx + 3) >> 4) == 1;
    if (w < 1 || h < 1 || w > 256 || h > 256 || !in_ram(tx + 8, (uint32_t)(ci4 ? w * h / 2 : w * h)) || !in_ram(pal, ci4 ? 32 : 512)) return false;
    int s = 1;
    // As many texels as make about one pixel.
    while (s < 8 && s * 1.5f * grow * g_view.scale < 1 && w % (s * 2) == 0 && h % (s * 2) == 0) s *= 2;
    t.shrink = s; t.w = w / s; t.h = h / s;
    t.px.resize((size_t)(t.w * t.h));
    std::vector<uint8_t> lines((size_t)(t.w * t.h), 0);     // squares with nothing but guide lines
    for (int y = 0; y < t.h; y++) for (int x = 0; x < t.w; x++) {
        unsigned r = 0, g = 0, b = 0, a = 0, seen = 0, white = 0;
        for (int j = 0; j < s; j++) for (int i = 0; i < s; i++) {
            const int at = (y * s + j) * w + x * s + i;
            unsigned c;
            if (ci4) { const uint8_t two = rd8(tx + 8 + at / 2); c = at & 1 ? two & 15 : two >> 4; }
            else c = rd8(tx + 8 + at);
            const uint16_t p = rd16(pal + c * 2);
            if (!(p & 1)) continue;
            a++;
            // Pure red, green and white are the artists' lines between the pictures of
            // one texture: left out where there is anything else.
            if (p == 0xF801 || p == 0x07C1) continue;
            if (p == 0xFFFF) { white++; continue; }
            seen++;
            r += p >> 11; g += p >> 6 & 31; b += p >> 1 & 31;
        }
        if (seen == 0 && white != 0) { r = g = b = 31; seen = 1; }
        if (seen == 0 && a != 0) lines[(size_t)(y * t.w + x)] = 1;
        const unsigned n = seen == 0 ? 1 : seen;
        t.px[(size_t)(y * t.w + x)] = (a * 255 / (s * s)) << 24 | (r * 255 / 31 / n) << 16 | (g * 255 / 31 / n) << 8 | (b * 255 / 31 / n);
    }
    // A square of lines alone takes a neighbour's colour.
    for (int y = 0; y < t.h; y++) for (int x = 0; x < t.w; x++) {
        if (!lines[(size_t)(y * t.w + x)]) continue;
        static const int kAround[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { -1, -1 }, { 1, -1 }, { -1, 1 } };
        for (const auto& o : kAround) {
            const int nx = x + o[0], ny = y + o[1];
            if (nx < 0 || ny < 0 || nx >= t.w || ny >= t.h || lines[(size_t)(ny * t.w + nx)]) continue;
            t.px[(size_t)(y * t.w + x)] = t.px[(size_t)(ny * t.w + nx)];
            break;
        }
    }
    return true;
}

struct Vert { float x, y, d, s, t; };

// The game draws a level's squares from their front only (G_CULL_FRONT, with its y
// up): the near walls of a room are seen through.
bool facing(const Vert& a, const Vert& b, const Vert& c) { return (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y) > 0; }

// The game lays its moving water over a grey bed: here the bed itself is the water.
bool g_water = false;
uint32_t wet(uint32_t c) {
    const int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255;
    if (b + 6 < r || b + 10 < g || r > 235) return c;     // sand, earth, grass, white
    const int l = (r + g + b) / 3;
    const int nb = l + 85 > 255 ? 255 : l + 85;
    return (c & 0xFF000000) | (uint32_t)(l * 45 / 100) << 16 | (uint32_t)(l * 80 / 100 + 20) << 8 | (uint32_t)nb;
}

// One triangle, a flat colour or a texture (which repeats), by pixel centres.
void triangle(const Vert& a, const Vert& b, const Vert& c, const Small* tex, uint32_t color) {
    const float area = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
    if (std::fabs(area) < 0.01f) return;
    int x0 = (int)std::floor(std::fmin(a.x, std::fmin(b.x, c.x))), x1 = (int)std::ceil(std::fmax(a.x, std::fmax(b.x, c.x)));
    int y0 = (int)std::floor(std::fmin(a.y, std::fmin(b.y, c.y))), y1 = (int)std::ceil(std::fmax(a.y, std::fmax(b.y, c.y)));
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > diorama::kW - 1) x1 = diorama::kW - 1;
    if (y1 > diorama::kH - 1) y1 = diorama::kH - 1;
    const float inv = 1.0f / area;
    // Half a small texel in from the triangle's own part of the texture.
    float s0 = 0, s1 = 0, t0 = 0, t1 = 0;
    if (tex != nullptr) {
        s0 = std::fmin(a.s, std::fmin(b.s, c.s)); s1 = std::fmax(a.s, std::fmax(b.s, c.s));
        t0 = std::fmin(a.t, std::fmin(b.t, c.t)); t1 = std::fmax(a.t, std::fmax(b.t, c.t));
        const float in = tex->shrink * 0.5f + 0.01f;
        if (s1 - s0 > in * 2) { s0 += in; s1 -= in; }
        if (t1 - t0 > in * 2) { t0 += in; t1 -= in; }
    }
    const float ux = (b.y - c.y) * inv, uy = (c.x - b.x) * inv, vx = (c.y - a.y) * inv, vy = (a.x - c.x) * inv;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        const float px = x + 0.5f - c.x, py = y + 0.5f - c.y;
        const float u = ux * px + uy * py, v = vx * px + vy * py, w = 1 - u - v;
        if (u < -0.02f || v < -0.02f || w < -0.02f) continue;
        // Inside the triangle for the texture: past its edge is another picture.
        const float cu = std::fmax(u, 0.0f), cv = std::fmax(v, 0.0f), cw = std::fmax(1 - cu - cv, 0.0f);
        const int at = y * diorama::kW + x;
        const int16_t d = (int16_t)((a.d * u + b.d * v + c.d * w) * 8);
        if (d < g_depth[at]) continue;
        uint32_t p = color;
        if (tex != nullptr) {
            int s = (int)std::floor(std::fmin(std::fmax(a.s * cu + b.s * cv + c.s * cw, s0), s1) / tex->shrink), t = (int)std::floor(std::fmin(std::fmax(a.t * cu + b.t * cv + c.t * cw, t0), t1) / tex->shrink);
            s %= tex->w; if (s < 0) s += tex->w;
            t %= tex->h; if (t < 0) t += tex->h;
            p = tex->px[(size_t)(t * tex->w + s)];
            if ((p >> 24) < 128) continue;
            if (g_water) p = wet(p);
        }
        g_depth[at] = d;
        g_back[at] = to565(p);
    }
}

void draw_tile(int tx, int tz) {
    const uint32_t cell = g_key.grid + (uint32_t)(tz * g_key.w + tx) * 2;
    if (!in_ram(cell, 2)) return;
    const int index = rd16le(cell) - 1;
    if (index < 0 || index >= 1024 || !in_ram(g_key.mesh + index * 4, 4)) return;
    uint32_t p = g_key.mesh + rd32(g_key.mesh + index * 4);
    if (!in_ram(p, 2048)) return;
    const float base = rd8(p + 4);
    const int texture = rd8(p + 6) & 0x7F, count = rd8(p + 7);
    p += 8;
    if (count > 32) return;
    Vert v[32];
    for (int i = 0; i < count; i++, p += 3) {
        view_point(g_view, tx * kTile + (int8_t)rd8(p), base + rd8(p + 1), tz * kTile + (int8_t)rd8(p + 2), &v[i].x, &v[i].y, &v[i].d);
        v[i].s = v[i].t = 0;
    }
    for (int part = 0; part < 32; part++) {
        const uint8_t flags = rd8(p++);
        if (flags & 0x20) p += 2;
        const bool two = flags & 0x40;
        const Small* tex = nullptr;
        uint32_t color = 0;
        if (flags & 0x80) {
            for (int i = 0; i < (two ? 4 : 3); i++, p += 3) {
                const int n = rd8(p);
                if (n < 32) { v[n].s = rd8(p + 1) * 2.0f; v[n].t = rd8(p + 2) * 2.0f; }
            }
            if (texture < (int)g_tex.size() && load_texture(g_tex[texture], rd32(kMainMap + 16), rd32(kMainMap + 20), texture, 1)) tex = &g_tex[texture];
            if (tex == nullptr) color = 0x808080;
        } else {
            color = (uint32_t)rd8(p) << 16 | (uint32_t)rd8(p + 1) << 8 | rd8(p + 2);
            p += 3;
        }
        // Flat black is where the level ends: a room's surroundings.
        // So is a flat glaring colour, out of the camera's reach.
        const int r = color >> 16 & 255, g = color >> 8 & 255, b = color & 255;
        const int most = r > g ? (r > b ? r : b) : (g > b ? g : b), least = r < g ? (r < b ? r : b) : (g < b ? g : b);
        const bool nothing = !(flags & 0x80) && (color == 0 || most - least > 150);
        for (int k = 0; k < (two ? 2 : 1); k++, p += 2) {
            const uint16_t t = rd16le(p);
            const int a = t >> 10 & 31, b = t >> 5 & 31, c = t & 31;
            if (!nothing && a < count && b < count && c < count && facing(v[a], v[b], v[c])) triangle(v[a], v[b], v[c], tex, color);
        }
        if (flags & 0x10) break;
    }
}

// The things that stand on the level as flat pictures: trees, fences, signs.
// They face the camera, their foot at the middle.
void draw_objects() {
    const int kinds = rd8(kMapState + 16);
    int n = 0;
    for (int i = 0; i < kinds && i < 16; i++) {
        const uint32_t meta = kMainMap + 0x3D98 + (uint32_t)i * 4;
        const int sprite = rd8(meta + 2), repeat = rd8(meta + 3);
        for (int k = 0; k < repeat && n < 256; k++, n++) {
            const uint32_t o = kCoreObjects + (uint32_t)n * 16;
            const uint8_t flags = rd8(o + 12);
            if (sprite >= (int)g_obj_tex.size()) continue;
            Small& t = g_obj_tex[sprite];
            const float grow = (float)(1 << (flags >> 2 & 3));
            if (!load_texture(t, rd32(kMainMap + 24), rd32(kMainMap + 28), sprite, grow)) continue;
            const float w = t.w * t.shrink * grow, h = t.h * t.shrink * grow;
            float x, y, d;
            view_point(g_view, rdf(o) + g_key.w * 16.0f - 16.0f, rdf(o + 4), rdf(o + 8) + g_key.h * 16.0f - 16.0f, &x, &y, &d);
            const float hw = w * g_view.scale / 2, up = h * g_view.scale;
            Vert v[4] = { { x - hw, y - up, d + 4, 0, 0 }, { x + hw, y - up, d + 4, w / grow, 0 },
                          { x + hw, y, d + 4, w / grow, h / grow }, { x - hw, y, d + 4, 0, h / grow } };
            for (Vert& q : v) { q.s = std::fmin(q.s, w / grow - 0.01f); q.t = std::fmin(q.t, h / grow - 0.01f); }
            triangle(v[0], v[1], v[2], &t, 0);
            triangle(v[0], v[2], v[3], &t, 0);
        }
    }
}

void begin() {
    const int place = rd8(kBaseMap);
    g_water = place == 9 || place == 17 || place == 21 || place == 35;      // the beach, the river's two levels, the pond
    g_view = View{};
    const float a = g_key.angle * 3.14159265f / 180.0f;
    g_view.cos_y = std::cos(a); g_view.sin_y = std::sin(a);
    // What there is to see, fitted into the picture.
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
    for (int z = 0; z < g_key.h; z++) for (int x = 0; x < g_key.w; x++) {
        const uint32_t cell = g_key.grid + (uint32_t)(z * g_key.w + x) * 2;
        const int index = in_ram(cell, 2) ? rd16le(cell) - 1 : -1;
        if (index < 0 || index >= 1024 || !in_ram(g_key.mesh + index * 4, 4)) continue;
        const uint32_t p = g_key.mesh + rd32(g_key.mesh + index * 4);
        if (!in_ram(p, 2048)) continue;
        const int count = rd8(p + 7);
        const uint32_t first = p + 8 + (uint32_t)count * 3;
        if ((rd8(first) & 0xB0) == 0x10 && rd8(first + 1) == 0 && rd8(first + 2) == 0 && rd8(first + 3) == 0) continue;   // flat black alone
        for (int i = 0; i < count && i < 32; i++) {
            const uint32_t v = p + 8 + (uint32_t)i * 3;
            float px, py;
            view_point(g_view, x * kTile + (int8_t)rd8(v), (float)(rd8(p + 4) + rd8(v + 1)), z * kTile + (int8_t)rd8(v + 2), &px, &py, nullptr);
            x0 = std::fmin(x0, px); x1 = std::fmax(x1, px); y0 = std::fmin(y0, py); y1 = std::fmax(y1, py);
        }
    }
    if (x1 <= x0 || y1 <= y0) { x0 = y0 = 0; x1 = y1 = 1; }
    const float sx = (diorama::kW - 2 * kMargin) / (x1 - x0), sy = (diorama::kH - 2 * kMargin) / (y1 - y0);
    g_view.scale = std::fmin(sx, sy);
    g_view.ox = diorama::kW / 2.0f - (x0 + x1) / 2 * g_view.scale;
    g_view.oy = diorama::kH / 2.0f - (y0 + y1) / 2 * g_view.scale;
    g_back.assign(diorama::kW * diorama::kH, 0);
    g_depth.assign(diorama::kW * diorama::kH, -32768);
    g_tex.assign(80, Small{});
    g_obj_tex.assign(64, Small{});
    g_org_x = rdf(kMapState) - kTile / 2;
    g_org_z = rdf(kMapState + 4) - kTile / 2;
    g_next = 0;
}

Key key_now() {
    Key k;
    if (!(rd16(kMapState + 18) & 1)) return k;
    k.mesh = rd32(kMainMap);
    k.grid = rd32(kMainMap + 0x24);
    k.w = rd8(kMainMap + 0x2E);
    k.h = rd8(kMainMap + 0x2F);
    k.level = rd8(kMapWithSeason);
    // To the nearest eighth of a turn: between them the view is still turning.
    const float a = rdf(kWorldAngleY);
    k.angle = a >= 0 && a <= 360 ? (int)(a + 0.5f) % 360 : 1;
    if (k.angle % 45 != 0 || !in_ram(k.mesh, 4) || !in_ram(k.grid, 4) || k.w < 2 || k.h < 2 || k.w > 64 || k.h > 64) k.level = -1;
    return k;
}

}   // namespace

bool diorama::update(const uint8_t* rdram, int tiles) {
    g_m = rdram;
    const Key now = key_now();
    if (now.level < 0) { g_working = false; g_settled = 0; return false; }
    if (!(now == g_key)) { g_key = now; g_working = false; g_settled = 0; return false; }
    if (g_working) {
        const int all = g_key.w * g_key.h;
        for (int n = 0; n < tiles && g_next < all; n++, g_next++) draw_tile(g_next % g_key.w, g_next / g_key.w);
        if (g_next < all) return false;
        draw_objects();
        g_working = false;
        g_front.swap(g_back);
        g_shown = g_key; g_shown_view = g_view; g_shown_org_x = g_org_x; g_shown_org_z = g_org_z;
        return true;
    }
    if (g_shown == g_key && !g_front.empty()) return false;
    // A level that just appeared is left to load for a moment.
    if (++g_settled < 3) return false;
    begin();
    g_working = true;
    return false;
}

const uint16_t* diorama::picture() { return g_front.empty() ? nullptr : g_front.data(); }
int diorama::level() { return g_front.empty() ? -1 : g_shown.level; }
float diorama::tile_size() { return kTile * g_shown_view.scale; }
void diorama::project(float x, float y, float z, float* px, float* py) {
    view_point(g_shown_view, x + g_shown_org_x, y, z + g_shown_org_z, px, py, nullptr);
}
void diorama::project_tile(float tx, float tz, float* px, float* py) {
    view_point(g_shown_view, tx * kTile, 0, tz * kTile, px, py, nullptr);
}
