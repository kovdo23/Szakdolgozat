# Fullerén Játékmotor (C++)

72 mezős fullerén topológiára épülő, gráfalapú C++ játékmotor a Fullerén Sakk és a Fullerén Kígyó játékokhoz (PPKE ITK szakdolgozat).

## Könyvtárstruktúra

- `CMakeLists.txt` - CMake konfiguráció a két játékmodul (`fullerene_chess`, `fullerene_snake`) fordításához.
- `include/` - A játékmotor fejlécfájljai:
  - `fullerene_engine.h` - A 72 mezős fullerén duális gráf topológiai rétege (lap- és csúcsszomszédságok, `pLinks`).
  - `Fullerene_Chess.h` - A Fullerén Sakk játéklogikája (bábuk, lépésgenerálás, sáncolás, tesztfüggvények).
  - `Snake_Engine.h` - A Fullerén Kígyó játéklogikája (állapotgép, DFS Hamilton-út anatómia, BFS kettészakadás, konzolos felület, tesztfüggvények).
- `src/` - A két játék külön belépési pontjai:
  - `main_chess.cpp` - A Fullerén Sakk belépési pontja (kikommentelt teszthívásokkal).
  - `main_snake.cpp` - A Fullerén Kígyó belépési pontja (kikommentelt teszthívásokkal).
- `test_results/` - Az automatizált tesztek és példa-szimulációk kimeneti naplófájljai:
  - `chess/` - A sakkmodul teszteredményei (`teszt_mozgaster.txt`, `teszt_kezdo_feher.txt`, `teszt_kezdo_fekete.txt`, `teszt_szimulacio.txt`).
  - `snake/` - A kígyómodul teszt- és demokimenetei (`test_results_anatomy_unit.txt`, `test_results_placement.txt`, `test_results_movement.txt`, `test_results_simulation.txt`, `demo_*.txt`).

## Fordítás és futtatás

```bash
cmake -S . -B build
cmake --build build
```

A lefordított futtatható állományok:
- `./build/fullerene_chess`
- `./build/fullerene_snake`
