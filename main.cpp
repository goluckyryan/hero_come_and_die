
#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>

#include "constant.h"
#include "maze.h"
#include "creature.h"
#include "hero.h"
#include "monster.h"

// Item and flower structures
struct Item {
  int x, y;
  ItemType type;
};

struct Flower {
  int x, y;
};

//^###############################
// Initialize SDL
bool initSDL() {
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    std::cerr << "Error initializing SDL: " << SDL_GetError() << std::endl;
    return false;
  }
  return true;
}

bool createWindowAndRenderer() {
  window = SDL_CreateWindow("Maze Game", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, MAZE_WIDTH * WALLSIZE, MAZE_HEIGHT * WALLSIZE, 0);
  if (window == nullptr) {
    std::cerr << "Error creating window: " << SDL_GetError() << std::endl;
    return false;
  }

  renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
  if (renderer == nullptr) {
    std::cerr << "Error creating renderer: " << SDL_GetError() << std::endl;
    return false;
  }

  return true;
}

bool initTTF() {
  if (TTF_Init() != 0) {
    std::cerr << "Error initializing SDL_ttf: " << TTF_GetError() << std::endl;
    return false;
  }
  return true;
}

// Load a font
bool loadFont(const char* fontPath, int fontSize) {
  font = TTF_OpenFont(fontPath, fontSize);
  if (font == nullptr) {
    std::cerr << "Error loading font: " << TTF_GetError() << std::endl;
    return false;
  }
  return true;
}

//^####################################
void drawText(const char* text, int x, int y, SDL_Color color) {
  SDL_Surface* textSurface = TTF_RenderText_Solid(font, text, color);
  if (textSurface == nullptr) return;

  SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
  SDL_FreeSurface(textSurface);
  if (textTexture == nullptr) return;

  SDL_Rect textRect = { x, y, textSurface->w, textSurface->h };
  SDL_RenderCopy(renderer, textTexture, NULL, &textRect);
  SDL_DestroyTexture(textTexture);
}

void runMenu() {
  int selected = 0; // 0 = New Game, 1 = Exit
  const char* options[] = { "New Game", "Exit" };
  bool running = true;

  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT) {
        running = false;
        gameState = MENU;
        return;
      }
      if (event.type == SDL_KEYDOWN) {
        if (event.key.keysym.sym == SDLK_UP || event.key.keysym.sym == SDLK_w) {
          selected = (selected - 1 + 2) % 2;
        }
        if (event.key.keysym.sym == SDLK_DOWN || event.key.keysym.sym == SDLK_s) {
          selected = (selected + 1) % 2;
        }
        if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_SPACE) {
          if (selected == 0) {
            gameState = GAME;
            running = false;
          } else {
            running = false;
            gameState = MENU;
            return;
          }
        }
        if (event.key.keysym.sym == SDLK_ESCAPE || event.key.keysym.sym == SDLK_q) {
          running = false;
          gameState = MENU;
          return;
        }
      }
    }

    // Draw menu
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    SDL_Color titleColor = { 255, 255, 255 };
    drawText("Hero Come and Die", MAZE_WIDTH * WALLSIZE / 2 - 100, 50, titleColor);

    SDL_Color selectedColor = { 255, 255, 0 };
    SDL_Color normalColor = { 200, 200, 200 };

    for (int i = 0; i < 2; i++) {
      SDL_Color color = (i == selected) ? selectedColor : normalColor;
      drawText(options[i], MAZE_WIDTH * WALLSIZE / 2 - 50, 150 + i * 50, color);
    }

    SDL_Color helpColor = { 150, 150, 150 };
    drawText("Use arrow keys or W/S to select", 50, MAZE_HEIGHT * WALLSIZE - 100, helpColor);
    drawText("Press ENTER or SPACE to confirm", 50, MAZE_HEIGHT * WALLSIZE - 70, helpColor);
    drawText("Press ESC or Q to exit", 50, MAZE_HEIGHT * WALLSIZE - 40, helpColor);

    SDL_RenderPresent(renderer);
    SDL_Delay(100);
  }
}

