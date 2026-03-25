/*----------------------------------------------------------------------------*/
/*                                                                            */
/*    Module:       main.cpp                                                  */
/*    Description:  Snake on the IQ2 Brain screen                             */
/*                                                                            */
/*----------------------------------------------------------------------------*/
#include "snake_game.h"

int main() {
  snake_game::init();

  while (true) {
    snake_game::tick();
  }
}
