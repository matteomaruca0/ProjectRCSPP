# Colonne dei file CSV di output

Ogni cartella in `output/` contiene, per ogni algoritmo, due file:

- `<nomealgo>.csv`: una riga per ogni run;
- `<nomealgo>_sol.csv`: la soluzione migliore di ciascuna run.

Le righe dei due file si collegano tramite la colonna `iterations`.

## `<nomealgo>.csv` (es. `Tabu Search Test.csv`)

Ogni riga è **una run** (una coppia seed + tenure).

| Colonna | Significato |
|---|---|
| `algo_name` | Nome dell'algoritmo (quello passato al costruttore). |
| `algo_type` | Tipo di algoritmo. Vale `NA` perché viene letto prima di `setType(ALGO_HEURISTIC)`. |
| `time` | Timer dell'algoritmo di PathWyse. Vale 0 perché non viene avviato: il tempo reale è in `run_time`. |
| `global_time` | Timer globale. Vale 0 perché viene fermato solo alla fine di `solve()`, dopo che le righe sono già state scritte. |
| `executionID` | Numero della chiamata a `solve()` (sempre 1). |
| `iterations` | Contatore incrementato in `collectRun`: è il **numero della run** (da 1 a 50). Collega la riga a quella del file `_sol`. |
| `lb` | Lower bound. `-2147483648` (`INT_MIN`) significa che non è stato calcolato, ed è normale per un'euristica. |
| `ub` | **Il miglior costo trovato fino a quel momento, su tutte le run** (l'incumbent), non il costo di questa run. |
| `algo_status` | 1 = `ALGO_OPTIMIZING` (algoritmo ancora in corso quando la riga è stata salvata), 2 = `ALGO_DONE`. |
| `bidirectional`, `timeout` | Opzioni degli algoritmi esatti di PathWyse. Per la Tabu Search valgono sempre 0. |
| `max_no_improve` | Numero massimo di iterazioni consecutive senza miglioramento prima di fermare la run. Ora vale `n`, il numero di nodi dell'istanza; le run vecchie usavano 50 (colonna aggiunta da noi). |
| `seed` | Seed della soluzione iniziale (colonna aggiunta da noi). |
| `tenure` | Lunghezza della lista tabu (colonna aggiunta da noi). |
| `run_iters` | Numero di iterazioni della Tabu Search eseguite in questa run, cioè quanti giri ha fatto il `while` di `run()` (colonna aggiunta da noi). |
| `stop_reason` | Motivo per cui la run si è fermata: 0 = limite di tempo (2 s), 1 = raggiunto `max_no_improve`, 2 = vicolo cieco: nessuna mossa ammissibile nemmeno dopo aver svuotato la lista tabu con l'aspirazione di default, cioè tutte le mosse violano la capacità o richiedono archi inesistenti (colonna aggiunta da noi). Nelle run fatte prima dell'aspirazione di default, 2 indicava invece che tutte le mosse erano tabu o non ammissibili. |
| `run_time` | Durata della run in secondi (colonna aggiunta da noi). |
| `record_marked` | Flag interno del DataCollector di PathWyse. Da ignorare. |

## `<nomealgo>_sol.csv` (es. `Tabu Search Test_sol.csv`)

Ogni riga è **la soluzione migliore della run** con lo stesso valore di `iterations` nel file precedente.

| Colonna | Significato |
|---|---|
| `tour` | Il percorso: i nodi in ordine dall'origine alla destinazione. |
| `executionID`, `iterations` | Collegano la riga alla run nel file principale. |
| `elementary` | 1 se nessun nodo è ripetuto nel percorso. |
| `solution_status` | 0 sconosciuto, 1 super-ottimo (rilassamento, non valido), 2 ottimo, 3 ammissibile, 4 non ammissibile. Le soluzioni della Tabu Search hanno 3 (`PATH_FEASIBLE`). |
| `objective` | **Il costo della soluzione di questa run** (intero scalato). È il valore da usare per calcolare il gap. |
| `tour_length` | Numero di nodi nel percorso, origine e destinazione comprese. |
| `r0_consumption` | Consumo della risorsa 0 (la capacità). Deve essere al massimo uguale al limite dell'istanza. |
| `record_marked` | Flag interno del DataCollector di PathWyse. Da ignorare. |

## Nota su `PWDefault_sol.csv`

Solo la riga con `solution_status = 2` è l'**ottimo**. Le righe precedenti hanno status 1: sono percorsi del rilassamento DSSR, con nodi ripetuti. Il loro costo è più basso dell'ottimo ma non sono soluzioni valide. Per calcolare il gap va usata solo la riga con status 2:

```
gap % = (objective_tabu − ottimo) / |ottimo| · 100
```
