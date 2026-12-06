#include "Snake_Engine.h"

int main() {
    //tesztek futtatasa
    //SnakeEngine::runPlacementTestsToFile("test_results_placement.txt");
    //SnakeEngine::runMovementTestsToFile("test_results_movement.txt");
    //SnakeEngine::runAnatomyUnitTestToFile("test_results_anatomy_unit.txt");
    //SnakeEngine::runDesignExamplesToFiles();
    //SnakeEngine::runSimulationToFile("test_results_simulation.txt");

    SnakeEngine game;
    game.runConsoleGame();

    return 0;
}
