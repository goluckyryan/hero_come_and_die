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

    // Clear 25% of cells randomly
    const int target = (int)(width * height * 0.25f);
    int cleared = 0;
    while (cleared < target) {
      int rx = rand() % width, ry = rand() % height;
      if (maze[ry][rx] == 1) {
        maze[ry][rx] = 0;
        cleared++;
      }
    }

    // Walker: starts at hero spawn, clears walls to connect scattered areas
    // Does NOT overwrite the scatter — only clears cells that are still walls
    // Uses min-5-straight rule and remembers visited cells
    int cx = width / 2, cy = 0;  // hero spawn position
    if (maze[cy][cx] == 1) maze[cy][cx] = 0;  // ensure spawn is open
    
    bool** visited = new bool*[height];
    for (int i = 0; i < height; ++i) {
      visited[i] = new bool[width];
      for (int j = 0; j < width; ++j) {
        visited[i][j] = false;
      }
    }
    visited[cy][cx] = true;
    
    int dx[] = {0, 0, -1, 1};  // up, down, left, right
    int dy[] = {-1, 1, 0, 0};
    int dir = 0;  // current direction index
    int straightCount = 0;
    int walkerCleared = 0;  // count cells cleared by walker
    int walkerTarget = (int)(width * height * 0.25f);  // walker clears up to 25% of cells
    int maxSteps = walkerTarget * 4;  // generous cap; loop exits early when walkerCleared reaches target
    
    for (int step = 0; step < maxSteps && walkerCleared < walkerTarget; ++step) {
      // Find unvisited neighbors, prefer unvisited over clearing new walls
      std::vector<int> unvisitedDirs;
      std::vector<int> wallDirs;
      for (int d = 0; d < 4; ++d) {
        int nx = cx + dx[d], ny = cy + dy[d];
        if (nx >= 0 && nx < width && ny >= 0 && ny < height && !visited[ny][nx]) {
          unvisitedDirs.push_back(d);
          if (maze[ny][nx] == 1) wallDirs.push_back(d);
        }
      }
      
      if (unvisitedDirs.empty()) {
        // Stuck — teleport to random unvisited cell, preferring cells adjacent to roads
        int attempts = 0;
        int newX, newY;
        do {
          newX = rand() % width;
          newY = rand() % height;
          attempts++;
          // Prefer unvisited cells that are next to a road
          if (visited[newY][newX]) continue;
          int hasRoadNeighbor = 0;
          for (int d = 0; d < 4; ++d) {
            int nx = newX + dx[d], ny = newY + dy[d];
            if (nx >= 0 && nx < width && ny >= 0 && ny < height && maze[ny][nx] == 0) {
              hasRoadNeighbor = 1;
              break;
            }
          }
          if (hasRoadNeighbor) break;
        } while (attempts < 300);
        if (visited[newY][newX]) continue;  // couldn't find good cell
        cx = newX;
        cy = newY;
        straightCount = 0;
        dir = 0;
        continue;
      }
      
      // Apply min-5-straight rule: if we've gone straight 5+ times, force a turn
      int chosenDir;
      if (straightCount >= 5) {
        // Pick a direction that's not the current one, prefer unvisited
        std::vector<int> turnDirs;
        for (int d : unvisitedDirs) if (d != dir) turnDirs.push_back(d);
        if (turnDirs.empty()) {
          chosenDir = unvisitedDirs[rand() % unvisitedDirs.size()];
        } else {
          chosenDir = turnDirs[rand() % turnDirs.size()];
        }
        straightCount = 0;
      } else {
        // Prefer current direction if possible, prefer unvisited
        bool currentDirAvailable = false;
        for (int d : unvisitedDirs) {
          if (d == dir) {
            currentDirAvailable = true;
            chosenDir = d;
            break;
          }
        }
        if (!currentDirAvailable) {
          chosenDir = unvisitedDirs[rand() % unvisitedDirs.size()];
          straightCount = 0;
        } else {
          straightCount++;
        }
      }
      
      dir = chosenDir;
      cx += dx[chosenDir];
      cy += dy[chosenDir];
      
      if (maze[cy][cx] == 1) {
        maze[cy][cx] = 0;  // clear wall
        walkerCleared++;
      }
      visited[cy][cx] = true;
    }
    
    // Clean up visited array
    for (int i = 0; i < height; ++i) delete[] visited[i];
    delete[] visited;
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
