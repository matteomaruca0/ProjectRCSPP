# Analisi Run di test

## Primi 2 test a confronto

Analizzando le prime 2 run di test su tutte le istanze, che differiscono di `maxNoImprove` (prima **50** poi uguale al **numero di nodi**) si è notato che: 
- C'è un ***generale miglioramento*** dell'ottimo trovato, quindi una ***diminuzione del gap %*** con l'ottimo del `PWDefault`.
- Le iterazioni si ***bloccano tutte prima dei 2 secondi massimi*** perchè:
    1. raggiungono il `maxNoImprove`.
    2. si fermano perchè ***non ci sono più mosse ammissibili*** (questo si nota quando c'è una tenure alta (che è uguale o supera il numero di nodi)).

### Perché bastano poche iterazioni per arrivare al break

Ogni elemento della lista tabu non vieta una singola mossa, ma un **attributo di un nodo**, e quindi blocca molte mosse insieme:

- `removeBanned = v` blocca la remove di `v` **e tutte le replace che fanno uscire `v`**;
- `addBanned = v` blocca la add di `v` in ogni posizione e tutte le replace che fanno entrare `v`.

Per bloccare tutto bastano quindi due condizioni:

1. **tutti i nodi intermedi del percorso sono vietati in uscita**: non è possibile nessuna remove e nessuna replace (ogni replace deve togliere un nodo del percorso). Servono circa `|percorso| − 2` elementi nella lista;
2. **il percorso è al limite di capacità**: ogni add supera la capacità, quindi le add sono escluse dall'ammissibilità e non dalla lista tabu.

L'aspirazione non aiuta, perché queste mosse non migliorano la soluzione migliore trovata.

**Esempio.** Percorso `0 → a → b → c → d → 9`, con capacità già al limite e tenure 5.

| Iterazione | Mossa | Percorso | Divieti in lista (uscita / entrata) |
|---|---|---|---|
| 1 | replace a → e | 0 e b c d 9 | uscita: e · entrata: a |
| 2 | replace b → f | 0 e f c d 9 | uscita: e, f · entrata: a, b |
| 3 | replace c → g | 0 e f g d 9 | uscita: e, f, g · entrata: a, b, c |
| 4 | replace d → h | 0 e f g h 9 | uscita: e, f, g, h · entrata: a, b, c, d |
| 5 | **nessuna mossa** | — | e, f, g, h non possono uscire (niente remove né replace), le add superano la capacità → **break** |

Con 4 nodi intermedi bastano 4 mosse: la lista contiene 4 elementi, non uno per ogni mossa possibile. Nelle run reali il break arriva infatti dopo un numero di iterazioni vicino alla lunghezza del percorso (circa 14 iterazioni con percorsi di circa 11 nodi sulle istanze A e B, circa 22 con percorsi di circa 18 nodi su M-n200), e quasi sempre con la capacità al 99–100 %. Il break diventa sistematico quando la tenure supera la lunghezza del percorso: su M-n200 tenure 14 si blocca 1 volta su 10, tenure 28 e 57 10 volte su 10.

### Dati

#### Gap % rispetto all'ottimo di `PWDefault`

Per ogni istanza: gap medio sulle 50 run (10 seed × 5 tenure) e gap della run migliore.

| Istanza | Nodi | Gap medio (50) | Gap medio (n) | Gap migliore (50) | Gap migliore (n) |
|---|---|---|---|---|---|
| B-n45-k6 | 45 | 62.0 % | 62.0 % | 18.2 % | 18.2 % |
| A-n54-k7 | 54 | 183.3 % | 182.0 % | 10.8 % | 10.8 % |
| A-n60-k9 | 60 | 1272.0 % | 1265.7 % | 0.0 % | 0.0 % |
| P-n76-k4 | 76 | 32.4 % | 30.8 % | 4.3 % | **1.8 %** |
| P-n76-k5 | 76 | 43.7 % | 43.2 % | 5.5 % | 5.5 % |
| B-n78-k10 | 78 | 71.7 % | 70.3 % | 1.3 % | 1.3 % |
| A-n80-k10 | 80 | 53.2 % | 52.1 % | 10.0 % | 10.0 % |
| M-n101-k10 | 101 | 88.9 % | 85.0 % | 19.2 % | 19.2 % |
| P-n101-k4 | 101 | 165.1 % | **142.7 %** | 51.8 % | **35.3 %** |
| M-n151-k12 | 151 | 40.2 % | 38.3 % | 2.1 % | 2.1 % |
| M-n200-k17 | 200 | 42.9 % | **38.0 %** | 3.4 % | 3.4 % |

> A-n60-k9 ha un ottimo molto vicino a zero (-100000), quindi il gap percentuale risulta molto amplificato e non è confrontabile con quello delle altre istanze.

#### Motivo di arresto delle run (`maxNoImprove` = n)

Le run con `maxNoImprove` = 50 non registravano lo `stop_reason`, quindi il conteggio è disponibile solo per la seconda run.

| Istanza | Tempo (0) | `maxNoImprove` (1) | Break (2) |
|---|---|---|---|
| B-n45-k6 | 0 | 22 | 28 |
| A-n54-k7 | 0 | 30 | 20 |
| A-n60-k9 | 0 | 28 | 22 |
| P-n76-k4 | 0 | 40 | 10 |
| P-n76-k5 | 0 | 39 | 11 |
| B-n78-k10 | 0 | 28 | 22 |
| A-n80-k10 | 0 | 28 | 22 |
| M-n101-k10 | 0 | 30 | 20 |
| P-n101-k4 | 0 | 49 | 1 |
| M-n151-k12 | 0 | 32 | 18 |
| M-n200-k17 | 7 | 22 | 21 |
| **Totale (550 run)** | **7** | **348** | **195** |

#### Tenure migliore attuale (`maxNoImprove` = n)

La tenure migliore è quella con il gap medio più basso sui 10 seed. Le tenure provate sono `round(c · √n)` con c ∈ {0.25, 0.5, 1, 2, 4}.

| Istanza | Nodi | Tenure provate | Tenure migliore | c | Gap medio | Seconda migliore (gap medio) |
|---|---|---|---|---|---|---|
| B-n45-k6 | 45 | 2, 3, 7, 14, 27 | **3** | 0.5 | 46.7 % | 2 (55.8 %) |
| A-n54-k7 | 54 | 2, 4, 7, 15, 30 | **4** | 0.5 | 56.2 % | 7 (67.9 %) |
| A-n60-k9 | 60 | 2, 4, 8, 16, 31 | **4** | 0.5 | 411.0 % | 8 (656.3 %) |
| P-n76-k4 | 76 | 2, 4, 9, 18, 35 | **9** | 1 | 14.3 % | 18 (19.1 %) |
| P-n76-k5 | 76 | 2, 4, 9, 18, 35 | **9** | 1 | 29.8 % | 4 (34.9 %) |
| B-n78-k10 | 78 | 2, 4, 9, 18, 36 | **4** | 0.5 | 49.5 % | 9 (55.5 %) |
| A-n80-k10 | 80 | 2, 5, 9, 18, 36 | **9** | 1 | 33.1 % | 5 (41.5 %) |
| M-n101-k10 | 101 | 3, 5, 10, 20, 40 | **10** | 1 | 56.6 % | 5 (71.4 %) |
| P-n101-k4 | 101 | 3, 5, 10, 20, 40 | **20** | 2 | 107.0 % | 10 (115.1 %) |
| M-n151-k12 | 151 | 3, 6, 12, 25, 49 | **12** | 1 | 13.2 % | 6 (18.1 %) |
| M-n200-k17 | 200 | 4, 7, 14, 28, 57 | **7** | 0.5 | 21.9 % | 14 (23.0 %) |

**Riepilogo per fattore c**

| c | Istanze in cui è la migliore | Gap medio (escluso A-n60-k9) |
|---|---|---|
| 0.25 | 0 | — |
| **0.5** | **5** | 52.7 % |
| **1** | **5** | **46.8 %** |
| 2 | 1 (P-n101-k4) | — |
| 4 | 0 | — |

Al momento la scelta è tra **c = 0.5** e **c = 1**: vincono lo stesso numero di istanze, ma c = 1 ha il gap medio più basso. In più c = 1 tende a vincere sulle istanze più grandi e su quelle con percorsi lunghi (P). I fattori 2 e 4 sono penalizzati dalle run che si fermano per il break: il confronto andrà rifatto dopo aver corretto quel problema.

### Migliorie

In questo momento per migliorare dobbiamo eliminare tutte quelle run che si bloccano perchè non ci sono piu mosse ammissibili.

Analizzando sul web ho trovato che esiste un **aspiration criteria di default** che permette la prima mossa inserita nella `Tabu-List` nel caso in cui ci si ritrovi in una fase di stallo nella quale nessuna mossa è piu ammissibile (solitamente quando si ha una tenure alta).

Guardando le slide di ***teoria*** viene citata in un esempio dello zaino in cui si arriva in una fase di stallo; dice di trovare una regola di sblocco come per esempio ammettere la prima mossa aggiunta alla lista tabu (in ultima posizion, la piu vecchia).

## Terzo test (Aspiration Criteria by Default)

Con il nuovo test nessuna run si ferma a causa di un vicolo cieco grazie al nuovo criterio e per come sono costruiti i problemi nella fold instances.

### Motivo di arresto delle run (senza / con aspirazione di default)

| Motivo di arresto | Senza aspirazione di default | Con aspirazione di default |
|---|---|---|
| Tempo (0) | 7 | 19 |
| `maxNoImprove` (1) | 348 | 531 |
| Break / vicolo cieco (2) | 195 | **0** |

Aggiungendo il criterio di aspirazione di default si nota un netto **miglioramento** sulle istanze che prima si bloccavano, e si **abbassa il gap medio**, questo conferma che con una tenure più alta e questo criterio si migliora la soluzione.

### Tenure grandi: prima e dopo l'aspirazione di default

| Istanza | Tenure | Gap medio prima → dopo | Iterazioni prima → dopo |
|---|---|---|---|
| A-n54-k7 | 15 | 309 → **153 %** | 14 → 80 |
| M-n101-k10 | 20 | 108 → **61 %** | 18 → 151 |
| M-n151-k12 | 25 | 64 → **36 %** | 54 → 228 |
| A-n80-k10 | 18 | 67 → **48 %** | 15 → 131 |
| M-n200-k17 | 28 | 53 → **45 %** | 22 → 262 |

### Dati

#### Tenure migliore attuale (`maxNoImprove` = n && Default Criteria)

La tenure migliore è quella con il gap medio più basso sui 10 seed. Le tenure provate sono `round(c · √n)` con c ∈ {0.25, 0.5, 1, 2, 4}.

| Istanza | Nodi | Tenure provate | Tenure migliore | c | Gap medio | Seconda migliore (gap medio) |
|---|---|---|---|---|---|---|
| B-n45-k6 | 45 | 2, 3, 7, 14, 27 | **7** | 1 | 41.0 % | 3 (46.7 %) |
| A-n54-k7 | 54 | 2, 4, 7, 15, 30 | **4** | 0.5 | 56.2 % | 7 (67.9 %) |
| A-n60-k9 | 60 | 2, 4, 8, 16, 31 | **4** | 0.5 | 411.0 % | 8 (656.3 %) |
| P-n76-k4 | 76 | 2, 4, 9, 18, 35 | **9** | 1 | 14.3 % | 18 (19.1 %) |
| P-n76-k5 | 76 | 2, 4, 9, 18, 35 | **9** | 1 | 29.8 % | 4 (34.9 %) |
| B-n78-k10 | 78 | 2, 4, 9, 18, 36 | **4** | 0.5 | 49.5 % | 9 (53.8 %) |
| A-n80-k10 | 80 | 2, 5, 9, 18, 36 | **9** | 1 | 20.0 % | 5 (41.5 %) |
| M-n101-k10 | 101 | 3, 5, 10, 20, 40 | **10** | 1 | 56.6 % | 20 (61.3 %) |
| P-n101-k4 | 101 | 3, 5, 10, 20, 40 | **20** | 2 | 107.0 % | 10 (115.1 %) |
| M-n151-k12 | 151 | 3, 6, 12, 25, 49 | **12** | 1 | 13.2 % | 6 (18.1 %) |
| M-n200-k17 | 200 | 4, 7, 14, 28, 57 | **14** | 1 | 21.1 % | 7 (21.9 %) |

**Riepilogo per fattore c**

| c | Istanze in cui è la migliore | Gap medio (escluso A-n60-k9) |
|---|---|---|
| 0.25 | 0 | 74.7 % |
| 0.5 | 3 | 52.7 % |
| **1** | **7** | **43.3 %** |
| 2 | 1 (P-n101-k4) | 63.9 % |
| 4 | 0 | 84.1 % |

Con l'aspirazione di default **c = 1** diventa la scelta migliore: vince su 7 istanze su 11 e ha il gap medio più basso. Rispetto al test precedente B-n45-k6 (3 → 7) e M-n200-k17 (7 → 14) passano da c = 0.5 a c = 1. I fattori 2 e 4 migliorano rispetto a prima, ma restano lontani da c = 1.

### Top 10 Run con Gap minore

Il **gap medio** della tenure migliore resta alto, ma questo non significa che l'algoritmo sia sempre lontano dall'ottimo di `PWDefault`. Il risultato dipende molto dalla soluzione iniziale: con alcuni seed la ricerca arriva vicino all'ottimo (in 6 istanze su 11 almeno una run scende sotto il 10 %, e su A-n60-k9 trova l'ottimo esatto), mentre con altri resta bloccata in un minimo locale e alza la media. 

