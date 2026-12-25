// A small model of the place the player is in, drawn on the bottom screen from
// the level the game has in memory: its tiles, their textures, the trees and
// signs that stand on it. Nothing of the game's art is in this program.
#ifndef HM64_DIORAMA_H
#define HM64_DIORAMA_H

#include <cstdint>

namespace diorama {

constexpr int kW = 320, kH = 204;       // the picture, in pixels

// Works on the picture for a while and returns whether a new one was finished.
// Call it regularly: it follows the level and the camera's angle by itself, and
// a call draws for about `tiles` of the level's tiles.
bool update(const uint8_t* rdram, int tiles);
// The finished picture (RGB565, rows from the top), or nullptr before the first.
const uint16_t* picture();
// The level (the game's map number, the season's own) the picture shows, or -1.
int level();
// Where a point of the level, in the game's own coordinates, is in the picture.
void project(float x, float y, float z, float* px, float* py);
// The same for a square of the level's grid: its middle. And how large a square is.
void project_tile(float tx, float tz, float* px, float* py);
float tile_size();

}   // namespace diorama

#endif
