#ifndef CONSTANT_H
#define CONSTANT_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

// Maze dimensions
const int MAZE_WIDTH = 70;
const int MAZE_HEIGHT = 40;
const float MAZE_FRAC = 0.3; // 1 = all space

const int WALLSIZE = 20;

const int NMONSTER = 0;

// Create a window and renderer
SDL_Window* window = nullptr;
SDL_Renderer* renderer = nullptr;
TTF_Font* font = nullptr;

enum Direction{
  UP,
  RIGHT,
  DOWN,
  LEFT
};

enum AppState { MENU, GAME };
AppState gameState = MENU;

// Speed control
int speedIndex = 0; // 0=Normal, 1=Double, 2=Triple
const char* speedNames[3] = {"Normal", "Double", "Triple"};

// Click outcomes
enum ClickOutcome { MONSTER, FLOWER, BLANK, ITEM };

// Item types
enum ItemType { SWORD, ARMOR, GEM, HERB };

// Hero base stats
const int HERO_BASE_HP = 10;
const int SWORD_ATTACK_BONUS = 2;
const int ARMOR_HP_BONUS = 2;
const int HERB_HEAL = 3;
const int POTION_HEAL = 5;

// Auto-use: hero heals itself when health drops below this fraction of max
const int AUTO_HEAL_THRESHOLD = 30; // use item when HP <= 30% of max

#endif