Le 10 run con il gap più basso fra tutte le istanze, considerando solo la tenure migliore trovata (c = 1, cioè tenure = `round(√n)`), nel test con `maxNoImprove` = n e aspirazione di default.

| # | Istanza | Nodi | Seed | Tenure | Costo Tabu | Ottimo `PWDefault` | Gap | Iterazioni | Stop | Tempo |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | A-n60-k9 | 60 | 8 | 8 | -100000 | -100000 | **0.0 %** | 172 | 1 | 0.07 s |
| 2 | P-n76-k4 | 76 | 0 | 9 | -8669100 | -8827600 | 1.8 % | 211 | 1 | 0.34 s |
| 3 | M-n151-k12 | 151 | 6 | 12 | -7774000 | -7999600 | 2.8 % | 391 | 1 | 1.18 s |
| 4 | P-n76-k4 | 76 | 3 | 9 | -8535400 | -8827600 | 3.3 % | 387 | 1 | 0.63 s |
| 5 | P-n76-k4 | 76 | 7 | 9 | -8428700 | -8827600 | 4.5 % | 161 | 1 | 0.27 s |
| 6 | P-n76-k4 | 76 | 5 | 9 | -8426500 | -8827600 | 4.5 % | 133 | 1 | 0.22 s |
| 7 | M-n200-k17 | 200 | 3 | 14 | -11316600 | -12121000 | 6.6 % | 406 | 0 | 2.00 s |
| 8 | P-n76-k4 | 76 | 1 | 9 | -8164900 | -8827600 | 7.5 % | 140 | 1 | 0.23 s |
| 9 | A-n80-k10 | 80 | 4 | 9 | -9729500 | -10528300 | 7.6 % | 125 | 1 | 0.09 s |
| 10 | M-n151-k12 | 151 | 9 | 12 | -7311400 | -7999600 | 8.6 % | 319 | 1 | 0.93 s |

