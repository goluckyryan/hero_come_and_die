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

    // Clear 30% of cells randomly
    const int target = (int)(width * height * frac);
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
    int maxSteps = target;  // clear at most as many cells as were scattered
    
    for (int step = 0; step < maxSteps; ++step) {
      // Find unvisited neighbors
      std::vector<int> possibleDirs;
      for (int d = 0; d < 4; ++d) {
        int nx = cx + dx[d], ny = cy + dy[d];
        if (nx >= 0 && nx < width && ny >= 0 && ny < height && !visited[ny][nx]) {
          possibleDirs.push_back(d);
        }
      }
      
      if (possibleDirs.empty()) {
        // Stuck — teleport to random visited cell
        int attempts = 0;
        do {
          cx = rand() % width;
          cy = rand() % height;
          attempts++;
        } while (!visited[cy][cx] && attempts < 100);
        if (!visited[cy][cx]) continue;  // couldn't find visited cell
        straightCount = 0;
        continue;
      }
      
      // Apply min-5-straight rule: if we've gone straight 5+ times, force a turn
      int chosenDir;
      if (straightCount >= 5) {
        // Pick a direction that's not the current one
        std::vector<int> turnDirs;
        for (int d : possibleDirs) {
          if (d != dir) turnDirs.push_back(d);
        }
        if (turnDirs.empty()) {
          chosenDir = possibleDirs[rand() % possibleDirs.size()];
        } else {
          chosenDir = turnDirs[rand() % turnDirs.size()];
        }
        straightCount = 0;
      } else {
        // Prefer current direction if possible
        bool currentDirAvailable = false;
        for (int d : possibleDirs) {
          if (d == dir) {
            currentDirAvailable = true;
            chosenDir = d;
            break;
          }
        }
        if (!currentDirAvailable) {
          chosenDir = possibleDirs[rand() % possibleDirs.size()];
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
