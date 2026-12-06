# Gráfalapú C++ játékmotor fullerén topológiájú táblajátékokhoz

Szakdolgozati projekt (PPKE ITK, Mérnökinformatikus BSc, 2026): Játékmotor fejlesztése nem-hagyományos sakk- és táblajátékokhoz gráfalapú játéktéren.

A játékmotor egy 72 mezős fullerén alakzat (12 ötszög, 60 hatszög) duális gráfjára épülő, grafikus felülettől független C++ architektúrát valósít meg. A leválasztott topológiai rétegre két eltérő mechanikájú stratégiai játékmodul épül: a Fullerén Sakk (bástya, futó és virtuális típuscserével sáncoló zászló), valamint a Fullerén Kígyó (kétfázisú állapotgép, DFS-alapú Hamilton-út anatómia- és anomália-ellenőrzés, továbbá BFS-alapú kettészakadás-kezelés). A tároló a teljes C++ forráskódot (a motor fejlécfájljait és a két játék külön konzolos belépési pontját), a CMake konfigurációt, valamint a szakdolgozatban elemzett automatizált tesztek és szimulációk naplófájljait tartalmazza.

## Könyvtárstruktúra

- `CMakeLists.txt` - CMake konfiguráció a két játékmodul (`fullerene_chess`, `fullerene_snake`) fordításához.
- `include/` - A játékmotor header fájljai:
  - `fullerene_engine.h` - A 72 mezős fullerén duális gráf topológiai rétege (lap- és csúcsszomszédságok, `pLinks`).
  - `Fullerene_Chess.h` - A Fullerén Sakk játéklogikája (bábuk, lépésgenerálás, sáncolás, tesztfüggvények).
  - `Snake_Engine.h` - A Fullerén Kígyó játéklogikája (állapotgép, DFS Hamilton-út anatómia, BFS kettészakadás, konzolos felület, tesztfüggvények).
- `src/` - Két külön main fájl a játékokhoz:
  - `main_chess.cpp` - A Fullerén Sakk indításához szükséges belépési pont.
  - `main_snake.cpp` - A Fullerén Kígyó indításához szükséges belépési pont.
- `test_results/` - Az automatizált tesztek és példa-szimulációk kimeneti naplófájljai:
  - `chess/` - A sakkmodul teszteredményei (`teszt_mozgaster.txt`, `teszt_kezdo_feher.txt`, `teszt_kezdo_fekete.txt`, `teszt_szimulacio.txt`).
  - `snake/` - A kígyómodul teszt- és demokimenetei (`test_results_anatomy_unit.txt`, `test_results_placement.txt`, `test_results_movement.txt`, `test_results_simulation.txt`, `demo_anomalia_gyogyitas.txt`, `demo_harapas_ketteszakadas.txt`, `demo_hatszog_biccentes.txt`, `demo_hatszog_kuszas.txt`).

## Fordítás és futtatás

```bash
cmake -S . -B build
cmake --build build
```

A lefordított programok futtatása:

```bash
./build/fullerene_chess
./build/fullerene_snake
```