Stop: 0 = limite di tempo, 1 = `maxNoImprove`.

### Valutazioni

Valutando i risulati ancora il *gap %* calcolato sull'ottimo dell'algoritmo **PWDefault** è ancora molto alto, questo è dato da 2 motivi principali (secondo me):
- Il risultato è molto dipendente dal ***tour iniziale***
- Si nota che in molte run l'algoritmo non usa ancora tutto il tempo a disposizione ma termina molto prima per `maxNoImprove`.

Perchè è molto dipendente dalla soluzione iniziale? A causa delle mosse che ho implementato, noi abbiamo:
- ***ADD***
- ***REMOVE***
- ***REPLACE***

Sono mosse molto semplici che non vanno ad invertire l'ordine dei nodi generati inizialmente o meglio servirebbero molteplici mosse ripetute per togliere un nodo in un punto e rimetterlo in un altro; quindi se la soluzione iniziale è vicina all'ottimo l'algoritmo avrà un *gap %* molto più basso.

### Migliorie

1. Cambiare ***metodo di generazione*** della soluzione iniziale.
2. Aggiungere una mossa ***Swap/2OPT*** per invertire l'ordine dei nodi che sono stati generati dalla soluzione iniziale.
3. Visto che pochissime run usano tutto il tempo a disposizione si puo far ***ripartire l'algoritmo dall'ultima soluzione*** trovata finche non finisce il tempo e mostrare solo la soluzione migliore.