void runGame() {
  Maze * maze = new Maze(MAZE_WIDTH, MAZE_HEIGHT, MAZE_FRAC);

  int heroDeathTime = 0;
  Hero hero(MAZE_WIDTH/2 , 0, 1, maze);
  maze->setWall(hero.getYI(), hero.getXI(), false);

  std::vector<Monster> mon;
  std::vector<Item> items;
  std::vector<Flower> flowers;
  int monCount = 0;
  for( int i = 0;  i < NMONSTER; i++ ){
    Monster haha(rand()%MAZE_WIDTH, rand()%MAZE_HEIGHT, i, 1, maze);
    mon.push_back(haha);
    monCount ++;
    maze->setWall(mon[i].getYI(), mon[i].getXI(), false);
  }

  bool running = true;
  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT) {
        running = false;
      }
      if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
        running = false;
        gameState = MENU;
        break;
      }
      if (event.type == SDL_KEYDOWN) {
        if (event.key.keysym.sym == SDL_SCANCODE_F1) speedIndex = 0;
        if (event.key.keysym.sym == SDL_SCANCODE_F2) speedIndex = 1;
        if (event.key.keysym.sym == SDL_SCANCODE_F3) speedIndex = 2;
      }

      std::pair<int, int> coor = maze->handleMouseClicks(event);
      if( coor.first != -1){
        ClickOutcome outcome = maze->getClickOutcome();
        int y = coor.first;
        int x = coor.second;
        
        if (outcome == MONSTER) {
          int lvl = rand() % 10 - 6 + coor.first / (MAZE_HEIGHT / 10);
          if( lvl > 0 ){
            Monster haha(coor.second, coor.first, monCount, lvl, maze);
            monCount++;
            mon.push_back(haha);
          }
        } else if (outcome == FLOWER) {
          Flower f;
          f.x = x;
          f.y = y;
          flowers.push_back(f);
        } else if (outcome == ITEM) {
          Item item;
          item.x = x;
          item.y = y;
          // Random item type
          int roll = rand() % 4;
          if (roll == 0) item.type = SWORD;
          else if (roll == 1) item.type = ARMOR;
          else if (roll == 2) item.type = GEM;
          else item.type = HERB;
          items.push_back(item);
        }
        // BLANK: nothing spawns
      }
    }

    if (!running) break;

    // Speed control: F1=Normal, F2=Double, F3=Triple
    int speedMultiplier = (speedIndex == 0) ? 1 : (speedIndex == 1) ? 2 : 3;
    int moveDelay = 5 / speedMultiplier; // Base delay 5ms, divided by speed

    SDL_Delay(moveDelay);

    // another hero
    if( hero.getLevel() == 0 ) heroDeathTime += 5;

    if( hero.getLevel() == 0 && heroDeathTime > 1000 ){
      hero.setLevel(rand()%10 + 1);
      hero.setPosition(MAZE_WIDTH/2 , 0);
      hero.clearMemory();  // a new hero starts with fresh memory
      heroDeathTime = 0;
      printf("New Hero comes, lvl = %d\n", hero.getLevel());
    }

    hero.move();
    hero.autoHeal(); // hero heals itself automatically when low on HP
    maze->drawMaze();
    
    // Draw items
    for (int i = 0; i < (int) items.size(); i++) {
      SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255); // white for sword
      if (items[i].type == ARMOR) SDL_SetRenderDrawColor(renderer, 128, 128, 128, 255); // gray
      else if (items[i].type == GEM) SDL_SetRenderDrawColor(renderer, 0, 255, 255, 255); // cyan
      else if (items[i].type == HERB) SDL_SetRenderDrawColor(renderer, 255, 0, 255, 255); // magenta
      SDL_Rect itemRect = { items[i].x * WALLSIZE, items[i].y * WALLSIZE, WALLSIZE, WALLSIZE };
      SDL_RenderFillRect(renderer, &itemRect);
    }
    
    // Draw flowers
    for (int i = 0; i < (int) flowers.size(); i++) {
      SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255); // green
      SDL_Rect flowerRect = { flowers[i].x * WALLSIZE, flowers[i].y * WALLSIZE, WALLSIZE, WALLSIZE };
      SDL_RenderFillRect(renderer, &flowerRect);
    }
    
    hero.draw();
    for( int i = 0; i < (int) mon.size(); i++) {
      mon[i].move();
      mon[i].checkLifetime();
      mon[i].draw();

      // Check if monster picks up item or flower
      for (int j = 0; j < (int) items.size(); j++) {
        if (mon[i].getXI() == items[j].x && mon[i].getYI() == items[j].y) {
          // Monsters don't pick up items (only hero can)
          // Items stay on the ground
        }
      }
      
      for (int j = 0; j < (int) flowers.size(); j++) {
        if (mon[i].getXI() == flowers[j].x && mon[i].getYI() == flowers[j].y) {
          // Monsters don't pick up flowers
        }
      }

      if( mon[i].getXI() == hero.getXI() && mon[i].getYI() == hero.getYI() ){
        printf("mon-%d (%d) catches hero (%d)\n", i, mon[i].getLevel(), hero.getLevel());
        // HP-based combat
        int heroPower = hero.getAttackPower();
        int monPower = mon[i].getLevel();
        int heroDefense = hero.getDefense();
        
        if( heroPower >= monPower ){
          hero.addLevel( +1 );
          mon[i].lowerLevel();
          int damage = monPower - heroDefense;
          if (damage > 0) hero.takeDamage(damage);
          printf("hero win -> level %d, took %d damage\n", hero.getLevel(), damage);
        }else{
          hero.lowerLevel();
          int damage = heroPower - heroDefense;
          if (damage > 0) hero.takeDamage(damage);
          printf("hero defeated -> level %d, took %d damage\n", hero.getLevel(), damage);
        }
      }

      for( int j = 0; j < i; j++) {
        if( mon[i].getXI() == mon[j].getXI() && mon[i].getYI() == mon[j].getYI() ){
          printf("mon-%d (%d) meet mon-%d (%d)\n", i, mon[i].getLevel(), j, mon[j].getLevel());
          if( mon[j].getLevel() >= mon[i].getLevel() ){
            mon[j].addLevel(+1);
            mon[i].lowerLevel();
            printf("mon-%d win -> level %d \n", j, mon[j].getLevel());
            printf("mon-%d loss -> level %d \n", i, mon[i].getLevel());
          }else{
            mon[i].addLevel(+1);
            mon[j].lowerLevel();
            printf("mon-%d win -> level %d \n", i, mon[i].getLevel());
            printf("mon-%d loss -> level %d \n", j, mon[j].getLevel());
          }
        }
      }
    }

    // Check if hero picks up items and flowers
    for (int i = 0; i < (int) items.size(); i++) {
      if (hero.getXI() == items[i].x && hero.getYI() == items[i].y) {
        if (hero.getLevel() > 5) { // Only level > 5 can use items
          if (items[i].type == SWORD) {
            hero.addSword();
            printf("hero picked up sword (total: %d)\n", hero.getSwordCount());
          } else if (items[i].type == ARMOR) {
            hero.addArmor();
            printf("hero picked up armor (total: %d)\n", hero.getArmorCount());
          } else if (items[i].type == GEM) {
            hero.addGem();
            printf("hero picked up gem\n");
          } else if (items[i].type == HERB) {
            hero.addHerb();
            printf("hero picked up herb (total: %d)\n", hero.getHerbCount());
          }
          items.erase(items.begin() + i);
          i--; // Adjust index after erase
        }
      }
    }
    
    for (int i = 0; i < (int) flowers.size(); i++) {
      if (hero.getXI() == flowers[i].x && hero.getYI() == flowers[i].y) {
        hero.addHerb();
        printf("hero picked up flower/herb (total: %d)\n", hero.getHerbCount());
        flowers.erase(flowers.begin() + i);
        i--; // Adjust index after erase
      }
    }

    // Remove dead monsters (erase-erase idiom avoids skipping elements)
    for( auto it = mon.begin(); it != mon.end(); ) {
      if( it->getLevel() == 0 ) it = mon.erase(it);
      else ++it;
    }

    // Draw speed indicator in lower left corner
    SDL_Color speedColor = { 255, 255, 255 };
    char speedText[64];
    snprintf(speedText, sizeof(speedText), "Speed: %s (F1/F2/F3)", speedNames[speedIndex]);
    drawText(speedText, 10, MAZE_HEIGHT * WALLSIZE - 30, speedColor);

    // Draw hero inventory
    char inventoryText[128];
    snprintf(inventoryText, sizeof(inventoryText), "HP: %d/%d  Herbs: %d  Potions: %d  Swords: %d  Armor: %d",
             hero.getHealth(), hero.getMaxHealth(), hero.getHerbCount(), hero.getPotionCount(),
             hero.getSwordCount(), hero.getArmorCount());
    drawText(inventoryText, 10, MAZE_HEIGHT * WALLSIZE - 60, speedColor);

    // Auto-heal notice
    if (hero.getHealth() <= AUTO_HEAL_THRESHOLD * hero.getMaxHealth() / 100) {
      drawText("Auto-heal active", 10, MAZE_HEIGHT * WALLSIZE - 90, { 255, 255, 0 });
    }

    SDL_RenderPresent(renderer);
  }

  delete maze;
}

int main() {
  if (!initSDL() || !createWindowAndRenderer()) {
    return 1;
  }

  if (!initTTF() || !loadFont("UbuntuMono-B.ttf", WALLSIZE)) {
    return 1;
  }

  srand(time(0));

  while (gameState == MENU) {
    runMenu();
  }

  if (gameState == GAME) {
    runGame();
  }

  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  TTF_Quit();
  SDL_Quit();

  return 0;
}