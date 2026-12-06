#include <iostream>
#include "Fullerene_Chess.h"

int main() {
    //tesztek futtatasa
    //GameEngine testGame;
    //UnitTest(testGame.board, "teszt_mozgaster.txt");
    //InitialStateTest(testGame.board, testGame.pieces, Team::White, "teszt_kezdo_feher.txt");
    //InitialStateTest(testGame.board, testGame.pieces, Team::Black, "teszt_kezdo_fekete.txt");
    //RandomGameSimulation(testGame.board, testGame.pieces, "teszt_szimulacio.txt");

    GameEngine game;
    int onnan, hova;

    std::cout << "--- FULLEREN SAKK MOTOR ELINDULT ---" << std::endl;

    while (!game.gameOver) {
        std::cout << "\nSORON KOVETKEZIK: " << (game.currentTurn == Team::White ? "FEHER" : "FEKETE") << std::endl;
        std::cout << "Melyik mezorol akarsz lepni? (Kilepes: 0): ";
        std::cin >> onnan;
        if (onnan == 0) break;

        //babu letezesenek ellenorzese
        if (game.pieces.count(onnan)) {
            game.board.printNeighbors(onnan);
        } else {
            std::cout << "[!] Ezen a mezon nincs babu." << std::endl;
            continue;
        }

        std::cout << "Celallomas (hova): ";
        std::cin >> hova;

        //utes ellenorzese visszajelzeshez
        bool attack = game.pieces.count(hova) && game.pieces[hova]->team != game.currentTurn;

        //lepes vegrehajtasa
        if (game.processMove(onnan, hova)) {
            if (game.gameOver) {
                std::cout << "\n****************************************" << std::endl;
                std::cout << "   GRATULALUNK! A JATEK VEGET ERT.    " << std::endl;
                std::cout << "   GYOZTES: " << (game.currentTurn == Team::Black ? "FEHER" : "FEKETE") << " CSAPAT!" << std::endl;
                std::cout << "****************************************" << std::endl;
                break;
            }

            if (attack) {
                std::cout << ">>> SIKERES UTES! Egy ellenseges egyseg el lett tavolitva." << std::endl;
            } else {
                std::cout << ">>> Sikeres mozgas/csere." << std::endl;
            }
        } else {
            std::cout << ">>> SZABALYTALAN LEPES! Probáld újra." << std::endl;
        }
    }

    return 0;
}