### Conclusioni delle valutazioni con il prof

Dalla discussione con il professore le mie intuizioni sono corrette, come consigliato procedo con:
1. l'implementazione di un metodo di generazione diverso da quello attuale, un ***Nearest Neighbor pesato***, partendo dal nodo di partenza guardo i nodi vicini e il peso dei loro archi, genero un nodo casuale tra quelli pesando la scelta in base al costo dell'arco (più facile che esca un nodo con un arco di costo minore che lo collega)
2. Aggiunta di una mossa la ***Swap/2OPT***

## Quarto test (Nuovo metodo di generazione della soluzione iniziale)

Ho implementato un nuovo metodo di generazione della soluzione iniziale, perchè l'algoritmo a volte raggiunge un buon risulato vicino all'ottimo ma secondo me solo quando la soluzione iniziale generata è vicina all'ottimo.

### Implementazione

Quindi come mi ha suggerito il prof ho rifatto il metodo implementando un ***Nearest Neighbor pesato***, per ogni nodo scelto partendo dal nodo di **Origine** uso il metodo fornito dalla libreria: `problem->getNeighbors(int node, true);` (che restituisce il vettore dei vicini) io scorro i vicini e verifico che:
1. Che **non sia già stato scelto**
2. Che abbia **l'arco con il nodo di destinazione** (così non devo togliere l'ultimo nodo finche non ce ne uno che è collegato con la fine)
3. Che sia **ammissibile** (non sfori la capacità)
4. Che **non sia il nodo di fine**

