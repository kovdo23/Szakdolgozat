#ifndef ONLAB_SNAKE_ENGINE_H
#define ONLAB_SNAKE_ENGINE_H

#include "fullerene_engine.h"
#include <vector>
#include <map>
#include <set>
#include <iostream>
#include <algorithm>
#include <fstream>
#include <string>
#include <ctime>
#include <cstdlib>
#include <tuple>
#include <iomanip>
#include <limits>

enum class Player { None, Player1, Player2 };
enum class GamePhase { Placement, Movement, GameOver };
enum class Winner { None, Player1, Player2, Tie };

struct Snake {
    int id;
    Player owner;
    std::vector<int> tiles;
    //osszes ervenyes Hamilton-ut a kigyo mezoire
    std::vector<std::vector<int>> validPaths;
    bool touchesPentagon;
    bool isAnomaly = false;

    int getLength() const {
        return tiles.size();
    }

    //Rekurziv melysegi kereses Hamilton-utakhoz
    void findPathsDFS(int current, std::vector<int>& currentPath, const FullereneGrid& grid) {
        if (currentPath.size() == tiles.size()) {
            validPaths.push_back(currentPath);
            return;
        }

        const Tile& t = grid.getTile(current);
        for (int neighbor : t.edgeNeighbors) {
            if (neighbor != -1 &&
                std::find(tiles.begin(), tiles.end(), neighbor) != tiles.end() &&
                std::find(currentPath.begin(), currentPath.end(), neighbor) == currentPath.end()) {

                currentPath.push_back(neighbor);
                findPathsDFS(neighbor, currentPath, grid);
                currentPath.pop_back(); //visszalepes
            }
        }
    }

    //Anatomia frissitese minden valtozas utan
    void updateAnatomy(const FullereneGrid& grid) {
        validPaths.clear();
        isAnomaly = false;

        if (tiles.empty()) return;

        if (tiles.size() == 1) {
            validPaths.push_back({tiles[0]});
            return;
        }

        //utvonal keresese minden mezorol indulva
        for (int startNode : tiles) {
            std::vector<int> path = {startNode};
            findPathsDFS(startNode, path, grid);
        }

        //ha nincs ervenyes ut, Y-elagazas (anomalia)
        if (validPaths.empty()) {
            isAnomaly = true;
        }
    }

    //Valaszthato fejek lekerdezese
    std::vector<int> getValidHeads() const {
        std::vector<int> heads;
        for (const auto& path : validPaths) {
            if (std::find(heads.begin(), heads.end(), path.front()) == heads.end()) {
                heads.push_back(path.front());
            }
        }
        return heads;
    }

    //Valaszthato nyakak lekerdezese az adott fejhez
    std::vector<int> getValidNecks(int chosenHead) const {
        std::vector<int> necks;
        if (tiles.size() < 2) return necks;

        for (const auto& path : validPaths) {
            if (path.front() == chosenHead) {
                if (std::find(necks.begin(), necks.end(), path[1]) == necks.end()) {
                    necks.push_back(path[1]);
                }
            }
        }
        return necks;
    }

    //Valaszthato farkak lekerdezese az adott fej-nyak parhoz
    std::vector<int> getValidTails(int chosenHead, int chosenNeck) const {
        std::vector<int> tails;
        if (tiles.size() < 2) return tails;

        for (const auto& path : validPaths) {
            if (path.front() == chosenHead && path[1] == chosenNeck) {
                if (std::find(tails.begin(), tails.end(), path.back()) == tails.end()) {
                    tails.push_back(path.back());
                }
            }
        }
        return tails;
    }

    //Fizikai mezosorrend rogzitese a kivalasztott utvonal alapjan
    void lockPhysicalAnatomy(int head, int neck, int tail) {
        for (const auto& path : validPaths) {
            if (path.front() == head && path.back() == tail) {
                if (tiles.size() > 1 && path[1] != neck) continue;

                tiles = path;
                break;
            }
        }
    }
};

class SnakeEngine {
private:
    FullereneGrid grid;
    std::map<int, Player> boardState;
    std::vector<Snake> snakes;
    int nextSnakeId = 1;

