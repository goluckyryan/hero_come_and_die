#ifndef HERO_H
#define HERO_H

#include <iostream>
#include <string>

#include "creature.h"

class Hero : public Creature {
public:
  Hero(int xI, int yI, int level, Maze * maze) : Creature(xI, yI, maze) {
    this->level = level;
    maxHealth = HERO_BASE_HP + (armorCount * ARMOR_HP_BONUS);
    health = maxHealth;
    herbCount = 0;
    potionCount = 1; // start with 1 potion
    swordCount = 1;  // start with 1 sword
    armorCount = 1;  // start with 1 armor
  }

  void lowerLevel() { 
    Creature::lowerLevel();
    if( level <= 0 ) {
      printf("hero death\n");
    }
  }

  void takeDamage(int damage) {
    health -= damage;
    if (health < 0) health = 0;
  }

  void heal(int amount) {
    health += amount;
    if (health > maxHealth) health = maxHealth;
  }

  void addHerb() { herbCount++; }
  void addPotion() { potionCount++; }
  void addSword() { swordCount++; maxHealth += ARMOR_HP_BONUS; } // sword doesn't add HP
  void addArmor() { armorCount++; maxHealth += ARMOR_HP_BONUS; health += ARMOR_HP_BONUS; }
  void addGem() { /* gems affect attributes, handled in Stage 3 */ }

  int getHealth() const { return health; }
  int getMaxHealth() const { return maxHealth; }
  int getHerbCount() const { return herbCount; }
  int getPotionCount() const { return potionCount; }
  int getSwordCount() const { return swordCount; }
  int getArmorCount() const { return armorCount; }

  void useHerb() {
    if (herbCount > 0 && health < maxHealth) {
      herbCount--;
      heal(HERB_HEAL);
    }
  }

  void usePotion() {
    if (potionCount > 0 && health < maxHealth) {
      potionCount--;
      heal(POTION_HEAL);
    }
  }

  // Auto-use: keep healing while HP is at or below the threshold.
  // Prefers potion (bigger heal) when available, falls back to herb.
  // Loops until healed above the threshold or the inventory runs out, so a
  // single low-HP frame does not leave the hero stuck at the threshold.
  void autoHeal() {
    while (health <= AUTO_HEAL_THRESHOLD * maxHealth / 100) {
      if (potionCount > 0) {
        usePotion();
      } else if (herbCount > 0) {
        useHerb();
      } else {
        return; // out of items: stop, otherwise this spins forever
      }
    }
  }

  int getAttackPower() const {
    return level + (swordCount * SWORD_ATTACK_BONUS);
  }

  int getDefense() const {
    return armorCount;
  }

  void draw() {
    if( level <= 0 ) return;
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    SDL_Rect hero = { x , y , WALLSIZE, WALLSIZE };
    SDL_RenderFillRect(renderer, &hero);

    // Draw health bar above hero
    int barWidth = WALLSIZE;
    int barHeight = 3;
    int barX = x;
    int barY = y - 5;
    
    // Background (dark red)
    SDL_SetRenderDrawColor(renderer, 100, 0, 0, 255);
    SDL_Rect bgBar = { barX, barY, barWidth, barHeight };
    SDL_RenderFillRect(renderer, &bgBar);
    
    // Health (green)
    int healthWidth = (health * barWidth) / maxHealth;
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
    SDL_Rect healthBar = { barX, barY, healthWidth, barHeight };
    SDL_RenderFillRect(renderer, &healthBar);

    SDL_Surface* textSurface = TTF_RenderText_Solid(font, std::to_string(level).c_str(), {0, 0, 0});
    if (textSurface == nullptr) {
      std::cerr << "Error rendering text: " << TTF_GetError() << std::endl;
      return;
    }

    SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
    SDL_FreeSurface(textSurface);
    if (textTexture == nullptr) {
      std::cerr << "Error creating text texture: " << SDL_GetError() << std::endl;
      return;
    }

    SDL_Rect textRect = { x, y, textSurface->w, textSurface->h };
    SDL_RenderCopy(renderer, textTexture, NULL, &textRect);
    SDL_DestroyTexture(textTexture);
  }

private:
  int health;
  int maxHealth;
  int herbCount;
  int potionCount;
  int swordCount;
  int armorCount;
};

#endif