Se supera queste verifiche entra nel vettore dei candidati, per ogni vettore candidato calcolo una probabilità basata sul costo dell'arco che lo collega e il premio che fornisce:
```
prob = arc_max - (costo_arc + premio_nodo) + 1;
```

Questo non è un valore tra 0 - 1 quindi poi uso questo comodissimo pezzo di codice trovato online:

```C++
#include <random>
std::discrete_distribution<int> pick(weights.begin(), weights.end());
int nodeGenerated = candidates[pick(rng)];
```

In questo modo scelgo in modo casuale pesato in base al costo dell'arco e del premio il nodo (non scelgo sempre il migliore).
Ripeto questo procedimento finchè nessun vicino del nodo in esame è ammissibile, allora aggiungo la fine e chiudo la soluzione iniziale.

### Risultati

Test con `maxNoImprove` = n, aspirazione di default e la nuova soluzione iniziale (Nearest Neighbor pesato). Per ogni istanza e per ogni fattore c (tenure = `round(c · √n)`) i valori sono la media sui 10 seed.

#### Gap % medio per fattore c

Tra parentesi la tenure corrispondente. In grassetto il gap medio più basso dell'istanza.

| Istanza | Nodi | Ottimo `PWDefault` | c = 0.25 | c = 0.5 | c = 1 | c = 2 | c = 4 |
|---|---|---|---|---|---|---|---|
| B-n45-k6 | 45 | -7427800 | 41.3 % (2) | **35.6 %** (3) | 44.3 % (7) | 59.4 % (14) | 59.4 % (27) |
| A-n54-k7 | 54 | -1249200 | 172.2 % (2) | 92.4 % (4) | **66.4 %** (7) | 155.5 % (15) | 172.7 % (30) |
| A-n60-k9 | 60 | -100000 | 1116.0 % (2) | **245.9 %** (4) | 622.1 % (8) | 1209.9 % (16) | 1568.7 % (31) |
| P-n76-k4 | 76 | -8827600 | 39.6 % (2) | 24.9 % (4) | **14.0 %** (9) | 17.5 % (18) | 43.8 % (35) |
| P-n76-k5 | 76 | -10763300 | 39.2 % (2) | 24.4 % (4) | **20.6 %** (9) | 34.2 % (18) | 49.4 % (35) |
| B-n78-k10 | 78 | -4433300 | 66.4 % (2) | 65.0 % (4) | **29.9 %** (9) | 92.8 % (18) | 92.8 % (36) |
| A-n80-k10 | 80 | -10528300 | 41.0 % (2) | 21.9 % (5) | **20.4 %** (9) | 43.9 % (18) | 53.5 % (36) |
| M-n101-k10 | 101 | -3262800 | 112.1 % (3) | 81.6 % (5) | **73.9 %** (10) | 81.9 % (20) | 98.6 % (40) |
| P-n101-k4 | 101 | -1770200 | 149.9 % (3) | 110.7 % (5) | 81.9 % (10) | **73.8 %** (20) | 124.0 % (40) |
| M-n151-k12 | 151 | -7999600 | 46.2 % (3) | 27.3 % (6) | **20.2 %** (12) | 41.0 % (25) | 64.1 % (49) |
| M-n200-k17 | 200 | -12121000 | 46.7 % (4) | 29.8 % (7) | **29.6 %** (14) | 53.3 % (28) | 60.4 % (57) |