    //Bemeneti puffer torlese hibas bevitel eseten
    static void clearCin() {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    //Ellenfel azonositojanak lekerdezese
    Player getOpponent(Player p) const {
        if (p == Player::Player1) return Player::Player2;
        if (p == Player::Player2) return Player::Player1;
        return Player::None;
    }

    //Kigyo megkeresese azonosito alapjan
    Snake* getSnakeById(int id) {
        for (auto& s : snakes) {
            if (s.id == id) return &s;
        }
        return nullptr;
    }

    //Kigyo azonositojanak keresese mezo alapjan
    int getSnakeIdByTile(int tileId) const {
        for (const auto& s : snakes) {
            if (std::find(s.tiles.begin(), s.tiles.end(), tileId) != s.tiles.end()) {
                return s.id;
            }
        }
        return -1;
    }

public:
    const std::vector<Snake>& getSnakes() const { return snakes; }

    GamePhase currentPhase = GamePhase::Placement;
    int movesSinceLastBite = 0; //3 kor = 6 lepes

    SnakeEngine() {
        for (int i = 1; i <= 72; ++i) {
            boardState[i] = Player::None;
        }
    }

    //Vegjatek feltetelek ellenorzese
    Winner checkGameOver() {
        int p1Snakes = 0, p2Snakes = 0;
        int p1MaxLength = 0, p2MaxLength = 0;

        for (const auto& s : snakes) {
            if (s.owner == Player::Player1) {
                p1Snakes++;
                p1MaxLength = std::max(p1MaxLength, s.getLength());
            } else if (s.owner == Player::Player2) {
                p2Snakes++;
                p2MaxLength = std::max(p2MaxLength, s.getLength());
            }
        }

        //teljes megsemmisules
        if (p1Snakes == 0 && p2Snakes > 0) return Winner::Player2;
        if (p2Snakes == 0 && p1Snakes > 0) return Winner::Player1;
        if (p1Snakes == 0 && p2Snakes == 0) return Winner::Tie;

        //mozgaskeptelenseg (csak 1 hosszu kigyok maradtak)
        bool p1Paralyzed = (p1Snakes > 0 && p1MaxLength == 1);
        bool p2Paralyzed = (p2Snakes > 0 && p2MaxLength == 1);

        if (p1Paralyzed && !p2Paralyzed) return Winner::Player2;
        if (p2Paralyzed && !p1Paralyzed) return Winner::Player1;
        if (p1Paralyzed && p2Paralyzed) return Winner::Tie;

        //haromkoros passzivitas ket kigyo eseten
        if (p1Snakes == 1 && p2Snakes == 1 && movesSinceLastBite >= 6) {
            if (p1MaxLength > p2MaxLength) return Winner::Player1;
            if (p2MaxLength > p1MaxLength) return Winner::Player2;
            return Winner::Tie;
        }

        return Winner::None;
    }

    //Ervenyes lerakasi mezok lekerdezese
    std::vector<int> getValidPlacements(Player currentPlayer) {
        std::vector<int> validMoves;
        Player opponent = getOpponent(currentPlayer);

        for (int i = 1; i <= 72; ++i) {
            //csak ures mezore helyezheto
            if (boardState[i] != Player::None) continue;

            bool isNearOpponent = false;
            std::set<int> adjacentMySnakeIds;

            const Tile& currentTile = grid.getTile(i);

            //szomszedok vizsgalata (ellenseges aura es sajat izek)
            for (int neighborId : currentTile.edgeNeighbors) {
                if (neighborId != -1) {
                    Player neighborOwner = boardState[neighborId];
                    if (neighborOwner == opponent) {
                        isNearOpponent = true;
                        break;
                    }
                    else if (neighborOwner == currentPlayer) {
                        adjacentMySnakeIds.insert(getSnakeIdByTile(neighborId));
                    }
                }
            }

            //ellenseg aurajaban tiltott
            if (isNearOpponent) continue;

            validMoves.push_back(i);
        }
        return validMoves;
    }

    //Uj iz lehelyezese a lerakasi fazisban
    bool placeSegment(int tileId, Player p) {
        std::vector<int> valid = getValidPlacements(p);
        if (std::find(valid.begin(), valid.end(), tileId) == valid.end()) {
            return false;
        }

        boardState[tileId] = p;
        bool isPentagon = grid.isPentagon(tileId);

        std::set<int> adjacentMySnakeIds;
        for (int neighborId : grid.getTile(tileId).edgeNeighbors) {
            if (neighborId != -1 && boardState[neighborId] == p) {
                adjacentMySnakeIds.insert(getSnakeIdByTile(neighborId));
            }
        }

        if (adjacentMySnakeIds.empty()) {
            Snake newSnake;
            newSnake.id = nextSnakeId++;
            newSnake.owner = p;
            newSnake.tiles.push_back(tileId);
            newSnake.touchesPentagon = isPentagon;
            newSnake.updateAnatomy(grid);
            snakes.push_back(newSnake);
        }
        else if (adjacentMySnakeIds.size() == 1) {
            int existingId = *adjacentMySnakeIds.begin();
            Snake* existingSnake = getSnakeById(existingId);
            if (existingSnake) {
                existingSnake->tiles.push_back(tileId);
                if (isPentagon) existingSnake->touchesPentagon = true;
                existingSnake->updateAnatomy(grid);
            }
        }
        else {
            Snake mergedSnake;
            mergedSnake.id = nextSnakeId++;
            mergedSnake.owner = p;
            mergedSnake.tiles.push_back(tileId);
            mergedSnake.touchesPentagon = isPentagon;

            for (int snakeId : adjacentMySnakeIds) {
                Snake* oldSnake = getSnakeById(snakeId);
                if (oldSnake) {
                    mergedSnake.tiles.insert(mergedSnake.tiles.end(), oldSnake->tiles.begin(), oldSnake->tiles.end());
                    if (oldSnake->touchesPentagon) {
                        mergedSnake.touchesPentagon = true;
                    }
                }
            }

            mergedSnake.updateAnatomy(grid);

            snakes.erase(std::remove_if(snakes.begin(), snakes.end(),
                [&adjacentMySnakeIds](const Snake& s) {
                    return adjacentMySnakeIds.count(s.id) > 0;
                }), snakes.end());

            snakes.push_back(mergedSnake);
        }

        return true;
    }

    //Lerakasi fazis vegi keszletellenorzes
    bool validatePlayerInventory(Player p) {
        std::vector<int> lengths;

        for (const auto& s : snakes) {
            if (s.owner == p) {
                //minden kigyonak erintenie kell otszoget
                if (!s.touchesPentagon) {
                    return false;
                }

                //anomalia szures
                if (s.isAnomaly > 2) return false;

                lengths.push_back(s.getLength());
            }
        }
        //pontosan 4 kigyo szukseges
        if (lengths.size() != 4) {
            return false;
        }
        //hosszaknak 1, 2, 3 es 4-nek kell lenniuk
        std::sort(lengths.begin(), lengths.end());
        if (lengths[0] != 1 || lengths[1] != 2 || lengths[2] != 3 || lengths[3] != 4) {
            return false;
        }

        return true;
    }

    //Visszaadja a kivalasztott fejhez kozvetlenul csatlakozo nyakat
    int getConnectedNeck(const Snake& s, int headId) {
        if (s.getLength() < 2) return -1;

        for (int t : s.tiles) {
            if (t != headId) {
                const auto& neighbors = grid.getTile(headId).edgeNeighbors;
                if (std::find(neighbors.begin(), neighbors.end(), t) != neighbors.end()) {
                    return t;
                }
            }
        }
        return -1;
    }

    enum class MoveType { Invalid, Step, Nod };

    //Meghatarozza a lepes tipusat a mezo geometriaja alapjan
    MoveType determineMoveType(int headId, int neckId, int targetId) {
        const Tile& headTile = grid.getTile(headId);

        if (std::find(headTile.edgeNeighbors.begin(), headTile.edgeNeighbors.end(), targetId) == headTile.edgeNeighbors.end()) {
            return MoveType::Invalid; //nem lapszomszed
        }
        if (targetId == neckId) return MoveType::Invalid; //nyakra nem lephet vissza

        if (grid.isPentagon(headId)) {
            //otszogrol barmely nem-nyak lapszomszedra kuszhat
            return MoveType::Step;
        } else {
            //hatszogrol egyenes kuszas vagy biccentes
            const Tile& neckTile = grid.getTile(neckId);
            bool targetIsAdjacentToNeck = (std::find(neckTile.edgeNeighbors.begin(), neckTile.edgeNeighbors.end(), targetId) != neckTile.edgeNeighbors.end());

            if (targetIsAdjacentToNeck) return MoveType::Nod; //biccentes

            int oppositeToNeck = grid.getOppositeNeighbor(headId, neckId);
            if (targetId == oppositeToNeck) return MoveType::Step; //egyenes kuszas

            return MoveType::Invalid;
        }
    }

    //Mozgasi fazis fo fuggvenye
    bool processMovement(int headId, int targetId, Player currentPlayer) {
        bool biteOccurred = false;
        int currentSnakeId = -1;
        Snake* s = nullptr;
        for (auto& snake : snakes) {
            if (snake.owner == currentPlayer) {
                std::vector<int> validHeads = snake.getValidHeads();
                if (std::find(validHeads.begin(), validHeads.end(), headId) != validHeads.end()) {
                    s = &snake;
                    currentSnakeId = s->id; //id mentese az ujra-lekerdezeshez
                    break;
                }
            }
        }

        if (!s) { std::cout << "Hiba: Ez a mezo nem a te hernyod feje!\n"; return false; }
        if (s->getLength() == 1) { std::cout << "Hiba: Az 1 hosszu hernyo nem mozoghat!\n"; return false; }
        if (s->isAnomaly) { std::cout << "Hiba: Ez a hernyo ANOMALIA (Y-alak/Hurok) allapotban van! Elobb gyogyitanod kell (iz levagasa)!\n"; return false; }

        int neckId = getConnectedNeck(*s, headId);

        MoveType type = determineMoveType(headId, neckId, targetId);
        if (type == MoveType::Invalid) {
            std::cout << "Hiba: Hatszogon csak egyenesen haladhatsz, vagy biccenthetsz!\n";
            return false;
        }

        //felszabadulo mezo meghatarozasa
        int tailToRemove = -1;
        if (type == MoveType::Step) {
            tailToRemove = (headId == s->tiles.front()) ? s->tiles.back() : s->tiles.front();
        }
        else if (type == MoveType::Nod) {
            tailToRemove = headId;
        }

        //utkozesvizsgalat es harapas kezelese
        if (boardState[targetId] != Player::None && targetId != tailToRemove) {

            if (boardState[targetId] == currentPlayer) {
                std::cout << "Hiba: Nem lephetsz a sajat hernyodra!\n";
                return false;
            }
            else if (boardState[targetId] == getOpponent(currentPlayer)) {
                std::cout << ">> HARAPAS!\n";
                biteOccurred = true;
                int victimSnakeId = getSnakeIdByTile(targetId);
                Snake* victim = getSnakeById(victimSnakeId);

                if (victim) {
                    //celmezo torlese a megtamadott kigyobol
                    victim->tiles.erase(std::remove(victim->tiles.begin(), victim->tiles.end(), targetId), victim->tiles.end());
                    boardState[targetId] = Player::None;

                    if (victim->tiles.empty()) {
                        snakes.erase(std::remove_if(snakes.begin(), snakes.end(), [victimSnakeId](const Snake& snake){ return snake.id == victimSnakeId; }), snakes.end());
                    } else {
                        //ketteszakadas vizsgalata bfs komponenskeresessel
                        std::vector<std::vector<int>> components;
                        std::set<int> remaining(victim->tiles.begin(), victim->tiles.end());

                        while (!remaining.empty()) {
                            int start = *remaining.begin();
                            std::vector<int> comp;
                            std::vector<int> q = {start};
                            remaining.erase(start);
                            int qHead = 0;

                            while (qHead < q.size()) {
                                int curr = q[qHead++];
                                comp.push_back(curr);
                                for (int n : grid.getTile(curr).edgeNeighbors) {
                                    if (n != -1 && remaining.count(n)) {
                                        q.push_back(n);
                                        remaining.erase(n);
                                    }
                                }
                            }
                            components.push_back(comp);
                        }

                        //elso komponens marad a regi kigyoban
                        victim->tiles = components[0];
                        victim->updateAnatomy(grid);

                        //tovabbi leszakadt reszek uj kigyokkent jonnek letre
                        for (size_t i = 1; i < components.size(); ++i) {
                            Snake newSnake;
                            newSnake.id = nextSnakeId++;
                            newSnake.owner = getOpponent(currentPlayer);
                            newSnake.tiles = components[i];

                            newSnake.touchesPentagon = false;
                            for (int t : newSnake.tiles) if (grid.isPentagon(t)) newSnake.touchesPentagon = true;

                            newSnake.updateAnatomy(grid);
                            snakes.push_back(newSnake);
                        }
                    }

                    //mutato ujra-lekerdezese vektor modositasa utan
                    s = getSnakeById(currentSnakeId);
                }
            }
        }

        //mozgas vegrehajtasa a tablan es a vektorban
        std::vector<int> simulatedBody = s->tiles;

        if (type == MoveType::Step) {
            simulatedBody.erase(std::remove(simulatedBody.begin(), simulatedBody.end(), tailToRemove), simulatedBody.end());

            if (headId == s->tiles.front()) simulatedBody.insert(simulatedBody.begin(), targetId);
            else simulatedBody.push_back(targetId);
        }
        else if (type == MoveType::Nod) {
            if (headId == s->tiles.front()) simulatedBody.front() = targetId;
            else simulatedBody.back() = targetId;
        }

        boardState[tailToRemove] = Player::None;
        boardState[targetId] = currentPlayer;
        s->tiles = simulatedBody;

        //osszeolvadas (fuzio) sajat kigyoval
        std::set<int> snakesToMerge;
        for (int t : s->tiles) {
            for (int n : grid.getTile(t).edgeNeighbors) {
                if (n != -1 && boardState[n] == currentPlayer) {
                    int neighborSnakeId = getSnakeIdByTile(n);
                    if (neighborSnakeId != s->id && neighborSnakeId != -1) {
                        snakesToMerge.insert(neighborSnakeId);
                    }
                }
            }
        }

        if (!snakesToMerge.empty()) {
            std::cout << ">> OSSZEOLVADAS SAJAT HERNYOVAL!\n";
            for (int mId : snakesToMerge) {
                Snake* mSnake = getSnakeById(mId);
                if (mSnake) {
                    s->tiles.insert(s->tiles.end(), mSnake->tiles.begin(), mSnake->tiles.end());
                    if (mSnake->touchesPentagon) s->touchesPentagon = true;
                }
            }

            snakes.erase(std::remove_if(snakes.begin(), snakes.end(),
                [&snakesToMerge](const Snake& snake) {
                    return snakesToMerge.count(snake.id) > 0;
                }), snakes.end());

            s = getSnakeById(currentSnakeId);
        }

        //anatomia es otszog-erintes frissitese
        s->updateAnatomy(grid);

        bool hasPentagon = false;
        for (int t : s->tiles) {
            if (grid.isPentagon(t)) hasPentagon = true;
        }
        s->touchesPentagon = hasPentagon;

        //szamlalo frissitese
        if (biteOccurred) movesSinceLastBite = 0;
        else movesSinceLastBite++;

        return true;
    }

    //Anomalia gyogyitasa kivalasztott iz eltavolitasaval
    bool healAnomaly(int tileId, Player currentPlayer) {
        int snakeId = getSnakeIdByTile(tileId);
        if (snakeId == -1) return false;

        Snake* s = getSnakeById(snakeId);
        //csak sajat, anomalias kigyo ize tavolithato el
        if (!s || s->owner != currentPlayer || !s->isAnomaly) return false;

        //mezo torlese a kigyobol es a tablarol
        s->tiles.erase(std::remove(s->tiles.begin(), s->tiles.end(), tileId), s->tiles.end());
        boardState[tileId] = Player::None;

        if (s->tiles.empty()) {
            snakes.erase(std::remove_if(snakes.begin(), snakes.end(),
                [snakeId](const Snake& snake){ return snake.id == snakeId; }), snakes.end());
            return true;
        }

        //ketteszakadas vizsgalata bfs-sel
        std::vector<std::vector<int>> components;
        std::set<int> remaining(s->tiles.begin(), s->tiles.end());

        while (!remaining.empty()) {
            int start = *remaining.begin();
            std::vector<int> comp;
            std::vector<int> q = {start};
            remaining.erase(start);
            int qHead = 0;

            while (qHead < q.size()) {
                int curr = q[qHead++];
                comp.push_back(curr);
                for (int n : grid.getTile(curr).edgeNeighbors) {
                    if (n != -1 && remaining.count(n)) {
                        q.push_back(n);
                        remaining.erase(n);
                    }
                }
            }
            components.push_back(comp);
        }

        //elso darab marad a regi kigyoban
        s->tiles = components[0];
        s->touchesPentagon = false;
        for (int t : s->tiles) if (grid.isPentagon(t)) s->touchesPentagon = true;
        s->updateAnatomy(grid);

        //tovabbi darabok uj kigyokkent jonnek letre
        for (size_t i = 1; i < components.size(); ++i) {
            Snake newSnake;
            newSnake.id = nextSnakeId++;
            newSnake.owner = currentPlayer;
            newSnake.tiles = components[i];

            newSnake.touchesPentagon = false;
            for (int t : newSnake.tiles) if (grid.isPentagon(t)) newSnake.touchesPentagon = true;

            newSnake.updateAnatomy(grid);
            snakes.push_back(newSnake);
        }

        movesSinceLastBite++;
        return true;
    }

    //Elore definialt szabalyos tesztpalya betoltese
    void setupTestBoard() {
        //1. jatekos
        placeSegment(1, Player::Player1);

        placeSegment(13, Player::Player1);
        placeSegment(14, Player::Player1);

        placeSegment(25, Player::Player1);
        placeSegment(26, Player::Player1);
        placeSegment(28, Player::Player1);

        placeSegment(37, Player::Player1);
        placeSegment(38, Player::Player1);
        placeSegment(40, Player::Player1);
        placeSegment(21, Player::Player1);

        //2. jatekos
        placeSegment(67, Player::Player2);

        placeSegment(55, Player::Player2);
        placeSegment(56, Player::Player2);

        placeSegment(43, Player::Player2);
        placeSegment(44, Player::Player2);
        placeSegment(46, Player::Player2);

        placeSegment(31, Player::Player2);
        placeSegment(32, Player::Player2);
        placeSegment(34, Player::Player2);
        placeSegment(53, Player::Player2);

        currentPhase = GamePhase::Movement;
    }

    //Adott jatekos kigyoianak kiiratasa konzolra
    void printPlayerSnakes(Player p) {
        std::cout << "Jatekos " << (p == Player::Player1 ? "1" : "2") << " kigyoi:\n";
        for (const auto& s : snakes) {
            if (s.owner == p) {
                std::cout << " - Kigyo ID: " << s.id
                          << " | Hossz: " << s.getLength()
                          << " | Erint otszoget: " << (s.touchesPentagon ? "Igen" : "Nem")
                          << "\n   Mezok: ";
                for (int t : s.tiles) std::cout << t << " ";
                std::cout << "\n   Fejek (Valid): ";
                for (int h : s.getValidHeads()) std::cout << h << " ";
                std::cout << "\n";
            }
        }
        std::cout << "-----------------------\n";
    }

    //Interaktiv konzolos jatekmenet futtatasa
    void runConsoleGame() {
        Player currentPlayer = Player::Player1;

        std::cout << "========================================\n";
        std::cout << "   FULLERENE SNAKE - INDITAS\n";
        std::cout << "========================================\n";
        std::cout << "Szeretned atugrani a lerakast es egy KESZ TESZTPALYAVAL inditani a mozgas fázist? (i/n): ";

        char choice;
        std::cin >> choice;

        if (choice == 'i' || choice == 'I') {
            setupTestBoard();
            std::cout << "\n>>> TESZTPALYA SIKERESEN BETOLTVE! Ugras a mozgasra... <<<\n";
        }
        else {
            //lerakasi fazis
            int turnCount = 1;
            const int MAX_TURNS = 20;

            std::cout << "\nUtmutato a lerakashoz:\n";
            std::cout << " - Irj be egy mezo szamot (1-72).\n";
            std::cout << " - Irj be '-1'-et, ha latni akarod a valid mezoket.\n";
            std::cout << " - Irj be '0'-t a kilepeshez.\n";

            while (turnCount <= MAX_TURNS) {
                std::vector<int> validMoves = getValidPlacements(currentPlayer);

                if (validMoves.empty()) {
                    std::cout << "\n>>> GAME OVER! <<<\n";
                    std::cout << "Jatekos " << (currentPlayer == Player::Player1 ? "1" : "2") << " beszorult!\n";
                    return;
                }

                int tileId;
                bool validPlacement = false;

                while (!validPlacement) {
                    std::cout << "\n--- LERAKASI KOR " << turnCount << "/" << MAX_TURNS << " ---\n";
                    std::cout << "Jatekos " << (currentPlayer == Player::Player1 ? "1 (FEHER)" : "2 (FEKETE)") << " jon.\nHova raksz izt?: ";

                    if (!(std::cin >> tileId)) { clearCin(); continue; }
                    if (tileId == 0) return;
                    if (tileId == -1) {
                        std::cout << "Valid mezok: ";
                        for (int m : validMoves) std::cout << m << " "; std::cout << "\n";
                        continue;
                    }

                    if (placeSegment(tileId, currentPlayer)) {
                        validPlacement = true;
                        std::cout << ">> Sikeres lehelyezes a(z) " << tileId << "-es mezore!\n";
                    } else {
                        std::cout << ">> SZABALYTALAN LEPES! (Aura, utkozes, vagy tul hosszu)\n";
                    }
                }

                printPlayerSnakes(currentPlayer);
                currentPlayer = (currentPlayer == Player::Player1) ? Player::Player2 : Player::Player1;
                turnCount++;
            }

            //utolagos keszletellenorzes
            std::cout << "\n========================================\n";
            std::cout << "Biroi ellenorzes (Inventory validacio)...\n";

            bool p1Valid = validatePlayerInventory(Player::Player1);
            bool p2Valid = validatePlayerInventory(Player::Player2);

            std::cout << "Jatekos 1: " << (p1Valid ? "SZABALYOS" : "SZABALYTALAN") << "\n";
            std::cout << "Jatekos 2: " << (p2Valid ? "SZABALYOS" : "SZABALYTALAN") << "\n";

            if (p1Valid && p2Valid) {
                std::cout << ">> MINDKET JATEKOS SIKERES! Indulhat a mozgas... <<\n";
                currentPhase = GamePhase::Movement;
            } else {
                std::cout << ">> GAME OVER! Valaki elrontotta a 1,2,3,4-es keszletet vagy Y-elagazast epitett! <<\n";
                return;
            }
        }

        //mozgasi es harci fazis
        currentPlayer = Player::Player1;
        int moveTurnCount = 1;

        while (currentPhase == GamePhase::Movement) {
            std::cout << "\n========================================\n";
            std::cout << "--- MOZGAS FAZIS | KOR " << moveTurnCount << " ---\n";

            bool validMove = false;
            while (!validMove) {
                std::cout << "Jatekos " << (currentPlayer == Player::Player1 ? "1 (FEHER)" : "2 (FEKETE)") << " jon.\n";
                printPlayerSnakes(currentPlayer);

                //anomalia ellenorzese es kotelezo gyogyitasa
                bool hasAnomaly = false;
                for (const auto& s : snakes) {
                    if (s.owner == currentPlayer && s.isAnomaly) {
                        hasAnomaly = true;
                        break;
                    }
                }

                if (hasAnomaly) {
                    std::cout << "\n=======================================================\n";
                    std::cout << ">>> FIGYELEM! ANOMALIAS HERNYOD (Y-ALAK/HUROK) VAN! <<<\n";
                    std::cout << "Ebben a korben nem mozoghatsz! Egy izt el kell tavolitanod\n";
                    std::cout << "az anomalias kigyodbol, hogy megprobald meggyogyitani.\n";
                    std::cout << "=======================================================\n";

                    bool healed = false;
                    while (!healed) {
                        std::cout << "Melyik mezot vágod le az anomalias kigyodbol? (0 kilep): ";
                        int tileToRemove;
                        if (!(std::cin >> tileToRemove)) { clearCin(); continue; }
                        if (tileToRemove == 0) { currentPhase = GamePhase::GameOver; break; }

                        if (healAnomaly(tileToRemove, currentPlayer)) {
                            std::cout << ">> SIKERES METSZES! Ebben a korben mar nem mozoghatsz.\n";
                            healed = true;
                        } else {
                            std::cout << ">> Hibas mezo! Csak a SAJAT, ANOMALIAS kigyod izet tavolithatod el!\n";
                        }
                    }

                    if (currentPhase == GamePhase::GameOver) break;

                    validMove = true;
                    continue;
                }

                //kigyo kivalasztasa id alapjan
                std::cout << "Add meg a kigyo ID-t amivel lepni szeretnel (0 kilep): ";
                int selectedSnakeId;
                if (!(std::cin >> selectedSnakeId)) { clearCin(); continue; }
                if (selectedSnakeId == 0) { currentPhase = GamePhase::GameOver; break; }

                Snake* activeSnake = nullptr;
                for (auto& s : snakes) {
                    if (s.owner == currentPlayer && s.id == selectedSnakeId) {
                        activeSnake = &s;
                        break;
                    }
                }

                if (!activeSnake) {
                    std::cout << "Hiba: Nincs ilyen ID-ju kigyod!\n";
                    continue;
                }
                if (activeSnake->isAnomaly) {
                    std::cout << "Hiba: Ez a hernyo ANOMALIA (Y-alak) allapotban van! Ezt gyogyitani kell majd.\n";
                    continue;
                }
                if (activeSnake->getLength() == 1) {
                    std::cout << "Hiba: 1 hosszu kigyo nem mozoghat!\n";
                    continue;
                }

                //fej kivalasztasa
                std::vector<int> validHeads = activeSnake->getValidHeads();
                int selectedHead = validHeads[0];

                if (validHeads.size() > 1) {
                    std::cout << "Valaszthato fejek ehhez a kigyohoz: ";
                    for (int h : validHeads) std::cout << h << " ";
                    std::cout << "\nMelyik FEJJEL szeretnel lepni? ";
                    if (!(std::cin >> selectedHead)) { clearCin(); continue; }

                    if (std::find(validHeads.begin(), validHeads.end(), selectedHead) == validHeads.end()) {
                        std::cout << "Hibas fej valasztas!\n";
                        continue;
                    }
                } else {
                    std::cout << ">> Automatikusan kivalasztott FEJ: " << selectedHead << "\n";
                }

                //nyak kivalasztasa
                std::vector<int> validNecks = activeSnake->getValidNecks(selectedHead);
                int selectedNeck = validNecks[0];

                if (validNecks.size() > 1) {
                    std::cout << "Tobb lehetseges fonal (nyak) is tartozik ehhez a fejhez: ";
                    for (int n : validNecks) std::cout << n << " ";
                    std::cout << "\nMelyik legyen a NYAK? ";
                    if (!(std::cin >> selectedNeck)) { clearCin(); continue; }

                    if (std::find(validNecks.begin(), validNecks.end(), selectedNeck) == validNecks.end()) {
                        std::cout << "Hibas nyak valasztas!\n";
                        continue;
                    }
                } else {
                    std::cout << ">> Automatikusan kivalasztott NYAK: " << selectedNeck << "\n";
                }

                //farok kivalasztasa
                std::vector<int> validTails = activeSnake->getValidTails(selectedHead, selectedNeck);
                int selectedTail = validTails[0];

                if (validTails.size() > 1) {
                    std::cout << "Tobb lehetseges farok is tartozik ehhez a fonalhoz: ";
                    for (int t : validTails) std::cout << t << " ";
                    std::cout << "\nMelyik legyen a FAROK ami felhuzodik mozgasnal? ";
                    if (!(std::cin >> selectedTail)) { clearCin(); continue; }

                    if (std::find(validTails.begin(), validTails.end(), selectedTail) == validTails.end()) {
                        std::cout << "Hibas farok valasztas!\n";
                        continue;
                    }
                } else {
                    std::cout << ">> Automatikusan kivalasztott FAROK: " << selectedTail << "\n";
                }

                //anatomia rogzitese
                activeSnake->lockPhysicalAnatomy(selectedHead, selectedNeck, selectedTail);

                //celmezo bekerese es mozgas vegrehajtasa
                std::cout << "\nHova szeretnel lepni/biccenteni a " << selectedHead << "-es fejjel? (0 kilep): ";
                int targetTile;
                if (!(std::cin >> targetTile)) { clearCin(); continue; }
                if (targetTile == 0) { currentPhase = GamePhase::GameOver; break; }

                bool success = processMovement(selectedHead, targetTile, currentPlayer);

                if (success) {
                    validMove = true;
                    std::cout << ">> SIKERES LEPES!\n";
                } else {
                    std::cout << ">> Kerek egy uj, szabalyos lepest!\n\n";
                }
            }

            if (currentPhase == GamePhase::GameOver) break;

            //korvaltas
            currentPlayer = (currentPlayer == Player::Player1) ? Player::Player2 : Player::Player1;
            moveTurnCount++;

            Winner currentWinner = checkGameOver();
            if (currentWinner != Winner::None) {
                std::cout << "\n=======================================================\n";
                std::cout << ">>> JATEK VEGE! <<<\n";

                if (currentWinner == Winner::Player1) {
                    std::cout << "GYOZTES: Jatekos 1 (FEHER)!\n";
                } else if (currentWinner == Winner::Player2) {
                    std::cout << "GYOZTES: Jatekos 2 (FEKETE)!\n";
                } else {
                    std::cout << "EREDMENY: DONTETLEN!\n";
                }
                std::cout << "=======================================================\n";
                currentPhase = GamePhase::GameOver;
                break;
            }
        }

        std::cout << "\nJatek kilep.\n";
    }

    //Lerakasi fazis automatikus integracios tesztjei
    static void runPlacementTestsToFile(const std::string& filename) {
        std::ofstream out(filename);
        if (!out.is_open()) {
            std::cerr << "Hiba: Nem sikerult letrehozni a teszt fajlt!\n";
            return;
        }

        out << "LERAKASI FAZIS - AUTOMATIKUS TESZTEK\n\n";

        //1. teszt: lapszomszed es utkozes
        out << "1. TESZT: Lapszomszed es Utkozes\n";
        SnakeEngine e1;
        bool t1_succ = e1.placeSegment(1, Player::Player1);
        bool t1_f1 = e1.placeSegment(1, Player::Player2);
        bool t1_f2 = e1.placeSegment(2, Player::Player2);

        out << "  1. lepes: player1 letesz egy izt az 1-es mezore -> " << (t1_succ ? "SIKERES" : "HIBA") << "\n";
        out << "  2. lepes: plyaer2 letesz egy izt az 1-es mezore -> " << (!t1_f1 ? "BLOKKOLVA (Foglalt)" : "HIBA") << "\n";
        out << "  3. lepes: player2 letesz egy izt a 2-es mezore -> " << (!t1_f2 ? "BLOKKOLVA (lapszomszed)" : "HIBA") << "\n\n";

        //2. teszt: alakzat engedelyezese lerakasnal
        out << "2. TESZT: Alakzat engedelyezese a lerakasnal (hurok/y)\n";
        SnakeEngine e2;
        e2.placeSegment(31, Player::Player2);
        e2.placeSegment(32, Player::Player2);
        e2.placeSegment(34, Player::Player2);
        bool t2_succ = e2.placeSegment(33, Player::Player2);

        out << "  player2 meglevo kigyoja: 31, 32, 34\n";
        out << "  lepes a 33-as mezore (hurok/Y) -> " << (t2_succ ? "SIKERES (Engedelyezve)" : "HIBA") << "\n\n";

        //3. teszt: anatomiai halmazok generalasa
        out << "3.TESZT: Anatomiai halmazok generalasa\n";
        SnakeEngine e3;
        e3.placeSegment(31, Player::Player2);
        e3.placeSegment(32, Player::Player2);
        e3.placeSegment(34, Player::Player2);

        for (const auto& s : e3.snakes) {
            if (s.getLength() == 3) {
                out << "  Kigyo ID: " << s.id << " (Hossz: " << s.getLength() << ")\n";
                out << "    Mezok:  "; for (int x : s.tiles) out << x << " "; out << "\n";
                out << "    Valid Paths Count: " << s.validPaths.size() << "\n";

                bool t3_pass = (s.getValidHeads().size() == 2 && !s.isAnomaly);
                out << "  Eredmeny: " << (t3_pass ? "HELYES" : "HIBAS") << "\n\n";
            }
        }

        //4. teszt: otszog-erintes oroklodese
        out << "4. TESZT: Otszog-erintes oroklodese\n";
        SnakeEngine e4;
        e4.placeSegment(8, Player::Player1);
        e4.placeSegment(7, Player::Player1);

        for (const auto& s : e4.snakes) {
            if (s.getLength() == 2) {
                out << "  player1 osszeolvadt kigyoja (8, 7)\n";
                out << "  Otszoget erint: " << (s.touchesPentagon ? "IGEN" : "NEM (Hiba)") << "\n\n";
            }
        }

        //5. teszt: hosszak ellenorzese
        out << "5. TESZT: Hosszak ellenorzese\n";
        SnakeEngine e5;

        Snake s1; s1.owner = Player::Player1; s1.touchesPentagon = true; s1.tiles = {1};
        Snake s2; s2.owner = Player::Player1; s2.touchesPentagon = true; s2.tiles = {13, 14};
        Snake s3; s3.owner = Player::Player1; s3.touchesPentagon = true; s3.tiles = {25, 26, 28};
        Snake s4; s4.owner = Player::Player1; s4.touchesPentagon = true; s4.tiles = {37, 38, 40, 22};
        s1.updateAnatomy(e5.grid); s2.updateAnatomy(e5.grid); s3.updateAnatomy(e5.grid); s4.updateAnatomy(e5.grid);
        e5.snakes.insert(e5.snakes.end(), {s1, s2, s3, s4});

        Snake s5; s5.owner = Player::Player2; s5.touchesPentagon = true; s5.tiles = {67};
        Snake s6; s6.owner = Player::Player2; s6.touchesPentagon = true; s6.tiles = {55};
        Snake s7; s7.owner = Player::Player2; s7.touchesPentagon = true; s7.tiles = {43, 44, 46, 11};
        Snake s8; s8.owner = Player::Player2; s8.touchesPentagon = true; s8.tiles = {31, 32, 34, 53};
        s5.updateAnatomy(e5.grid); s6.updateAnatomy(e5.grid); s7.updateAnatomy(e5.grid); s8.updateAnatomy(e5.grid);
        e5.snakes.insert(e5.snakes.end(), {s5, s6, s7, s8});

        bool p1_val = e5.validatePlayerInventory(Player::Player1);
        bool p2_val = e5.validatePlayerInventory(Player::Player2);

        out << "  plaer 1 kigyo hosszak: 1, 2, 3, 4: \n";
        out << " {1}, {13, 14}, {25, 26, 28}, {37, 38, 40, 22}\n";
        out << "  Ellenorzes: " << (p1_val ? "SZABALYOS" : "SZABALYTALAN") << "\n\n";
        out << "  player 2 kigyo hosszak: 1, 1, 4, 4: \n";
        out << " {67}, {55}, {43, 44, 46, 11}, {31, 32, 34, 53}\n";
        out << "  Ellenorzes: " << (!p2_val ? "SZABALYTALAN" : "SZABALYOS (Hiba)") << "\n\n";

        //6. teszt: egyenesseg ellenorzese
        out << "6. TESZT: Egyenesseg ellenorzese\n";
        SnakeEngine e6;
        Snake e6_s1; s1.owner = Player::Player1; s1.touchesPentagon = true; s1.tiles = {1};
        Snake e6_s2; s2.owner = Player::Player1; s2.touchesPentagon = true; s2.tiles = {13, 14};
        Snake e6_s3; s3.owner = Player::Player1; s3.touchesPentagon = true; s3.tiles = {25, 26, 28};
        Snake e6_s4; s4.owner = Player::Player1; s4.touchesPentagon = true; s4.tiles = {37, 38, 40, 41};

        e6_s1.updateAnatomy(e6.grid); e6_s2.updateAnatomy(e6.grid); e6_s3.updateAnatomy(e6.grid); e6_s4.updateAnatomy(e6.grid);
        e6.snakes.insert(e6.snakes.end(), {e6_s1, e6_s2, e6_s3, e6_s4});

        bool p1_val_shape = e6.validatePlayerInventory(Player::Player1);

        out << "  player 1 kigyo hosszak: 1, 2, 3, 4, DE a 4-es kigyo Y-alaku!\n";
        out << " {1}, {13, 14}, {25, 26, 28}, {37, 38, 40, 41}\n";
        out << "  Ellenorzes: " << (!p1_val_shape ? "SZABALYTALAN (Helyesen kiszurte az elagazast)" : "SZABALYOS (Hiba)") << "\n\n";

        out << "TESZTEK BEFEJEZVE.\n";
        out.close();
    }

    //Mozgasi fazis automatikus integracios tesztjei
    static void runMovementTestsToFile(const std::string& filename) {
        std::ofstream out(filename);
        if (!out.is_open()) {
            std::cerr << "Hiba: Nem sikerult letrehozni a mozgas teszt fajlt!\n";
            return;
        }

        out << "MOZGASI FAZIS - AUTOMATIKUS TESZTEK\n";
        out << "===================================\n\n";

        //1. teszt: hatszogrol valo mozgas
        out << "1. TESZT: HATSZOGROL VALO MOZGAS (BICCENTES ES KUSZAS)\n";
        SnakeEngine e1;
        e1.placeSegment(4, Player::Player1);
        e1.placeSegment(1, Player::Player1);
        e1.placeSegment(2, Player::Player1);
        e1.placeSegment(8, Player::Player1);
        e1.currentPhase = GamePhase::Movement;

        out << "  Kezdo kigyo: {4, 1, 2, 8} (Fej: 4, Nyak: 1, Farok: 8)\n";

        bool t1_bad_dir = e1.processMovement(4, 20, Player::Player1);
        out << "  [HELYTELEN] Iranytalan lepes (4 -> 20): "
            << (t1_bad_dir ? "Engedte (HIBA)" : "Blokkolva (HELYES)") << "\n";

        bool t1_bad_head = e1.processMovement(2, 6, Player::Player1);
        out << "  [HELYTELEN] Kozepso izrol lepes (2 -> 6): "
            << (t1_bad_head ? "Engedte (HIBA)" : "Blokkolva (HELYES)") << "\n";

        bool t1_nod = e1.processMovement(4, 5, Player::Player1);
        out << "  [HELYES] Biccentes hatszogrol (4 -> 5): "
            << (t1_nod ? "SIKERES" : "HIBA") << "\n";

        bool t1_step = e1.processMovement(5, 30, Player::Player1);
        out << "  [HELYES] Kuszas hatszogrol (5 -> 30): "
            << (t1_step ? "SIKERES" : "HIBA") << "\n";

        if (Snake* s1 = e1.getSnakeById(1)) {
            out << "  Vegso mezok: ";
            for (int t : s1->tiles) out << t << " ";
            out << "(Vart: 30, 5, 1, 2)\n\n";
        }

        //2. teszt: otszogrol valo mozgas
        out << "2. TESZT: OTSZOGROL VALO MOZGAS (KUSZAS)\n";
        SnakeEngine e2;
        e2.placeSegment(1, Player::Player1);
        e2.placeSegment(2, Player::Player1);
        e2.placeSegment(8, Player::Player1);
        e2.placeSegment(9, Player::Player1);
        e2.currentPhase = GamePhase::Movement;

        out << "  Kezdo kigyo: {1, 2, 8, 9} (Fej: 1 [otszog], Nyak: 2, Farok: 9)\n";

        bool t2_neck = e2.processMovement(1, 2, Player::Player1);
        out << "  [HELYTELEN] Visszalepes nyakra (1 -> 2): "
            << (t2_neck ? "Engedte (HIBA)" : "Blokkolva (Helyes)") << "\n";

        bool t2_far = e2.processMovement(1, 14, Player::Player1);
        out << "  [HELYTELEN] Nem szomszedos mezore (1 -> 14): "
            << (t2_far ? "Engedte (HIBA)" : "Blokkolva (Helyes)") << "\n";

        bool t2_step = e2.processMovement(1, 6, Player::Player1);
        out << "  [HELYES] Kuszas otszogrol (1 -> 6): "
            << (t2_step ? "SIKERES" : "HIBA") << "\n";

        if (Snake* s2 = e2.getSnakeById(1)) {
            out << "  Vegso mezok: ";
            for (int t : s2->tiles) out << t << " ";
            out << "(Vart: 6, 1, 2, 8)\n\n";
        }

        //3. teszt: sajat foglalt mezore lepes tiltasa
        out << "3. TESZT: LEPES SAJAT FOGLALT MEZORE\n";
        SnakeEngine e3;
        e3.placeSegment(1, Player::Player1);
        e3.placeSegment(2, Player::Player1);
        e3.placeSegment(3, Player::Player1);
        e3.placeSegment(4, Player::Player1);
        e3.currentPhase = GamePhase::Movement;

        out << "  Kezdo kigyo: {1, 2, 3, 4} \n";

        bool t3_self = e3.processMovement(4, 1, Player::Player1);
        out << "  [HELYTELEN] Sajat foglalt mezore lepes (4 -> 1): "
            << (!t3_self ? "BLOKKOLVA (Helyes)" : "HIBA (Engedte)") << "\n\n";

        //4. teszt: osszeolvadas mozgas kozben
        out << "4. TESZT: OSSZEOLVADAS (FUZIO) MOZGAS KOZBEN\n";
        SnakeEngine e5;
        e5.placeSegment(1, Player::Player1);
        e5.placeSegment(6, Player::Player1);
        e5.placeSegment(13, Player::Player1);
        e5.placeSegment(14, Player::Player1);
        e5.currentPhase = GamePhase::Movement;

        out << "  Kezdetben: Kigyo [A]: {1, 6}, Kigyo [B]: {13, 14}. Kigyok szama: " << e5.snakes.size() << "\n";
        bool t5_fuse = e5.processMovement(1, 2, Player::Player1);
        out << "  [HELYES] Lepes es osszeolvadas (1 -> 2, szomszedos 14-gyel): "
            << (t5_fuse ? "SIKERES" : "HIBA") << "\n";
        out << "  Kigyok szama fuzio utan: " << e5.snakes.size() << " (Vart: 1)\n\n";

        //5. teszt: harapas vegponton es ketteszakadas
        out << "5. TESZT: HARAPAS (MEGROVIDULES ES KETTESZAKADAS)\n";
        SnakeEngine e6;
        e6.placeSegment(5, Player::Player1);
        e6.placeSegment(32, Player::Player1);
        e6.placeSegment(31, Player::Player1);
        e6.placeSegment(34, Player::Player1);
        out << "  Kezdo kigyo [Player1]: {5, 32, 31, 34} (Fej: 5 [hatszog], Nyak: 32, Farok: 34)\n";

        e6.placeSegment(25, Player::Player2);
        e6.placeSegment(26, Player::Player2);
        e6.placeSegment(4, Player::Player2);
        e6.placeSegment(1, Player::Player2);
        e6.placeSegment(2, Player::Player2);
        e6.currentPhase = GamePhase::Movement;

        out << "  Kezdo kigyo [Player2]: {25, 26, 4, 2, 1} \n";

        bool t6_split = e6.processMovement(5, 4, Player::Player1);
        int p2Count = 0;
        for (const auto& s : e6.snakes) if (s.owner == Player::Player2) p2Count++;
        out << "  [HELYES] Harapas kozepen (5 -> 4): " << (t6_split ? "SIKERES" : "HIBA") << "\n";
        out << "  Player2 kigyoina szama ketteszakadas utan: " << p2Count << " (Vart: 2 -> {25,26} es {1,2})\n";

        bool t6_end = e6.processMovement(4, 1, Player::Player1);
        out << "  [HELYES] Harapas vegponton (4 -> 1): " << (t6_end ? "SIKERES" : "HIBA") << "\n\n";

        //6. teszt: anomalia osszeolvadassal es gyogyitas
        out << "6. TESZT: ANOMALIA OSSZEOLVADASSAL ES GYOGYITAS\n";
        SnakeEngine e7;
        e7.placeSegment(23, Player::Player1);
        e7.placeSegment(24, Player::Player1);
        e7.placeSegment(8, Player::Player1);
        e7.placeSegment(2, Player::Player1);
        e7.placeSegment(1, Player::Player1);
        e7.placeSegment(5, Player::Player1);
        e7.placeSegment(32, Player::Player1);
        e7.currentPhase = GamePhase::Movement;

        e7.processMovement(24, 4, Player::Player1);
        bool anomCreated = false;
        for (const auto& s : e7.snakes) if (s.isAnomaly) anomCreated = true;
        out << "  [HELYES] Anomalia letrejott osszeolvadassal (24 -> 4): "
            << (anomCreated ? "IGEN (Helyes)" : "NEM (Hiba)") << "\n";

        bool t7_moveBlocked = e7.processMovement(32, 31, Player::Player1);
        out << "  [HELYTELEN] Mozgas anomalia alatt: "
            << (!t7_moveBlocked ? "BLOKKOLVA (Helyes)" : "HIBA (Engedte)") << "\n";

        e7.healAnomaly(8, Player::Player1);
        bool stillAnom = false;
        for (const auto& s : e7.snakes) if (s.isAnomaly) stillAnom = true;
        out << "  [HELYTELEN VAGAS] 8-as levagasa utan anomalia maradt: "
            << (stillAnom ? "IGEN (Helyes)" : "NEM (Hiba)") << "\n";

        e7.healAnomaly(2, Player::Player1);
        bool healed = true;
        for (const auto& s : e7.snakes) if (s.isAnomaly) healed = false;
        out << "  [HELYES VAGAS] 2-es levagasa utan meggyogyult: "
            << (healed ? "IGEN (Sikeres)" : "NEM (Hiba)") << "\n\n";

        //7. teszt: anomalia generalasa harapassal
        out << "7. TESZT: ANOMALIA GENERALAS HARAPASSAL\n";
        SnakeEngine e8;
        e8.placeSegment(24, Player::Player2);
        e8.placeSegment(4, Player::Player2);
        e8.placeSegment(1, Player::Player2);
        e8.placeSegment(2, Player::Player2);
        e8.placeSegment(6, Player::Player2);
        e8.placeSegment(5, Player::Player2);
        e8.placeSegment(32, Player::Player2);

        e8.placeSegment(8, Player::Player1);
        e8.placeSegment(36, Player::Player1);
        e8.currentPhase = GamePhase::Movement;

        bool p2AnomBefore = false;
        for (const auto& s : e8.snakes) if (s.owner == Player::Player2 && s.isAnomaly) p2AnomBefore = true;
        out << "  Player2 anomalia harapas elott: " << (p2AnomBefore ? "IGEN (Hiba)" : "NEM (Helyes)") << "\n";

        bool t8_bite = e8.processMovement(8, 6, Player::Player1);
        bool p2AnomAfter = false;
        for (const auto& s : e8.snakes) if (s.owner == Player::Player2 && s.isAnomaly) p2AnomAfter = true;
        out << "  [HELYES] Player1 beleharap a 6-osba (8 -> 6): " << (t8_bite ? "SIKERES" : "HIBA") << "\n";
        out << "  Player2 anomalia harapas utan: " << (p2AnomAfter ? "IGEN (Helyes)" : "NEM (Hiba)") << "\n\n";

        out << "OSSZES MOZGASI TESZT BEFEJEZVE.\n";
        out.close();
    }

    //DFS anatomiai egysegteszt a {1, 2, 3, 4} reszgrafon
    static void runAnatomyUnitTestToFile(const std::string& filename) {
        std::ofstream out(filename);
        if (!out.is_open()) {
            std::cerr << "Hiba: Nem sikerult letrehozni az anatomia unit teszt fajlt!\n";
            return;
        }

        out << "DFS HAMILTON-UT ES ANATOMIA - UNIT TESZT\n";

        SnakeEngine e;
        std::vector<int> complexTiles = {1, 2, 3, 4};
        for (int t : complexTiles) {
            e.placeSegment(t, Player::Player1);
        }
        e.currentPhase = GamePhase::Movement;

        out << "Vizsgalt reszgraf: {1, 2, 3, 4}\n";

        if (!e.snakes.empty()) {
            const Snake& s = e.snakes[0];

            std::set<std::tuple<int, int, int>> uniqueAnatomies;
            for (const auto& path : s.validPaths) {
                if (path.size() >= 2) {
                    uniqueAnatomies.insert({path.front(), path[1], path.back()});
                }
            }

            out << "Fej, Nyak, Farok kombinaciok (" << uniqueAnatomies.size() << " db):\n\n";

            out << "Fej:  ";
            for (const auto& [head, neck, tail] : uniqueAnatomies) {
                out << std::setw(4) << head;
            }
            out << "\n";

            out << "Nyak: ";
            for (const auto& [head, neck, tail] : uniqueAnatomies) {
                out << std::setw(4) << neck;
            }
            out << "\n";

            out << "Farok:";
            for (const auto& [head, neck, tail] : uniqueAnatomies) {
                out << std::setw(4) << tail;
            }
            out << "\n";
        }
        out.close();
    }

    //Determinisztikus end-to-end jatszma szimulacio
    static void runSimulationToFile(const std::string& filename) {
        std::ofstream out(filename);
        if (!out.is_open()) {
            std::cerr << "Hiba: Nem sikerult letrehozni a szimulacios fajlt!\n";
            return;
        }

        out << "TELJES RANDOM JATSZMA SZIMULACIO\n";
        out << "================================\n\n";

        SnakeEngine sim;
        sim.setupTestBoard();

        Player currentPlayer = Player::Player1;
        int turnCount = 1;
        const int MAX_SIM_TURNS = 300;

        std::srand(28); //fix seed a reprodukalhato teszteleshez

        while (turnCount <= MAX_SIM_TURNS) {
            out << turnCount << ". lepes: " << (currentPlayer == Player::Player1 ? "FEHER" : "FEKETE") << " ";

            //anomalia ellenorzes
            bool hasAnomaly = false;
            int tileToRemove = -1;

            for (const auto& s : sim.snakes) {
                if (s.owner == currentPlayer && s.isAnomaly) {
                    hasAnomaly = true;
                    tileToRemove = s.tiles.front();
                    break;
                }
            }

            if (hasAnomaly) {
                out << "[GYOGYITAS] " << tileToRemove << "-es mezo levagva (IZ TORLES)\n";
                sim.healAnomaly(tileToRemove, currentPlayer);
                sim.movesSinceLastBite++;
            }
            else {
                //osszes lehetseges lepes generalasa
                struct Move { int head; int neck; int tail; int target; };
                std::vector<Move> possibleMoves;

                for (const auto& s : sim.snakes) {
                    if (s.owner == currentPlayer && !s.isAnomaly && s.getLength() > 1) {
                        for (int h : s.getValidHeads()) {
                            for (int n : s.getValidNecks(h)) {
                                for (int t : s.getValidTails(h, n)) {
                                    for (int targetId = 1; targetId <= 72; ++targetId) {
                                        MoveType type = sim.determineMoveType(h, n, targetId);
                                        if (type != MoveType::Invalid) {
                                            int tileToDrop = (type == MoveType::Step) ? t : h;
                                            if (sim.boardState[targetId] != currentPlayer || targetId == tileToDrop) {
                                                possibleMoves.push_back({h, n, t, targetId});
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                if (possibleMoves.empty()) {
                    out << "- NINCS LEHETSEGES LEPES (Holt tér)\n";
                    sim.movesSinceLastBite++;
                }
                else {
                    int r = std::rand() % possibleMoves.size();
                    Move chosen = possibleMoves[r];

                    int mySnakesBefore = 0, oppTilesBefore = 0;
                    for (const auto& s : sim.snakes) {
                        if (s.owner == currentPlayer) mySnakesBefore++;
                        else oppTilesBefore += s.getLength();
                    }

                    //fizikai sorrend rogzitese
                    for (auto& s : sim.snakes) {
                        if (s.owner == currentPlayer) {
                            std::vector<int> vHeads = s.getValidHeads();
                            if (std::find(vHeads.begin(), vHeads.end(), chosen.head) != vHeads.end()) {
                                s.lockPhysicalAnatomy(chosen.head, chosen.neck, chosen.tail);
                                break;
                            }
                        }
                    }

                    sim.processMovement(chosen.head, chosen.target, currentPlayer);
                    out << "[MOZGAS] " << chosen.head << " -> " << chosen.target;

                    int mySnakesAfter = 0, oppTilesAfter = 0;
                    for (const auto& s : sim.snakes) {
                        if (s.owner == currentPlayer) mySnakesAfter++;
                        else oppTilesAfter += s.getLength();
                    }

                    if (oppTilesAfter < oppTilesBefore) out << " (HARAPAS)";
                    if (mySnakesAfter < mySnakesBefore) out << " (OSSZEOLVADAS)";
                    out << "\n";
                }
            }

            //vegjatek ellenorzese
            Winner w = sim.checkGameOver();
            if (w != Winner::None) {
                out << "\n=======================================\n";
                out << ">>> JATEK VEGE (" << turnCount << ". kor)! <<<\n";
                if (w == Winner::Player1) out << "GYOZTES: FEHER\n";
                else if (w == Winner::Player2) out << "GYOZTES: FEKETE\n";
                else out << "EREDMENY: DONTETLEN\n";
                out << "=======================================\n";
                break;
            }

            currentPlayer = (currentPlayer == Player::Player1) ? Player::Player2 : Player::Player1;
            turnCount++;
        }

        if (turnCount > MAX_SIM_TURNS) {
            out << "\n>>> DONTETLEN (Elertek a " << MAX_SIM_TURNS << " koros biztonsagi limitet) <<<\n";
        }

        out.close();
    }

    //Szakdolgozati peldaesetek naplozasa fajlokba
    static void runDesignExamplesToFiles() {
        auto printPlayerState = [](std::ofstream& out, const SnakeEngine& e, Player p) {
            for (const auto& s : e.snakes) {
                if (s.owner != p) continue;
                out << "- Kigyo ID: " << s.id
                    << " | Hossz: " << s.getLength();
                if (s.isAnomaly) out << " | [ANOMALIA]";
                out << "\n  Mezok: ";
                for (int t : s.tiles) out << t << " ";
                out << "\n  Fejek (Valid): ";
                auto heads = s.getValidHeads();
                if (heads.empty()) out << "Nincs (Y-elagazas)";
                else for (int h : heads) out << h << " ";
                out << "\n";
            }
        };

        auto findSnake = [](SnakeEngine& e, Player p, int id) -> Snake* {
            for (auto& s : e.snakes) {
                if (s.owner == p && s.id == id) return &s;
            }
            return nullptr;
        };

        //1. kuszas (Step)
        {
            std::ofstream out("demo_hatszog_kuszas.txt");
            SnakeEngine e;
            for (int t : {4, 1, 2, 8}) e.placeSegment(t, Player::Player1);
            e.currentPhase = GamePhase::Movement;

            out << "Jatekos 1 kigyoi (lepes elott):\n";
            printPlayerState(out, e, Player::Player1);
            out << "-----------------------\n";
            out << "Kigyo ID: 1 | Fej: 4 | Nyak: 1 | Farok: 8\n";
            out << "Celmezo: 24\n";

            if (Snake* s = findSnake(e, Player::Player1, 1)) {
                s->lockPhysicalAnatomy(4, 1, 8);
            }
            bool ok = e.processMovement(4, 24, Player::Player1);
            out << (ok ? ">> SIKERES LEPES (Step)!\n\n" : ">> HIBA!\n\n");

            out << "Jatekos 1 kigyoi (lepes utan):";
            printPlayerState(out, e, Player::Player1);
        }

        //2. biccentes (Nod)
        {
            std::ofstream out("demo_hatszog_biccentes.txt");
            SnakeEngine e;
            for (int t : {4, 1, 2, 8}) e.placeSegment(t, Player::Player1);
            e.currentPhase = GamePhase::Movement;

            out << "Jatekos 1 kigyoi (lepes elott):\n";
            printPlayerState(out, e, Player::Player1);
            out << "-----------------------\n";
            out << "Kigyo ID: 1 | Fej: 4 | Nyak: 1 | Farok: 8\n";
            out << "Celmezo: 5\n";

            if (Snake* s = findSnake(e, Player::Player1, 1)) {
                s->lockPhysicalAnatomy(4, 1, 8);
            }
            bool ok = e.processMovement(4, 5, Player::Player1);
            out << (ok ? ">> SIKERES LEPES (Nod)!\n\n" : ">> HIBA!\n\n");

            out << "Jatekos 1 kigyoi (lepes utan):\n";
            printPlayerState(out, e, Player::Player1);
        }

        //3. harapas es ketteszakadas (BFS)
        {
            std::ofstream out("demo_harapas_ketteszakadas.txt");
            SnakeEngine e;
            for (int t : {32, 31, 34, 58}) e.placeSegment(t, Player::Player1);
            for (int t : {25, 26, 4, 1, 2}) e.placeSegment(t, Player::Player2);
            e.currentPhase = GamePhase::Movement;

            if (Snake* s1 = findSnake(e, Player::Player1, 1)) {
                s1->lockPhysicalAnatomy(32, 31, 58);
            }
            e.processMovement(32, 5, Player::Player1);

            out << "Jatekos 1 kigyoi (lepes elott):\n";
            printPlayerState(out, e, Player::Player1);
            out << "Jatekos 2 kigyoi (lepes elott):\n";
            printPlayerState(out, e, Player::Player2);
            out << "-----------------------\n";
            out << "Jatekos 1 | Kigyo ID: 1 | Fej: 5 | Nyak: 32 | Farok: 34\n";
            out << "Celmezo: 4 (ellenseges iz)\n";

            if (Snake* s1 = findSnake(e, Player::Player1, 1)) {
                s1->lockPhysicalAnatomy(5, 32, 34);
            }
            bool ok = e.processMovement(5, 4, Player::Player1);
            out << (ok ? ">> HARAPAS! SIKERES LEPES!\n\n" : ">> HIBA!\n\n");

            out << "Allapot a lepes utan:\n";
            out << "Jatekos 1 kigyoi:\n";
            printPlayerState(out, e, Player::Player1);
            out << "Jatekos 2 kigyoi (ketteszakadas utan):\n";
            printPlayerState(out, e, Player::Player2);
        }

        //4. anomalia es kotelezo gyogyitas
        {
            std::ofstream out("demo_anomalia_gyogyitas.txt");
            SnakeEngine e;
            for (int t : {23, 24, 2, 1, 5, 32}) e.placeSegment(t, Player::Player1);
            e.currentPhase = GamePhase::Movement;

            out << "Kiindulo allapot (fuzio elott):\n";
            printPlayerState(out, e, Player::Player1);
            out << "-----------------------\n";
            out << "1. Lepes: Kigyo ID: 1 (24 -> 4), fuzio a {2, 1, 5, 32} kigyoval\n";

            if (Snake* s1 = findSnake(e, Player::Player1, 1)) {
                s1->lockPhysicalAnatomy(24, 23, 23);
            }
            e.processMovement(24, 4, Player::Player1);
            out << "Allapot fuzio utan (Y-elagazas):\n";
            printPlayerState(out, e, Player::Player1);

            out << "\n2. Lepes: normal lepesi kiserlet anomaliaval (32 -> 31):\n";
            bool moveBlocked = !e.processMovement(32, 31, Player::Player1);
            out << (moveBlocked ? ">> BLOKKOLVA! Kotelezo izeltavolitas szukseges.\n" : ">> HIBA!\n");

            out << "\n3. Lepes: Izeltavolitas: healAnomaly(2) (gyogyulas):\n";
            e.healAnomaly(2, Player::Player1);
            printPlayerState(out, e, Player::Player1);
        }
    }
};

#endif //ONLAB_SNAKE_ENGINE_H
