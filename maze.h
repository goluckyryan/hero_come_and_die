#ifndef MAZE_H
#define MAZE_H

#include <vector>

// Maze class
class Maze {
public:
  Maze(int width, int height, float frac) : width(width), height(height) {
    maze = new short*[height];
    for (int i = 0; i < height; ++i) {
      maze[i] = new short[width];
      for (int j = 0; j < width; ++j) {
        maze[i][j] = 1;
      }
    }

    // Single-stage generator:
    // Virtual guy walks with minimum 5-block straight run before turning.
    // Starts at hero spawn, clears walls as it walks. Guaranteed connectivity.
    const int target = (int)(width * height * frac);

    const int dxs[4] = { 1, -1, 0, 0 };
    const int dys[4] = { 0, 0, 1, -1 };
    const int minStraight = 5;  // minimum blocks before turning

    int cx = width / 2, cy = 0;          // hero spawn: center-top
    maze[cy][cx] = 0;
    int cleared = 1;

    int currentDir = -1;  // -1 = no direction yet
    int straightCount = 0;
    int steps = 0, maxSteps = target * 100;

    while (cleared < target && steps < maxSteps) {
      steps++;

      // Teleport if stuck for too long
      if (straightCount > 100) {
        int tries = 0;
        while (tries < 100) {
          int rx = rand() % width, ry = rand() % height;
          if (maze[ry][rx] == 0) { cx = rx; cy = ry; break; }
          tries++;
        }
        straightCount = 0;
        currentDir = -1;
      }

      // Collect valid neighbors
      std::vector<int> validDirs;
      for (int d = 0; d < 4; d++) {
        int nx = cx + dxs[d], ny = cy + dys[d];
        if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
          validDirs.push_back(d);
        }
      }

      if (validDirs.empty()) continue;

      int chosenDir;
      if (straightCount < minStraight && currentDir != -1) {
        // Must continue straight if possible
        if (cx + dxs[currentDir] >= 0 && cx + dxs[currentDir] < width &&
            cy + dys[currentDir] >= 0 && cy + dys[currentDir] < height) {
          chosenDir = currentDir;
        } else {
          // Can't go straight, pick random
          chosenDir = validDirs[rand() % validDirs.size()];
        }
      } else {
        // Free to turn: prefer uncleared cells
        std::vector<int> wallDirs, roadDirs;
        for (int d : validDirs) {
          int nx = cx + dxs[d], ny = cy + dys[d];
          if (maze[ny][nx] == 1) wallDirs.push_back(d);
          else roadDirs.push_back(d);
        }

        if (!wallDirs.empty() && (rand() % 5 != 0))
          chosenDir = wallDirs[rand() % wallDirs.size()];
        else if (!roadDirs.empty())
          chosenDir = roadDirs[rand() % roadDirs.size()];
        else if (!wallDirs.empty())
          chosenDir = wallDirs[rand() % wallDirs.size()];
        else
          continue;
      }

      cx += dxs[chosenDir];
      cy += dys[chosenDir];

      if (maze[cy][cx] == 1) {
        maze[cy][cx] = 0;
        cleared++;
      }

      if (chosenDir == currentDir) {
        straightCount++;
      } else {
        currentDir = chosenDir;
        straightCount = 1;
      }
    }
  }

  ~Maze() {
    for (int i = 0; i < height; ++i) delete[] maze[i];
    delete[] maze;
  }

  void setWall(int y, int x, short ID) {
    maze[y][x] = ID;
  }

  void drawMaze() {
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    for (int i = 0; i < MAZE_HEIGHT; ++i) {
      for (int j = 0; j < MAZE_WIDTH; ++j) {
        if (maze[i][j] == 1) {
          SDL_Rect wall = { j * WALLSIZE, i * WALLSIZE, WALLSIZE, WALLSIZE };
          SDL_RenderFillRect(renderer, &wall);
        }
      }
    }
  }

  std::pair<int, int> handleMouseClicks(SDL_Event& event) {
    if (event.type == SDL_MOUSEBUTTONDOWN) {
      int x = event.button.x / WALLSIZE;
      int y = event.button.y / WALLSIZE;

      if (x >= 0 && x < MAZE_WIDTH && y >= 0 && y < MAZE_HEIGHT && maze[y][x]) {
        maze[y][x] = 0;
        
        // Roll for click outcome
        int roll = rand() % 100;
        if (roll < 10) {
          clickOutcome = BLANK;
        } else if (roll < 30) {
          clickOutcome = FLOWER;
        } else if (roll < 60) {
          clickOutcome = ITEM;
        } else {
          clickOutcome = MONSTER;
        }
        
        return {y,x};
      }
    }
    return {-1,-1};
  }

  ClickOutcome getClickOutcome() const { return clickOutcome; }

  short wallID(int y, int x) const {
    if( y >= 0 && x >= 0 && y < height && x < width ) return maze[y][x];
    return 1;
  }

  int getWidth() const { return width; }
  int getHeight() const { return height; }

private:
  int width, height;
  short** maze;
  ClickOutcome clickOutcome = MONSTER;
};

#endif
