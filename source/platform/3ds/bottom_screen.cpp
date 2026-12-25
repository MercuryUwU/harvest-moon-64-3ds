#include "bottom_screen.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "diorama.h"

// Addresses, structures and numbers: hm64-decomp (config/us/symbol_addrs.txt,
// src/game). RDRAM is in host-order words.
namespace {

using recomp3ds::panel::Canvas;
using recomp3ds::panel::text_width;

const uint8_t* g_m = nullptr;
Canvas g_to;
uint8_t rd8(uint32_t a) { return g_m[(a & 0x7FFFFF) ^ 3]; }
uint16_t rd16(uint32_t a) { return (uint16_t)(rd8(a) << 8 | rd8(a + 1)); }
uint32_t rd32(uint32_t a) { uint32_t v; memcpy(&v, g_m + (a & 0x7FFFFC), 4); return v; }
float rdf(uint32_t a) { const uint32_t v = rd32(a); float f; memcpy(&f, &v, 4); return f; }

// ---- The game's state.
constexpr uint32_t kPlayer = 0x80189060, kNpcs = 0x801FB9D0, kAffection = 0x801C3F90, kDog = 0x801886B0, kHorse = 0x8016FDD0,
    kChickens = 0x801C3BF0, kAnimals = 0x80170280, kFarmField = 0x8016F500;
constexpr int kNpcSize = 40, kPeople = 48, kFieldW = 20, kFieldH = 24;
enum Season { Spring = 1, Summer, Fall, Winter };
int season() { return rd8(0x80182DB1); }
int day() { return rd8(0x80158260); }
int weekday() { return rd8(0x801FAD90); }
int hour() { return rd8(0x801FB5CA); }
int minute() { return rd8(0x8017027F); }
int year() { return rd8(0x801F6F30); }
int weather() { return rd8(0x802373A9); }
int forecast() { return rd8(0x80205238); }
int place() { return rd8(0x80170458); }          // the level, whatever the season
unsigned gold() { return (unsigned)rd32(0x801FD60C); }

// A game is under way: the title's demo has a calendar too, but the ranch has no name.
bool playing() {
    const int farm = rd8(0x8021E6D2);
    return farm != 0 && farm != 0xFF && season() >= 1 && season() <= 4 && day() >= 1 && day() <= 30 && weekday() <= 6 && hour() <= 24 && minute() <= 59;
}

// A name the player gave, in the game's own letters.
void name_at(uint32_t a, char* out) {
    static const char kSigns[] = "1234567890?!-  ,./";
    int n = 0;
    for (int i = 0; i < 6; i++) {
        const uint8_t c = rd8(a + (uint32_t)i);
        if (c >= 0xAC && c <= 0xC5) out[n++] = (char)('A' + c - 0xAC);
        else if (c >= 0xC6 && c <= 0xDF) out[n++] = (char)('a' + c - 0xC6);
        else if (c >= 0xE0 && c <= 0xF1) out[n++] = kSigns[c - 0xE0];
        else if (c == 0xFF || c == 0) break;
        else out[n++] = ' ';
    }
    while (n > 0 && out[n - 1] == ' ') n--;
    out[n] = '\0';
}

const char* const kSeasons[] = { "", "Spring", "Summer", "Fall", "Winter" };
const char* const kDays[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
const char* weather_name(int w) { return w == 1 ? "Sunny" : w == 2 ? "Rain" : w == 3 ? "Snow" : w == 5 ? "Typhoon" : "Cloudy"; }

// The levels by their first number (assetIndices/maps.h); the valley page's node each belongs to.
enum Node { NFarm, NRoad, NVillage, NUpper, NSquare, NTrack, NRanch, NBeach, NVineyard, NMountain, NMountain2, NSummit, NMoon, NPond, NCave, kNodes };
struct Place { uint8_t map; const char* name; Node node; };
const Place kPlaces[] = {
    { 82, "Farm", NFarm }, { 86, "Greenhouse", NFarm }, { 87, "Home", NFarm }, { 88, "Barn", NFarm }, { 89, "Chicken coop", NFarm }, { 90, "Kitchen", NFarm }, { 91, "Bathroom", NFarm },
    { 78, "Road", NRoad }, { 41, "Village", NVillage }, { 40, "Bakery", NVillage }, { 39, "Elli's room", NVillage }, { 50, "Flower shop", NVillage }, { 49, "Popuri's room", NVillage },
    { 51, "Church", NVillage }, { 52, "Souvenir shop", NVillage }, { 57, "Rick's shop", NVillage }, { 59, "Tavern", NVillage },
    { 45, "Upper village", NUpper }, { 60, "Library", NUpper }, { 62, "Mayor's house", NUpper }, { 61, "Maria's room", NUpper }, { 58, "Midwife's house", NUpper },
    { 64, "Potion shop", NUpper }, { 63, "Potion shop", NUpper }, { 53, "Square", NSquare }, { 13, "Race track", NTrack },
    { 0, "Green Ranch", NRanch }, { 4, "Ann's room", NRanch }, { 5, "Ranch barn", NRanch }, { 6, "Ranch store", NRanch }, { 7, "Ranch house", NRanch }, { 9, "Beach", NBeach },
    { 71, "Vineyard", NVineyard }, { 75, "Vineyard house", NVineyard }, { 70, "Karen's room", NVineyard }, { 76, "Wine cellar", NVineyard }, { 77, "Wine cellar", NVineyard },
    { 17, "Mountain", NMountain }, { 21, "Upper mountain", NMountain2 }, { 33, "Carpenters", NMountain2 }, { 25, "Summit", NSummit }, { 29, "Moon Mountain", NMoon }, { 34, "Dumpling house", NMoon },
    { 35, "Pond", NPond }, { 67, "Cave", NCave }, { 66, "Sprites' cave", NCave }, { 68, "Mine", NCave }, { 69, "Mine", NCave },
};
const Place* place_of(int map) {
    for (const Place& p : kPlaces) if (p.map == map) return &p;
    return nullptr;
}

const char* const kNames[kPeople] = {
    "Maria", "Popuri", "Elli", "Ann", "Karen", "Baby", "Harris", "Gray", "Jeff", "Cliff", "Kai", "Mayor", "Mayor's wife", "Lillia", "Basil", "Ellen",
    "Doug", "Gotz", "Sasha", "Potion dealer", "Kent", "Stu", "Midwife", "May", "Rick", "Pastor", "Shipper", "Saibara", "Duke", "Greg", "Carpenter", "Carpenter",
    "Carpenter", "Sprite", "Sprite", "Sprite", "Sydney", "Barley", "Mrs. Mana", "John", "Judge", "Baby", "Baby", "Baby", "Baby", "Baby", "Bug fan", "",
};
const uint32_t kGirl[5] = { 0x4F9BFF, 0xFF7AC0, 0xFFB347, 0xFF5B45, 0xB57BFF };
// What each likes most: the game's own gift dialogues, by how far they raise her affection.
const char* const kLikes[5] = { "cabbage", "strawberry", "egg, milk", "potato", "strawberry" };

// ---- The field's squares (fieldObjects.h): a crop's stages come in pairs, dry
// and watered, then ripe (dry, watered) and dead.
struct Crop { uint8_t first, dead; const char* name; uint32_t color; };
const Crop kCrops[] = {
    { 8, 18, "Turnip", 0xF4F0F8 }, { 19, 33, "Potato", 0xD9A85A }, { 34, 50, "Eggplant", 0x7A3FA0 }, { 51, 67, "Cabbage", 0xA8E06A }, { 68, 82, "Strawberry", 0xFF3355 },
    { 83, 103, "Tomato", 0xFF4A28 }, { 104, 132, "Corn", 0xFFD83A }, { 144, 158, "Moondrop", 0xFFF08A }, { 159, 177, "Pink cat mint", 0xFF9AD0 }, { 178, 196, "Blue mist", 0x6AA8FF },
};
enum class Ground { Nothing, Tilled, Wet, Rock, Weed, Wood, Dead, Growing, Dry, Ripe, Grass, Find };
Ground ground(uint8_t t, uint32_t* color) {
    *color = 0;
    if (t < 2) return Ground::Nothing;
    if (t == 2) return Ground::Tilled;
    if (t == 3) return Ground::Wet;
    if (t == 4 || (t >= 196 && t <= 199)) return Ground::Rock;
    if (t == 5) return Ground::Weed;
    if (t == 6 || t == 7 || (t >= 200 && t <= 203)) return Ground::Wood;
    if (t >= 133 && t <= 143) return Ground::Grass;
    if (t >= 204 && t <= 213) return Ground::Find;
    for (const Crop& c : kCrops) {
        if (t < c.first || t > c.dead) continue;
        *color = c.color;
        if (t == c.dead) return Ground::Dead;
        if (t >= c.dead - 2) return Ground::Ripe;
        return (t - c.first) % 2 == 0 ? Ground::Dry : Ground::Growing;
    }
    return Ground::Nothing;
}
struct Field { uint8_t map; uint32_t at; };
const Field kFields[] = {
    { 82, kFarmField }, { 86, 0x80182BA8 }, { 17, 0x80182FD8 }, { 21, 0x80189868 }, { 25, 0x8013D258 }, { 29, 0x8016FBF0 }, { 35, 0x8016FE08 }, { 67, 0x8016F8F8 }, { 68, 0x80170468 }, { 0, 0x801C3FC0 },
};
uint32_t field_of(int map) {
    for (const Field& f : kFields) if (f.map == map) return f.at;
    return 0;
}

// ---- Drawing.
constexpr uint32_t kWhite = 0xFFFFFF, kPale = 0xD8DCC8, kDark = 0x101408, kGold = 0xFFD94D, kGood = 0x8CF06A, kBad = 0xFF8A70;
constexpr int kLine = 17;               // the small letters' height

uint16_t pack(uint32_t c) { return (uint16_t)((c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x001F)); }
void dot(int x, int y, uint32_t c) { if ((unsigned)x < (unsigned)g_to.w && (unsigned)y < (unsigned)g_to.h) g_to.px[y * g_to.w + x] = pack(c); }
void box(int x, int y, int w, int h, uint32_t c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) dot(x + i, y + j, c); }
void disc(float cx, float cy, float r, uint32_t c) {
    for (int y = (int)(cy - r); y <= (int)(cy + r + 1); y++) for (int x = (int)(cx - r); x <= (int)(cx + r + 1); x++) {
        const float dx = x - cx, dy = y - cy;
        if (dx * dx + dy * dy <= r * r) dot(x, y, c);
    }
}
void line(float x0, float y0, float x1, float y1, float r, uint32_t c) {
    const float d = std::sqrt((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
    const int n = (int)d + 1;
    for (int i = 0; i <= n; i++) disc(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, r, c);
}
enum class At { Left, Centre, Right };
int text(int x, int y, uint32_t c, const char* s, bool small = true, At at = At::Left) {
    const int w = text_width(s, small);
    if (at == At::Centre) x -= w / 2;
    if (at == At::Right) x -= w;
    recomp3ds::panel::canvas_text(g_to, x + 1, y + 1, 400, kDark, s, small);
    recomp3ds::panel::canvas_text(g_to, x, y, 400, c, s, small);
    return x + w;
}
void heart(int x, int y, uint32_t c) {
    static const char* const kShape[7] = { ".##.##.", "#######", "#######", "#######", ".#####.", "..###..", "...#..." };
    for (int j = 0; j < 7; j++) for (int i = 0; i < 7; i++) if (kShape[j][i] == '#') dot(x + i, y + j, c);
}
void hearts(int x, int y, int affection) {
    for (int i = 0; i < 5; i++) heart(x + i * 9, y, affection >= (i + 1) * 51 ? 0xFF4668 : affection >= i * 51 + 26 ? 0xB04458 : 0x47503A);
}
void bar(int x, int y, int w, int h, int v, int max, uint32_t c) {
    box(x - 1, y - 1, w + 2, h + 2, kDark);
    box(x, y, w, h, 0x3A4030);
    if (max > 0) box(x, y, v >= max ? w : w * v / max, h, c);
}
uint32_t mix(uint32_t a, uint32_t b, int t, int n) {
    uint32_t o = 0;
    for (int s = 16; s >= 0; s -= 8) {
        const int p = (int)(a >> s & 255), q = (int)(b >> s & 255);
        o |= (uint32_t)(p + (q - p) * t / n) << s;
    }
    return o;
}
// The page's paper: the season's colour, darker at night.
void paper(int of_season = 0) {
    if (of_season == 0) of_season = season();
    static const uint32_t kTop[] = { 0, 0x35503A, 0x24505A, 0x5A3C22, 0x3A4A62 };
    const int h = hour();
    const bool night = h >= 18 || h < 6;
    const uint32_t top = night ? mix(kTop[of_season], 0x0C1230, 5, 8) : kTop[of_season], bottom = mix(top, 0x0A0C0A, 5, 8);
    for (int y = 0; y < g_to.h; y++) {
        const uint16_t c = pack(mix(top, bottom, y, g_to.h));
        for (int x = 0; x < g_to.w; x++) g_to.px[y * g_to.w + x] = c;
    }
}

// ---- The map: the place itself, and what is on it.
void diamond(float cx, float cy, float w, float h, uint32_t c) {
    for (int y = (int)std::ceil(cy - h); y <= (int)(cy + h); y++) {
        const float half = w * (1 - std::fabs(y - cy) / h);
        for (int x = (int)std::ceil(cx - half); x <= (int)(cx + half); x++) dot(x, y, c);
    }
}
struct FieldCount { int dry = 0, ripe = 0, growing = 0, finds = 0; };
FieldCount count_field(uint32_t at) {
    FieldCount n;
    uint32_t c;
    for (int i = 0; at != 0 && i < kFieldW * kFieldH; i++) switch (ground(rd8(at + (uint32_t)i), &c)) {
        case Ground::Dry: n.dry++; break;
        case Ground::Growing: n.growing++; break;
        case Ground::Ripe: n.ripe++; break;
        case Ground::Find: n.finds++; break;
        default: break;
    }
    return n;
}
void draw_field(uint32_t at) {
    // Where the field's first square is on the level's grid (MainMap::groundObjects).
    const int x0 = rd8(0x8013DC40 + 0x4058 + 12), z0 = rd8(0x8013DC40 + 0x4058 + 13);
    const float w = diorama::tile_size() * 0.7071f, h = w * 0.7071f, r = std::fmax(1.2f, diorama::tile_size() * 0.22f);
    for (int z = 0; z < kFieldH; z++) for (int x = 0; x < kFieldW; x++) {
        uint32_t color;
        const Ground g = ground(rd8(at + (uint32_t)(z * kFieldW + x)), &color);
        if (g == Ground::Nothing) continue;
        float px, py;
        diorama::project_tile((float)(x0 + x), (float)(z0 + z), &px, &py);
        switch (g) {
            case Ground::Tilled: case Ground::Dry: diamond(px, py, w, h, 0x9A6636); break;
            case Ground::Wet: case Ground::Growing: case Ground::Ripe: case Ground::Dead: diamond(px, py, w, h, 0x5C3A20); break;
            case Ground::Grass: diamond(px, py, w, h, 0x3F8F2C); break;
            case Ground::Rock: disc(px, py, r, 0xB4B4B0); break;
            case Ground::Weed: disc(px, py, r, 0x2F7F28); break;
            case Ground::Wood: disc(px, py, r, 0x6A4424); break;
            case Ground::Find: disc(px, py, r + 1.5f, kDark); disc(px, py, r + 0.7f, kGold); break;
            default: break;
        }
        if (g == Ground::Dry || g == Ground::Growing) disc(px, py - 1, r * 0.8f, 0x5CD040);
        if (g == Ground::Ripe) disc(px, py - 1, r * 1.3f, color);
        if (g == Ground::Dead) disc(px, py - 1, r * 0.8f, 0x80705A);
    }
}

struct Label { int x0, y0, x1, y1; };
Label g_labels[24];
int g_label_count = 0;
void label(float x, float y, uint32_t c, const char* s) {
    const int w = text_width(s, true);
    Label l = { (int)x - w / 2, (int)y - 21, (int)x - w / 2 + w, (int)y - 7 };
    if (l.x0 < 2) { l.x1 += 2 - l.x0; l.x0 = 2; }
    if (l.x1 > g_to.w - 2) { l.x0 -= l.x1 - (g_to.w - 2); l.x1 = g_to.w - 2; }
    for (int i = 0; i < g_label_count; i++) {
        const Label& o = g_labels[i];
        if (l.x0 < o.x1 && o.x0 < l.x1 && l.y0 < o.y1 && o.y0 < l.y1) return;
    }
    if (g_label_count < 24) g_labels[g_label_count++] = l;
    text(l.x0, l.y0, c, s);
}
void keep_free(int x, int y, int w, int h) { if (g_label_count < 24) g_labels[g_label_count++] = { x, y, x + w, y + h }; }
void spot(uint32_t at, uint32_t c, float r, const char* name) {
    float x, y;
    diorama::project(rdf(at), rdf(at + 4), rdf(at + 8), &x, &y);
    disc(x, y, r + 1.3f, kDark);
    disc(x, y, r, c);
    if (name != nullptr && name[0] != '\0') label(x, y, kWhite, name);
}

const char* const kTools[] = {
    "", "Sickle", "Hoe", "Ax", "Hammer", "Watering can", "Milker", "Bell", "Brush", "Clippers", "Turnip seeds", "Potato seeds", "Cabbage seeds", "Tomato seeds", "Corn seeds",
    "Eggplant seeds", "Strawberry seeds", "Moondrop seeds", "Cat mint seeds", "Blue mist seeds", "Chicken feed", "Ball", "Feeding bottle", "", "Fishing pole", "Miracle potion",
    "Cow medicine", "Grass seeds", "Blue feather", "Empty bottle",
};
// "Turnip seeds 12", "Silver hoe".
void tool_text(int tool, char* s, size_t size) {
    static const uint32_t kSeeds[] = { 0x801FC154, 0x80204DF4, 0x8018A725, 0x8013DC2C, 0x801FAD91, 0x80237458, 0x802373E8, 0x801C3F70, 0x80205636, 0x802373A8 };
    if (tool < 1 || tool > 29) { s[0] = '\0'; return; }
    if (tool <= 5) {
        const int level = rd8(kPlayer + 0x1F + (uint32_t)tool - 1);
        char low[16];
        snprintf(low, sizeof(low), "%s", kTools[tool]);
        if (level > 0) low[0] = (char)(low[0] | 0x20);
        snprintf(s, size, "%s%s", level == 0 ? "" : level == 1 ? "Silver " : "Gold ", low);
    } else if (tool >= 10 && tool <= 19) snprintf(s, size, "%s %d", kTools[tool], rd8(kSeeds[tool - 10]));
    else if (tool == 27) snprintf(s, size, "%s %d", kTools[tool], rd8(0x801C3E28));
    else if (tool == 20) snprintf(s, size, "%s %d", kTools[tool], rd16(0x80237410));
    else snprintf(s, size, "%s", kTools[tool]);
    if (tool == 5) { const size_t l = strlen(s); snprintf(s + l, size - l, " %d", rd8(0x8016FBCD)); }   // its water
}

void time_text(char* s, size_t size) {
    const int h = hour() % 24;
    snprintf(s, size, "%s %d:%02d %s", kDays[weekday()], h % 12 == 0 ? 12 : h % 12, minute(), h < 12 ? "AM" : "PM");
}

// A line over the place: what is under it is dimmed first, so that it is read over anything.
const uint16_t* g_place = nullptr;      // the place's own dots, 0 where it has none

void note(int x, int y, uint32_t c, const char* s, bool small = true, At at = At::Left) {
    if (s[0] == '\0') return;
    const int w = text_width(s, small) + 6, h = small ? kLine : 21;
    const int left = (at == At::Right ? x - w + 6 : x) - 3;
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        const int px = left + i, py = y + j;
        if ((unsigned)px >= (unsigned)g_to.w || (unsigned)py >= (unsigned)g_to.h) continue;
        uint16_t& p = g_to.px[py * g_to.w + px];
        if (g_place[py * g_to.w + px] != 0) p = (uint16_t)((p >> 2) & 0x39E7);   // a quarter as bright
    }
    text(x, y, c, s, small, at);
}

void draw_map(bool blink) {
    char s[64];
    paper();
    const uint16_t* pic = diorama::picture();
    const int here = place();
    const Place* p = place_of(here);
    const int level = diorama::level();
    const bool shown = pic != nullptr && level >= here && level <= here + 3;
    if (shown) for (int i = 0; i < g_to.w * g_to.h; i++) if (pic[i] != 0) g_to.px[i] = pic[i];
    g_label_count = 0;
    keep_free(0, 0, 96, 40); keep_free(224, 0, 96, 40); keep_free(0, 164, 116, 40); keep_free(210, 164, 110, 40);
    const uint32_t field = field_of(here);
    if (shown) {
        if (field != 0) draw_field(field);
        char name[8];
        for (int i = 0; i < 8; i++) {
            const uint32_t a = kAnimals + (uint32_t)i * 48;
            if ((rd16(a + 0x2C) & 1) && rd8(a + 0x1A) == here) { name_at(a + 1, name); spot(a + 8, rd8(a + 0x1F) >= 4 ? 0xF4F0E0 : 0xC09060, 2.5f, name); }
        }
        for (int i = 0; i < 12; i++) {
            const uint32_t a = kChickens + (uint32_t)i * 36;
            if ((rd16(a + 0x20) & 1) && rd8(a + 0x16) == here && rd8(a + 0x1C) != 0) spot(a + 8, 0xFFF4C0, 1.8f, nullptr);
        }
        if ((rd16(kHorse + 0x20) & 1) && rd8(kHorse + 0x16) == here) { name_at(kHorse + 1, name); spot(kHorse + 8, 0x9A5A30, 3, name); }
        if ((rd16(kDog + 0x1E) & 1) && rd8(kDog + 0x16) == here) { name_at(kDog + 1, name); spot(kDog + 8, 0xE8C080, 2.5f, name); }
        for (int i = 0; i < kPeople; i++) {
            const uint32_t a = kNpcs + (uint32_t)i * kNpcSize;
            // NPC_ACTIVE and NPC_ENTITY_LOADED: someone who is really there.
            if ((rd16(a + 38) & 5) != 5 || rd8(a + 28) != here) continue;
            spot(a + 12, i < 5 ? kGirl[i] : 0x7FD6E8, 3, kNames[i]);
        }
        // The player: a pin over the spot, so that it is seen over anything.
        float x, y;
        diorama::project(rdf(kPlayer + 0x48), rdf(kPlayer + 0x4C), rdf(kPlayer + 0x50), &x, &y);
        const int up = blink ? 2 : 0;
        for (int i = 0; i < 9; i++) { const float w = (9 - i) * 0.62f; box((int)(x - w - 1), (int)y - i - 1 - up, (int)(w * 2) + 3, 1, kDark); }
        disc(x, y - 11 - up, 6.4f, kDark);
        for (int i = 0; i < 7; i++) { const float w = i * 0.62f; box((int)(x - w), (int)y - 2 - i - up, (int)(w * 2) + 1, 1, 0xFF3A30); }
        disc(x, y - 11 - up, 5.2f, 0xFF3A30);
        disc(x, y - 11 - up, 2.2f, kWhite);
    }
    // The corners, which most places leave free.
    static const uint16_t none[320 * 204] = {};
    g_place = shown ? pic : none;
    snprintf(s, sizeof(s), "%s %d", kSeasons[season()], day());
    note(6, 2, kWhite, s, false);
    time_text(s, sizeof(s));
    note(6, 22, kPale, s);
    snprintf(s, sizeof(s), "%u G", gold());
    note(314, 2, kGold, s, false, At::Right);
    snprintf(s, sizeof(s), "%s", weather_name(weather()));
    note(314, 22, kPale, s, true, At::Right);
    const FieldCount n = count_field(field);
    s[0] = '\0';
    if (n.dry + n.ripe + n.growing > 0) snprintf(s, sizeof(s), "%d dry, %d ripe", n.dry, n.ripe);
    else if (n.finds > 0) snprintf(s, sizeof(s), "%d wild %s", n.finds, n.finds == 1 ? "find" : "finds");
    const int up = s[0] != '\0' ? kLine : 0;
    note(6, 182 - up, kWhite, p != nullptr ? p->name : "", false);
    if (up != 0) note(6, 185, n.dry > 0 ? kGold : kPale, s);
    tool_text(rd8(kPlayer + 0x1D), s, sizeof(s));
    note(314, 170, kWhite, s[0] != '\0' ? s : "No tool", true, At::Right);
    const int stamina = rd8(kPlayer), most = rd8(0x8020563F);
    bar(234, 190, 80, 7, stamina, most, stamina * 4 <= most ? 0xF05038 : 0x74D048);
}

// ---- The people: the valley and who is where.
struct Way { Node a, b; };

void draw_people(bool blink) {
    paper();
    char s[64];
    // The valley, in the game's own connections (levelInteractions.c).
    static const Way kWays[] = { { NFarm, NRoad }, { NRoad, NMountain }, { NRoad, NRanch }, { NRoad, NVillage }, { NRoad, NVineyard }, { NVillage, NUpper }, { NVillage, NSquare },
                                 { NSquare, NTrack }, { NRanch, NBeach }, { NMountain, NMountain2 }, { NMountain, NSummit }, { NMountain2, NPond }, { NMountain2, NMoon }, { NMountain2, NCave } };
    // Each name where no path runs, by its middle from the spot.
    struct Spot { int16_t x, y; const char* name; int8_t dx, dy; };
    static const Spot kAt[kNodes] = {
        { 30, 70, "Farm", 0, 5 }, { 110, 70, "Road", 20, -19 }, { 178, 70, "Village", -8, 5 }, { 250, 54, "Upper village", 0, -21 }, { 236, 94, "Square", 0, 5 }, { 296, 94, "Track", 0, 5 },
        { 82, 101, "Ranch", 0, 5 }, { 26, 101, "Beach", 0, 5 }, { 158, 101, "Vineyard", 0, 5 }, { 110, 42, "Mountain", 38, -5 }, { 66, 30, "Upper Mt.", 0, -23 }, { 190, 26, "Summit", 32, -9 },
        { 120, 13, "Moon Mt.", 38, -9 }, { 18, 45, "Pond", 0, 4 }, { 18, 18, "Cave", 0, -19 },
    };
    for (const Way& w : kWays) line(kAt[w.a].x, kAt[w.a].y, kAt[w.b].x, kAt[w.b].y, 2.6f, 0x20281A);
    for (const Way& w : kWays) line(kAt[w.a].x, kAt[w.a].y, kAt[w.b].x, kAt[w.b].y, 1.3f, 0xC8AE78);
    const Place* here = place_of(place());
    int seen[kNodes] = {};
    for (int i = 0; i < kNodes; i++) {
        const bool me = here != nullptr && here->node == i;
        disc(kAt[i].x, kAt[i].y, 6.2f, kDark);
        disc(kAt[i].x, kAt[i].y, 5, me ? (blink ? 0xFF3A30 : 0xFFB0A0) : 0x86A85C);
        const int w = text_width(kAt[i].name, true);
        int x = kAt[i].x + kAt[i].dx;
        if (x - w / 2 < 3) x = 3 + w / 2;
        if (x + w / 2 > 317) x = 317 - w / 2;
        text(x, kAt[i].y + kAt[i].dy, me ? kWhite : kPale, kAt[i].name, true, At::Centre);
    }
    for (int i = 0; i < 5; i++) {
        const uint32_t a = kNpcs + (uint32_t)i * kNpcSize;
        const bool about = rd16(a + 38) & 1;
        const Place* p = about ? place_of(rd8(a + 28)) : nullptr;
        if (p != nullptr) {
            const int x = kAt[p->node].x + 9 + seen[p->node] * 9, y = kAt[p->node].y - 4;
            seen[p->node]++;
            disc(x, y, 4.6f, kDark);
            disc(x, y, 3.6f, kGirl[i]);
        }
        const int y = 124 + i * 16;
        disc(10, y + 8, 4.6f, kDark);
        disc(10, y + 8, 3.6f, kGirl[i]);
        text(20, y, kWhite, kNames[i]);
        hearts(66, y + 5, rd8(kAffection + (uint32_t)i));
        text(118, y, p != nullptr ? kPale : 0x8A9080, p != nullptr ? p->name : "Not around");
        snprintf(s, sizeof(s), "%s", kLikes[i]);
        text(314, y, kGold, s, true, At::Right);
    }
}

// ---- The bag.
struct Item { uint8_t id; const char* name; };
const Item kItems[] = {
    { 1, "Weed" }, { 2, "Rock" }, { 3, "Log" }, { 4, "Moondrop" }, { 5, "Cat mint" }, { 6, "Blue mist" }, { 7, "Cake" }, { 8, "Pie" }, { 9, "Cookies" }, { 13, "Turnip" }, { 14, "Potato" },
    { 15, "Cabbage" }, { 16, "Tomato" }, { 17, "Corn" }, { 18, "Eggplant" }, { 19, "Strawberry" }, { 20, "Egg" }, { 21, "Small milk" }, { 22, "Medium milk" }, { 23, "Large milk" },
    { 24, "Golden milk" }, { 25, "Wool" }, { 26, "Fine wool" }, { 27, "Wild grapes" }, { 28, "Veryberry" }, { 29, "Tropical fruit" }, { 30, "Walnut" }, { 31, "Mushroom" },
    { 32, "Bad mushroom" }, { 33, "Book" }, { 34, "Moon berry" }, { 35, "Medicinal herb" }, { 36, "Edible herb" }, { 37, "Small fish" }, { 38, "Medium fish" }, { 39, "Large fish" },
    { 40, "Dumpling" }, { 41, "Cotton candy" }, { 42, "Fried octopus" }, { 43, "Roasted corn" }, { 44, "Candy" }, { 45, "Chocolate" }, { 46, "Iron ore" }, { 47, "Blue rock" },
    { 48, "Rare metal" }, { 49, "Moonlight stone" }, { 50, "Pontana root" }, { 57, "Fodder" }, { 80, "Rice cake" }, { 81, "Bread" }, { 82, "Eggs" }, { 87, "Power nut" },
};
const char* item_name(int id) {
    for (const Item& i : kItems) if (i.id == id) return i.name;
    return "Something";
}
void head(int x, int y, const char* s) { text(x, y, kGold, s); box(x, y + 17, 96, 1, 0x8A7A48); }

void draw_bag() {
    paper();
    char s[48];
    constexpr int kA = 6, kB = 116, kC = 220;
    head(kA, 3, "Tools");
    int y = 23;
    for (int i = -1; i < 8; i++) {
        const int t = rd8(kPlayer + (i < 0 ? 0x1D : 0x15 + (uint32_t)i));
        if (t == 0) continue;
        tool_text(t, s, sizeof(s));
        if (i < 0) box(kA - 4, y + 3, 3, 12, 0xFF3A30);     // in hand
        text(kA, y, i < 0 ? kWhite : kPale, s);
        y += 17;
    }
    if (y == 23) text(kA, y, kPale, "None");
    head(kB, 3, "Items");
    y = 23;
    if (rd8(kPlayer + 0x2C) != 0) {                         // in hand
        box(kB - 4, y + 3, 3, 12, 0xFF3A30);
        text(kB, y, kWhite, item_name(rd8(kPlayer + 0x2C)));
        y += 17;
    }
    for (int i = 0; i < 8; i++) {
        const int it = rd8(kPlayer + 0x24 + (uint32_t)i);
        if (it == 0) continue;
        text(kB, y, kPale, item_name(it));
        y += 17;
    }
    if (y == 23) text(kB, y, kPale, "Empty");
    head(kC, 3, "Farm");
    int cows = 0, sheep = 0, hens = 0;
    for (int i = 0; i < 8; i++) {
        const uint32_t a = kAnimals + (uint32_t)i * 48;
        if (rd16(a + 0x2C) & 1) (rd8(a + 0x1F) >= 4 ? sheep : cows)++;
    }
    for (int i = 0; i < 12; i++) if ((rd16(kChickens + (uint32_t)i * 36 + 0x20) & 1) && rd8(kChickens + (uint32_t)i * 36 + 0x1C) != 0) hens++;
    y = 23;
    auto row = [&](const char* name, int v) {
        text(kC, y, kPale, name);
        snprintf(s, sizeof(s), "%d", v);
        text(314, y, kWhite, s, true, At::Right);
        y += 17;
    };
    row("Lumber", rd16(0x80189E50));
    row("Fodder", rd16(0x80180714));
    row("Chicken feed", rd16(0x80237410));
    row("Cows", cows);
    row("Sheep", sheep);
    row("Chickens", hens);
    const FieldCount n = count_field(kFarmField);
    row("Crops growing", n.dry + n.growing);
    row("Need water", n.dry);
    row("Ripe", n.ripe);
    if (rd16(kDog + 0x1E) & 1) {
        name_at(kDog + 1, s);
        text(kA, 183, kPale, s[0] != '\0' ? s : "Dog");
        hearts(54, 188, rd8(kDog));
    }
    if (rd16(kHorse + 0x20) & 1) {
        name_at(kHorse + 1, s);
        text(kB, 183, kPale, s[0] != '\0' ? s : "Horse");
        hearts(164, 188, rd8(kHorse));
    }
}

// ---- The calendar: a season at a time, a tapped day in words under it.
struct Festival { uint8_t season, day; const char* name; };
const Festival kFestivals[] = {
    { Spring, 1, "New Year" }, { Spring, 8, "Sowing Festival" }, { Spring, 17, "Horse race" }, { Spring, 23, "Flower Festival" }, { Summer, 1, "Fireworks" }, { Summer, 9, "Vegetable Festival" },
    { Summer, 17, "Firefly Festival" }, { Summer, 24, "Sea Festival" }, { Fall, 4, "Cow Festival" }, { Fall, 12, "Harvest Festival" }, { Fall, 20, "Egg Festival" }, { Fall, 28, "Horse race" },
    { Winter, 10, "Thanksgiving" }, { Winter, 19, "Dog race" }, { Winter, 24, "Starry Night" }, { Winter, 27, "Spirit Festival" }, { Winter, 30, "New Year's Eve" },
};
// The birthdays (game.c, where the day's dialogue is set), the girls' in their own order.
struct Birthday { uint8_t season, day; };
const Birthday kBirthdays[5] = { { Winter, 11 }, { Spring, 22 }, { Fall, 1 }, { Summer, 14 }, { Winter, 29 } };
constexpr uint32_t kMyColor = 0x7FE0FF;

int g_look = 0;                 // the season looked at, 0: the game's own
int g_picked = 0;               // the day tapped, 0: today, or none in another season

int looked() { return g_look == 0 ? season() : g_look; }
// Every month has 30 days, so the week carries on by two days a season.
int weekday_of(int in_season, int on_day) {
    const int from_now = (in_season - season()) * 30 + on_day - day();
    return ((weekday() + from_now) % 7 + 7) % 7;
}
const char* festival_on(int in_season, int on_day) {
    for (const Festival& f : kFestivals) if (f.season == in_season && f.day == on_day) return f.name;
    return nullptr;
}
int girl_born_on(int in_season, int on_day) {
    for (int i = 0; i < 5; i++) if (kBirthdays[i].season == in_season && kBirthdays[i].day == on_day) return i;
    return -1;
}
bool my_birthday(int in_season, int on_day) { return rd8(0x80204BEA) == in_season && on_day == 25; }
bool baby_birthday(int in_season, int on_day) { return rd8(0x8018A060) == in_season && rd8(0x801C3F84) == on_day; }

// What a day holds, in words; false for an ordinary day.
bool day_text(int in_season, int on_day, char* s, size_t size) {
    s[0] = '\0';
    const auto add = [&](const char* what) {
        const size_t l = strlen(s);
        snprintf(s + l, size - l, "%s%s", l != 0 ? ", " : "", what);
    };
    char one[64];
    if (const char* f = festival_on(in_season, on_day)) add(f);
    const int girl = girl_born_on(in_season, on_day);
    if (girl >= 0) { snprintf(one, sizeof(one), "%s's birthday: likes %s", kNames[girl], kLikes[girl]); add(one); }
    if (my_birthday(in_season, on_day)) add("Your birthday");
    if (baby_birthday(in_season, on_day)) add("Your child's birthday");
    return s[0] != '\0';
}
void away_text(int days, char* s, size_t size) {
    if (days == 0) snprintf(s, size, "Today");
    else if (days == 1) snprintf(s, size, "Tomorrow");
    else snprintf(s, size, "in %d days", days);
}

constexpr int kCellW = 45, kCellH = 20, kGridX = 3, kGridY = 39;

void draw_calendar() {
    char s[96], what[96];
    const int in = looked();
    paper(in);
    snprintf(s, sizeof(s), "%s, year %d", kSeasons[in], year());
    text(160, 1, kWhite, s, false, At::Centre);
    text(10, 1, kGold, "<", false);
    text(310, 1, kGold, ">", false, At::Right);
    for (int d = 0; d < 7; d++) text(kGridX + d * kCellW + kCellW / 2, 21, d == 0 ? kBad : d == 6 ? 0x8FC8FF : kPale, kDays[d], true, At::Centre);
    const int first = weekday_of(in, 1);
    const int today = in == season() ? day() : 0, picked = g_picked != 0 ? g_picked : today;
    for (int d = 1; d <= 30; d++) {
        const int at = first + d - 1, x = kGridX + at % 7 * kCellW, y = kGridY + at / 7 * kCellH;
        const bool festival = festival_on(in, d) != nullptr;
        const int girl = girl_born_on(in, d);
        if (d == picked) box(x, y, kCellW - 1, kCellH - 1, kWhite);
        const int edge = d == picked ? 1 : 0;
        const uint32_t cell = d == today ? 0xB8342C : festival ? 0x9A6A12 : 0x1C2A20;
        box(x + edge, y + edge, kCellW - 1 - edge * 2, kCellH - 1 - edge * 2, cell);
        snprintf(s, sizeof(s), "%d", d);
        const bool past = today != 0 && d < today;
        text(x + 5, y + 1, past ? (festival ? 0xC8BC98 : 0x8A9080) : kWhite, s);
        const int mark = x + kCellW - 13;
        if (girl >= 0) heart(mark, y + 7, kGirl[girl]);
        else if (my_birthday(in, d) || baby_birthday(in, d)) heart(mark, y + 7, kMyColor);
        else if (festival) disc(mark + 3.0f, y + 10.0f, 3.0f, kGold);
    }
    // The day tapped, or today; then the next one that holds something.
    const int now = (season() - 1) * 30 + day();
    int shown = now;
    if (picked != 0) {
        shown = (in - 1) * 30 + picked;
        const bool ordinary = !day_text(in, picked, what, sizeof(what));
        snprintf(s, sizeof(s), "%s %d", kSeasons[in], picked);
        const int x = text(6, 162, kWhite, s);
        if (picked == today && ordinary) snprintf(what, sizeof(what), "%s. Tomorrow: %s", weather_name(weather()), weather_name(forecast()));
        text(x + 10, 162, ordinary ? kPale : kGold, ordinary && picked != today ? "Nothing special" : what);
    }
    const bool other = picked != 0 && picked != today;
    if (other || picked == 0) {
        if (picked != 0) {
            if (shown < now) snprintf(s, sizeof(s), now - shown == 1 ? "Yesterday" : "%d days ago", now - shown);
            else away_text(shown - now, s, sizeof(s));
            text(6, 181, kPale, s);
        } else text(6, 181, kPale, "Tap a day to see it.");
        return;
    }
    for (int i = 1; i <= 120; i++) {
        const int d = (now - 1 + i) % 120;
        if (!day_text(d / 30 + 1, d % 30 + 1, what, sizeof(what))) continue;
        char* like = strchr(what, ':');                      // the gift shows when the day is tapped
        if (like != nullptr) *like = '\0';
        const int x = text(6, 181, kPale, "Next");
        text(x + 10, 181, kGold, what);
        away_text(i, s, sizeof(s));
        text(314, 181, i == 1 ? kGood : kPale, s, true, At::Right);
        return;
    }
}

void tap_calendar(int x, int y) {
    if (y < 22) {
        g_look = (looked() - 1 + (x < 160 ? 3 : 1)) % 4 + 1;
        if (g_look == season()) g_look = 0;
        g_picked = 0;
        return;
    }
    if (y < kGridY || x < kGridX) return;
    const int col = (x - kGridX) / kCellW, d = (y - kGridY) / kCellH * 7 + col - weekday_of(looked(), 1) + 1;
    if (col < 7 && y < kGridY + 6 * kCellH && d >= 1 && d <= 30) g_picked = d;
}

}   // namespace

int bottom_screen::picture(const uint8_t* rdram, const Canvas& to, int page, bool fresh, int tap_x, int tap_y) {
    static unsigned calls = 0;
    g_m = rdram;
    g_to = to;
    calls++;
    if (!playing()) return -1;
    // The place is drawn a few squares at a time, whatever page is up.
    const bool redrawn = diorama::update(rdram, 24);
    bool now = fresh || (page == 0 && redrawn);
    if (page == 3) {
        if (fresh) g_look = g_picked = 0;               // opened on today
        if (tap_x >= 0) { tap_calendar(tap_x, tap_y); now = true; }
    }
    // The map moves; the rest changes with the game's clock.
    if (!now && calls % (page == 0 ? 8 : 30) != 0) return 0;
    const bool blink = calls / 30 % 2 != 0;
    switch (page) {
        case 0: draw_map(blink); break;
        case 1: draw_people(blink); break;
        case 2: draw_bag(); break;
        default: draw_calendar(); break;
    }
    return 1;
}
