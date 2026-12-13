#pragma once

#include <string>

#include "raylib.h"

// Reusable drawing pieces: fonts, text, rounded boxes, windows, buttons, tiles.
namespace gui {

void loadFonts();
void unloadFonts();
void loadSprites();     // call after InitWindow
void unloadSprites();
bool hasSprite(int actor);

float textWidth(const std::string& s, int size, bool bold = false);
void text(const std::string& s, float x, float y, int size, Color c, bool bold = false);
void textCenter(const std::string& s, float cx, float cy, int size, Color c);
std::string fit(const std::string& s, int px, int size);   // shorten with "..." to fit px pixels

void rounded(Rectangle r, float radius, Color c);
void box(Rectangle r, Color fill, float radius = 9);       // rounded box with a dark outline
void shine(Rectangle r);                                   // glossy strip on top of a surface
void window(Rectangle r, const char* title, Color bar);    // desktop window with a title bar
bool button(Rectangle r, const char* label, bool enabled = true, bool active = false);  // true when clicked

void robotIcon(float cx, float cy, float size, int actor, bool selected);
void wallTile(Rectangle r);
void floorTile(Rectangle r, Color fill);
void drawBackground();

} // namespace gui
