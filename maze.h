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

    // Recursive backtracker on a logical grid: logical cell (lx,ly) maps to
    // physical (2*lx, 2*ly); walls occupy the odd coordinates between them.
    // Uses an explicit stack so deep mazes can't overflow the call stack.
    int lw = width / 2, lh = height / 2;
    std::vector<std::pair<int,int> > stack;
    std::vector<std::vector<bool> > visited(lh, std::vector<bool>(lw, false));

    int sx = rand() % lw, sy = rand() % lh;
    stack.push_back(std::make_pair(sx, sy));
    visited[sy][sx] = true;
    maze[2*sy][2*sx] = 0;

    const int dxs[4] = { 1, -1, 0, 0 };
    const int dys[4] = { 0, 0, 1, -1 };

    while (!stack.empty()) {
      int cx = stack.back().first;
      int cy = stack.back().second;

      std::vector<std::pair<int,int> > nbrs;
      for (int d = 0; d < 4; d++) {
        int nx = cx + dxs[d], ny = cy + dys[d];
        if (nx >= 0 && nx < lw && ny >= 0 && ny < lh && !visited[ny][nx])
          nbrs.push_back(std::make_pair(nx, ny));
      }

      if (!nbrs.empty()) {
        std::pair<int,int> next = nbrs[rand() % nbrs.size()];
        int nx = next.first, ny = next.second;
        // Carve the wall cell between the two logical cells.
        maze[cy + ny][cx + nx] = 0;
        maze[2*ny][2*nx] = 0;
        visited[ny][nx] = true;
        stack.push_back(next);
      } else {
        stack.pop_back();
      }
    }

    // Remove ~10% of the remaining walls to create loops. Pure backtracker
    // mazes are too linear; loops make the maze more playable.
    int extraWalls = (width * height) / 10;
    while (extraWalls > 0) {
      int i = rand() % height;
      int j = rand() % width;
      if (maze[i][j] == 1) {
        maze[i][j] = 0;
        extraWalls--;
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
