# VIDEO

https://github.com/user-attachments/assets/7a640a19-97fd-4c29-8d52-f4f23a4d33ad

# Mining Automata Simulator 2

**Symulator roju autonomicznych koparek 2D**  
Decentralizowana maszyna stanowa gwarantująca brak kolizji.

## Opis projektu

Program symuluje system wieloagentowy składający się z botów-koparek, które potrafią:

- Kopać dowolny dwuwymiarowy kształt zdefiniowany przez bariery na siatce.
- Retroaktywnie rozszerzać kształt – w dowolnym momencie możesz usunąć ścianę/barierę, a boty natychmiast zaczną eksplorować nowo otwarte obszary.
- Skalować się liniowo z liczbą botów – dodajesz setki lub tysiące botów i nie występują żadne kolizje ani blokady.
- Działać wyłącznie na podstawie lokalnej percepcji (widzi komórki w promieniu 1–2) oraz prostych oznaczeń na siatce.

Cały system jest **maszyną stanową** z dwufazowym cyklem (decyzja → ruch), co gwarantuje idealną synchroniczność i bezpieczeństwo ruchu bez żadnego centralnego sterowania.

## Zasada działania

Każdy bot to niezależna maszyna stanów:

- **Stany**: `EXPLORE` (eksploracja), `BACKTRACK` (powrót po śladach), `TERMINATE` (zakończenie).
- **Kolory/intencje**: `INTEND_FRONT`, `INTEND_BACK`, `INTEND_RIGHT`, `INTEND_LEFT`, `INTEND_WAIT` – służą wyłącznie do koordynacji ruchu i zapobiegania kolizjom.
- **Oznaczenia komórek**:
  - `mask_mark` – stan komórki (pusta / odkryta / wyczerpana / bariera).
  - `dir_mark` – kierunek, z którego bot przyszedł (używany do backtrackingu).
  - `work_left` – pozostały zasób do wykopania (bot może pracować i zużywać ten licznik).

**Boty w swoim działaniu dzielą przestrzeń na graf spójny** (poprzez oznaczenia `mask_mark` i `dir_mark` tworzą spójną strukturę połączeń przypominającą drzewo przeszukiwania), a następnie poruszają się po tym grafie – najpierw w trybie eksploracji (przeszukiwanie nowych komórek), a później w trybie backtrackingu (powrót po istniejących ścieżkach).

**Dwie fazy na każdy cykl logiki**:
1. Faza 0 – każdy bot odczytuje otoczenie, decyduje o oznaczeniach i planuje ruch.
2. Faza 1 – wszystkie boty jednocześnie wykonują zaplanowany ruch (lub czekają).

Ruch jest projektowany tak, że bot zawsze sprawdza intencje sąsiadów i nigdy nie wchodzi na komórkę, na którą inny bot już się „zapisał”.

## Funkcje i sterowanie

### Tryby wyświetlania (klawisze 1–5)
- **1** – Mask Mode (kolorowe oznaczenia eksploracji i masek)
- **2** – Dir Mode (kierunki śladów)
- **3** – Colors Mode (aktualne intencje botów)
- **4** – Work Left Mode (postęp kopania – gradient czerwono-zielony)
- **5** – Bot Mode (stany botów: zielony = explore, niebieski = backtrack, czerwony = terminate)

### Klawisze sterujące
| Klawisz       | Działanie                                      |
|---------------|------------------------------------------------|
| **P**         | Pauza / wznowienie symulacji                   |
| **N**         | Pojedynczy krok logiki                         |
| **,** / **.** | Zmniejsz / zwiększ prędkość symulacji          |
| **C**         | Dodaj nowego bota na pozycji startowej         |
| **T**         | Przełącz przezroczystość botów                 |
| **R**         | Usuń centralną ścianę (retroaktywne rozszerzenie) |
| **WASD**      | Przesuwanie widoku                             |
| **+** / **-** | Przybliżenie / oddalenie                       |

Po zakończeniu pracy wszystkich botów (wszystkie w stanie `TERMINATE`) program wypisuje w konsoli całkowitą liczbę wykonanych cykli logiki.

## Budowanie i uruchamianie

Projekt używa **Makefile** i wymaga biblioteki **raylib**.

```bash
# Sklonuj repozytorium
git clone git@github.com:WellIDKRealy/mining-automata-2D.git
cd mining-automata-simulator-2D

# Skompiluj
make

# Uruchom
make run

# Debugowanie (wymaga GDB)
make debug