#### Riepilogo per fattore c (confronto con il terzo test)

Medie sulle istanze, escluso A-n60-k9 (ottimo vicino a zero, gap amplificato). "Gap migliore medio" è la media, sulle istanze, del gap della run migliore fra i 10 seed.

| c | Istanze in cui è la migliore (prima → ora) | Gap medio (prima → ora) | Gap migliore medio (prima → ora) | Iterazioni medie (prima → ora) |
|---|---|---|---|---|
| 0.25 | 0 → 0 | 74.7 → 75.5 % | 18.9 → 15.5 % | 134 → 135 |
| 0.5 | 3 → 2 | 52.7 → 51.3 % | 16.2 → 12.6 % | 177 → 187 |
| **1** | **7 → 8** | **43.3 → 40.1 %** | **12.0 → 9.9 %** | 196 → 190 |
| 2 | 1 → 1 | 63.9 → 65.3 % | 16.5 → 23.6 % | 151 → 150 |
| 4 | 0 → 0 | 84.1 → 81.9 % | 24.0 → 25.3 % | 124 → 125 |

**c = 1** resta la scelta migliore: vince su 8 istanze su 11 e ha il gap medio più basso (40.1 %). Rispetto al terzo test il miglioramento medio è piccolo (43.3 → 40.1 % con c = 1), ma non è uniforme. Confrontando il gap medio della tenure migliore di ogni istanza:
- migliorano soprattutto **B-n78-k10** (49.5 → 29.9 %), **P-n101-k4** (107.0 → 73.8 %) e **P-n76-k5** (29.8 → 20.6 %); su P-n76-k5, M-n101-k10 e M-n151-k12 almeno una run trova l'ottimo (gap 0.0 %);
- peggiorano invece **A-n54-k7** (56.2 → 66.4 %), **M-n101-k10** (56.6 → 73.9 %) e **M-n200-k17** (21.1 → 29.6 %).

La nuova soluzione iniziale abbassa soprattutto il **gap della run migliore** (12.0 → 9.9 % con c = 1), mentre la media resta alta: il risultato dipende ancora molto dal seed. Le mosse ADD/REMOVE/REPLACE non cambiano l'ordine dei nodi, quindi il passo successivo resta la mossa **Swap/2-opt**.

Si denota un piccolo miglioramento nulla di più.
