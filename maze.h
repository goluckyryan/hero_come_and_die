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

    // Stage 1: Random scatter — clear 30% of cells randomly
    const int scatterTarget = (int)(width * height * frac * 0.3);  // 30% of target
    int scattered = 0;
    while (scattered < scatterTarget) {
      int rx = rand() % width, ry = rand() % height;
      if (maze[ry][rx] == 1) {
        maze[ry][rx] = 0;
        scattered++;
      }
    }

    // Find largest connected component from scattered cells
    // This ensures the walker can reach all scattered cells
    int** component = new int*[height];
    for (int i = 0; i < height; ++i) {
      component[i] = new int[width];
      for (int j = 0; j < width; ++j) component[i][j] = -1;
    }

    const int dxs0[4] = { 1, -1, 0, 0 };
    const int dys0[4] = { 0, 0, 1, -1 };

    int maxComponentSize = 0, maxComponentId = -1;
    int componentId = 0;

    for (int y = 0; y < height; ++y) {
      for (int x = 0; x < width; ++x) {
        if (maze[y][x] == 0 && component[y][x] == -1) {
          // BFS from this cell
          std::vector<std::pair<int,int>> queue;
          queue.push_back({x, y});
          component[y][x] = componentId;
          int size = 0;

          while (!queue.empty()) {
            auto [cx, cy] = queue.back();
            queue.pop_back();
            size++;

            for (int d = 0; d < 4; d++) {
              int nx = cx + dxs0[d], ny = cy + dys0[d];
              if (nx >= 0 && nx < width && ny >= 0 && ny < height &&
                  maze[ny][nx] == 0 && component[ny][nx] == -1) {
                component[ny][nx] = componentId;
                queue.push_back({nx, ny});
              }
            }
          }

          if (size > maxComponentSize) {
            maxComponentSize = size;
            maxComponentId = componentId;
          }
          componentId++;
        }
      }
    }

    // Remove scattered cells not in the largest component
    for (int y = 0; y < height; ++y) {
      for (int x = 0; x < width; ++x) {
        if (maze[y][x] == 0 && component[y][x] != maxComponentId) {
          maze[y][x] = 1;  // wall it back
          scattered--;
        }
      }
    }

    for (int i = 0; i < height; ++i) delete[] component[i];
    delete[] component;

    // Stage 2: Non-repeating walker with min-5-straight rule
    // Virtual guy walks, remembering visited cells, never crossing its own path.
    // Starts at hero spawn, clears walls as it walks.
    const int target = (int)(width * height * frac);
    int remainingToClear = target - scattered;

    const int dxs[4] = { 1, -1, 0, 0 };
    const int dys[4] = { 0, 0, 1, -1 };
    const int minStraight = 5;  // minimum blocks before turning

    // Track visited cells to prevent walker from crossing its own path
    bool** visited = new bool*[height];
    for (int i = 0; i < height; ++i) {
      visited[i] = new bool[width];
      for (int j = 0; j < width; ++j) visited[i][j] = false;
    }

    int cx = width / 2, cy = 0;          // hero spawn: center-top
    maze[cy][cx] = 0;
    visited[cy][cx] = true;
    int cleared = scattered + 1;  // scattered cells + spawn cell

    int currentDir = -1;  // -1 = no direction yet
    int straightCount = 0;
    int steps = 0, maxSteps = remainingToClear * 100;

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

      // Collect valid neighbors that haven't been visited
      std::vector<int> validDirs;
      for (int d = 0; d < 4; d++) {
        int nx = cx + dxs[d], ny = cy + dys[d];
        if (nx >= 0 && nx < width && ny >= 0 && ny < height && !visited[ny][nx]) {
          validDirs.push_back(d);
        }
      }

      if (validDirs.empty()) {
        // All directions visited — teleport to random visited cell
        int tries = 0;
        while (tries < 100) {
          int rx = rand() % width, ry = rand() % height;
          if (visited[ry][rx]) { cx = rx; cy = ry; break; }
          tries++;
        }
        straightCount = 0;
        currentDir = -1;
        continue;
      }

      int chosenDir;
      if (straightCount < minStraight && currentDir != -1) {
        // Must continue straight if possible
        int nx = cx + dxs[currentDir], ny = cy + dys[currentDir];
        if (nx >= 0 && nx < width && ny >= 0 && ny < height && !visited[ny][nx]) {
          chosenDir = currentDir;
        } else {
          // Can't go straight, pick random unvisited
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
      visited[cy][cx] = true;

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
