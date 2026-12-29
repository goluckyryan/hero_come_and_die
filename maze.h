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

    // Random-walk generator ("virtual guy"). A walker starts at the hero
    // spawn point and randomly wanders through open cells, clearing every
    // wall it steps on. Because it can only traverse roads, everything it
    // clears is reachable from the start. We run it until the cleared area
    // reaches the requested fill fraction, then stop.
    //
    // Bias: prefer stepping onto wall (uncleared) cells over already-cleared
    // ones. This prevents the walker from clustering near spawn and leaves
    // distant regions reachable.
    const int target = (int)(width * height * frac);
    const int dxs[4] = { 1, -1, 0, 0 };
    const int dys[4] = { 0, 0, 1, -1 };

    int cx = width / 2, cy = 0;          // hero spawn: center-top
    maze[cy][cx] = 0;
    int cleared = 1;

    // Safety cap: 500x the target steps so a stuck walker can't hang forever.
    int steps = 0, maxSteps = target * 500;
    int stepsSinceProgress = 0;
    while (cleared < target && steps < maxSteps) {
      steps++;

      // If the walker has wandered 200 steps without clearing a new cell,
      // teleport it to a random cleared cell to prevent starvation of
      // distant regions. Keeps it a single "virtual guy" but well-connected.
      if (stepsSinceProgress > 200) {
        // Pick a random road cell as the new starting point.
        int tries = 0;
        while (tries < 100) {
          int rx = rand() % width, ry = rand() % height;
          if (maze[ry][rx] == 0) { cx = rx; cy = ry; break; }
          tries++;
        }
        stepsSinceProgress = 0;
      }

      // Collect valid neighbors, weighted toward wall cells.
      std::vector<std::pair<int,int> > wallNbrs, roadNbrs;
      for (int d = 0; d < 4; d++) {
        int nx = cx + dxs[d], ny = cy + dys[d];
        if (nx < 0 || nx >= width || ny < 0 || ny >= height) continue;
        if (maze[ny][nx] == 1) wallNbrs.push_back({nx, ny});
        else                   roadNbrs.push_back({nx, ny});
      }

      // 80% chance to step toward a wall (if any), 20% toward a road.
      std::pair<int,int> next;
      if (!wallNbrs.empty() && (rand() % 5 != 0))
        next = wallNbrs[rand() % wallNbrs.size()];
      else if (!roadNbrs.empty())
        next = roadNbrs[rand() % roadNbrs.size()];
      else if (!wallNbrs.empty())
        next = wallNbrs[rand() % wallNbrs.size()];
      else
        continue; // fully surrounded by out-of-bounds (impossible in practice)

      cx = next.first; cy = next.second;
      if (maze[cy][cx] == 1) {
        maze[cy][cx] = 0;
        cleared++;
        stepsSinceProgress = 0;
      } else {
        stepsSinceProgress++;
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
