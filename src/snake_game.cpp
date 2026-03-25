#include "app.h"
#include "snake_game.h"

using namespace vex;

namespace snake_game {

namespace {

struct Point {
  int x;
  int y;
};

enum Direction {
  DIR_UP,
  DIR_DOWN,
  DIR_LEFT,
  DIR_RIGHT
};

const int CELL_SIZE = 8;
const int HEADER_HEIGHT = 0;
const int GRID_WIDTH = 14;
const int GRID_HEIGHT = 10;
const int MAX_SNAKE_LENGTH = GRID_WIDTH * GRID_HEIGHT;
const int FRAME_DELAY_MS = 220;
const int JOYSTICK_THRESHOLD = 60;
const int BOARD_OFFSET_X = 24;
const int BOARD_OFFSET_Y = 18;

Point snake[MAX_SNAKE_LENGTH];
int snakeLength = 0;
Point food;
Direction direction = DIR_RIGHT;
Direction nextDirection = DIR_RIGHT;
bool gameOver = false;
bool gameStarted = false;
int score = 0;

bool sameCell(const Point &a, const Point &b) {
  return a.x == b.x && a.y == b.y;
}

bool snakeContains(const Point &point, int lengthToCheck) {
  for (int i = 0; i < lengthToCheck; ++i) {
    if (sameCell(snake[i], point)) {
      return true;
    }
  }
  return false;
}

bool isOpposite(Direction a, Direction b) {
  return (a == DIR_UP && b == DIR_DOWN) ||
         (a == DIR_DOWN && b == DIR_UP) ||
         (a == DIR_LEFT && b == DIR_RIGHT) ||
         (a == DIR_RIGHT && b == DIR_LEFT);
}

void spawnFood() {
  Point candidate;

  do {
    candidate.x = rand() % GRID_WIDTH;
    candidate.y = rand() % GRID_HEIGHT;
  } while (snakeContains(candidate, snakeLength));

  food = candidate;
}

void resetGame() {
  snakeLength = 3;
  snake[0] = {GRID_WIDTH / 2, GRID_HEIGHT / 2};
  snake[1] = {snake[0].x - 1, snake[0].y};
  snake[2] = {snake[1].x - 1, snake[1].y};

  direction = DIR_RIGHT;
  nextDirection = DIR_RIGHT;
  gameOver = false;
  gameStarted = false;
  score = 0;

  spawnFood();
}

void readController() {
  const int axisA = Controller.AxisA.position();
  const int axisB = Controller.AxisB.position();
  const int axisC = Controller.AxisC.position();
  const int axisD = Controller.AxisD.position();
  const int horizontal = (abs(axisA) > abs(axisC)) ? axisA : axisC;
  const int vertical = (abs(axisB) > abs(axisD)) ? axisB : axisD;

  if ((vertical > JOYSTICK_THRESHOLD || Brain.buttonUp.pressing()) &&
      direction != DIR_DOWN) {
    nextDirection = DIR_UP;
    gameStarted = true;
  } else if ((vertical < -JOYSTICK_THRESHOLD || Brain.buttonDown.pressing()) &&
             direction != DIR_UP) {
    nextDirection = DIR_DOWN;
    gameStarted = true;
  } else if ((horizontal < -JOYSTICK_THRESHOLD ||
              Controller.ButtonLDown.pressing()) &&
             direction != DIR_RIGHT) {
    nextDirection = DIR_LEFT;
    gameStarted = true;
  } else if ((horizontal > JOYSTICK_THRESHOLD ||
              Controller.ButtonRDown.pressing()) &&
             direction != DIR_LEFT) {
    nextDirection = DIR_RIGHT;
    gameStarted = true;
  }
}

void drawCell(const Point &cell, color fillColor) {
  const int screenX = BOARD_OFFSET_X + (cell.x * CELL_SIZE);
  const int screenY = BOARD_OFFSET_Y + HEADER_HEIGHT + (cell.y * CELL_SIZE);

  Brain.Screen.setFillColor(fillColor);
  Brain.Screen.setPenColor(fillColor);
  Brain.Screen.drawRectangle(screenX + 1, screenY + 1, CELL_SIZE - 2,
                             CELL_SIZE - 2);
}

void drawGame() {
  Brain.Screen.clearScreen(black);
  Brain.Screen.setFont(fontType::mono12);
  Brain.Screen.setPenColor(white);
  Brain.Screen.printAt(4, 10, false, "Score:%d", score);

  Brain.Screen.setFillColor(black);
  Brain.Screen.drawRectangle(BOARD_OFFSET_X, BOARD_OFFSET_Y + HEADER_HEIGHT,
                             GRID_WIDTH * CELL_SIZE, GRID_HEIGHT * CELL_SIZE);

  drawCell(food, red);

  for (int i = snakeLength - 1; i >= 0; --i) {
    drawCell(snake[i], i == 0 ? yellow : green);
  }

  if (gameOver) {
    Brain.Screen.setPenColor(white);
    Brain.Screen.setFont(fontType::mono12);
    Brain.Screen.printAt(44, 108, "Game Over");
    Brain.Screen.printAt(6, 122, "Brain Check = restart");
  } else if (!gameStarted) {
    Brain.Screen.setPenColor(white);
    Brain.Screen.setFont(fontType::mono12);
    Brain.Screen.printAt(18, 122, "Move stick to start");
  }

  Brain.Screen.render();
}

void updateSnake() {
  if (isOpposite(direction, nextDirection)) {
    nextDirection = direction;
  }
  direction = nextDirection;

  Point newHead = snake[0];

  if (direction == DIR_UP) {
    --newHead.y;
  } else if (direction == DIR_DOWN) {
    ++newHead.y;
  } else if (direction == DIR_LEFT) {
    --newHead.x;
  } else if (direction == DIR_RIGHT) {
    ++newHead.x;
  }

  if (newHead.x < 0) {
    newHead.x = GRID_WIDTH - 1;
  } else if (newHead.x >= GRID_WIDTH) {
    newHead.x = 0;
  }

  if (newHead.y < 0) {
    newHead.y = GRID_HEIGHT - 1;
  } else if (newHead.y >= GRID_HEIGHT) {
    newHead.y = 0;
  }

  const bool ateFood = sameCell(newHead, food);
  const int collisionLength = ateFood ? snakeLength : snakeLength - 1;

  if (snakeContains(newHead, collisionLength)) {
    gameOver = true;
    return;
  }

  const int newLength =
      ateFood && snakeLength < MAX_SNAKE_LENGTH ? snakeLength + 1 : snakeLength;

  for (int i = newLength - 1; i > 0; --i) {
    snake[i] = snake[i - 1];
  }
  snake[0] = newHead;
  snakeLength = newLength;

  if (ateFood) {
    ++score;
    if (snakeLength < MAX_SNAKE_LENGTH) {
      spawnFood();
    }
  }
}

}  // namespace

void init() {
  resetGame();
}

void tick() {
  readController();

  if (gameOver) {
    if (Brain.buttonCheck.pressing()) {
      resetGame();
    }
  } else if (gameStarted) {
    updateSnake();
  }

  drawGame();
  this_thread::sleep_for(FRAME_DELAY_MS);
}

}  // namespace snake_game
