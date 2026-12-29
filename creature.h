#ifndef CREATURE_H
#define CREATURE_H

#include "constant.h"
#include "maze.h"
#include <vector>


class Creature {
public:
  Creature(int xI, int yI, Maze * maze) : xI(xI), yI(yI), maze(maze) {
    level = 1;
    direction = Direction::DOWN;
    x = xI * WALLSIZE;
    y = yI * WALLSIZE;
    dx = 0;
    dy = 1;
    visited.assign(MAZE_HEIGHT, std::vector<bool>(MAZE_WIDTH, false));
    visited[yI][xI] = true;
  }

  int getXI() const { return xI; }
  int getYI() const { return yI; }
  int getLevel() const { return level; }

  void setPosition(int xI, int yI){
    this->xI = xI;
    this->yI = yI;
    x = xI * WALLSIZE;
    y = yI * WALLSIZE;
  }

  void move() {
    if( level <= 0 ) return;
    if( x % WALLSIZE == 0 && y % WALLSIZE == 0 ) changeDireaction();
    x += dx;
    y += dy;
    xI = x / WALLSIZE;
    yI = y / WALLSIZE;
    visited[yI][xI] = true;
  }

  // Fresh memory: forget every block already walked.
  void clearMemory() {
    for ( int i = 0; i < MAZE_HEIGHT; ++i )
      for ( int j = 0; j < MAZE_WIDTH; ++j ) visited[i][j] = false;
    visited[yI][xI] = true;
  }

  void setLevel(short lvl) { level = lvl;}
  void addLevel(short lvl) { level += lvl;}
  void lowerLevel() { 
    level -= 1;
    if( level <= 0 ) {
      x = -100;
      y = -100;
    }
  }

  virtual void draw() {}

  void changeDireaction(){
    // Open directions only; prefer blocks not yet walked, fall back to any open one.
    const int ddy[4] = { -1, 0, 1, 0 };  // UP RIGHT DOWN LEFT
    const int ddx[4] = { 0, 1, 0, -1 };
    std::vector<int> fresh, used;
    for( int d = 0; d < 4; d++ ) {
      int ny = yI + ddy[d], nx = xI + ddx[d];
      if ( ny < 0 || nx < 0 || ny >= MAZE_HEIGHT || nx >= MAZE_WIDTH ) continue;
      if ( maze->wallID(ny, nx) == 1 ) continue;
      if ( visited[ny][nx] ) used.push_back(d);
      else fresh.push_back(d);
    }

    std::vector<int> pick = fresh.empty() ? used : fresh;
    if ( pick.empty() ) { dx = 0; dy = 0; direction = Direction::DOWN; return; }

    int chosen = pick[rand() % pick.size()];
    direction = static_cast<Direction>(chosen);
    dx = ddx[chosen];
    dy = ddy[chosen];
  }

public:
  const std::vector<std::vector<bool>> &getVisited() const { return visited; }

protected:
  int xI, yI;
  int x, y;
  int dx, dy;
  int level; // level == 0 : death
  Direction direction;
  Maze * maze;
  std::vector<std::vector<bool>> visited; // blocks this creature has already walked
};

#endif