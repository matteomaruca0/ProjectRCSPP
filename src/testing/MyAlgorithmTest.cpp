#include <algorithm>

//Contiene l'implementazione
#include "MyAlgorithmTest.h"

//Scegliere la struttura dati che contiene le mosse (Tabu List)
//Come salvare le mosse (in che modo salvare la mossa per esempio come salvo la mossa di scambio di archi etc...)



TabuSearchAlgo::TabuSearchAlgo(std::string name, Problem* problem) : Algorithm(name, problem){
    setType(ALGO_HEURISTIC);
}

void TabuSearchAlgo::solve() {
    /*this->currentSolution.nodes = this->getStartSolution();
    this->currentSolution.inPath*/

    for (int length : this->getLengthsTabuList()) {
        
    }
    
}

//Genero una serie di valori interi per determinare quale valore calcolato è migliore per la lunghezza della tabulist
//Idea genero n numeri basati sul numero totale di nodi eseguo tabusearch per ogni valore
//Verifico quale mi ha dato i risultati migliori
std::vector<int> TabuSearchAlgo::getLengthsTabuList(){
    Solution solution;

    std::vector<int> lengths;

    //Eseguo una progressione geometrica partendo da un valore di partenza
    int numeroNodi = this->problem->getNumNodes();

    //Valore di partenza la radice quadrata del numero totale di nodi
    double startValue = std::sqrt(numeroNodi);

    for (double c : {0.25, 0.5, 1.0, 2.0, 4.0})
        lengths.push_back((int) std::round(startValue*c));

    return lengths;
}

// per ora genero un numero casuale di nodi tra la partenza e la fine 
// e creo il tour di partenza in questo modo:
// scelgo un nodo alla volta in modo casuale verificando che sia ammissibile la soluzione iniziale
Solution TabuSearchAlgo::getStartSolution(unsigned seed) {
    Solution solution;

    std::vector<int> solutionStart;

    std::srand(seed); 

    int numNodes = this->problem->getNumNodes();

    //Genero il numero di nodi da generare
    int startNode = problem->getOrigin();
    int destNode = problem->getDestination();

    Resource* capacity = problem->getRes(0);
    int load = capacity->getInitValue();
    int last = startNode;

    bool finish = false;

    solution.inPath.assign(numNodes, 0);
    solutionStart.push_back(startNode);
    solution.inPath[startNode] = 1;
    
    //Genero un nodo controllo che non è già compreso nel vettore e poi ripeto finche la capacità non sfora
    //quando sfora esco

    do {
        //genero un nodo casuale (in teoria già cosi escludo inizio e fine)
        int generatedNode = std::rand() % (numNodes - 2) + 1;

        //Tramite la classe Resource estendo il nodo generato 
        //e poi verifico se ammissibile estraendo la nuova capacità
        int newLoad = capacity->extend(load, last, generatedNode);

        //Cerca il nodo generato se non lo trova ritorna la fine del vettore e verifico la capacità
        if (std::find(solutionStart.begin(), solutionStart.end(), generatedNode) == solutionStart.end()) {
            if (capacity->isFeasible(newLoad, generatedNode)) {
                load = newLoad;
                last = generatedNode;
                solutionStart.push_back(generatedNode);

                solution.inPath[generatedNode] = 1;
            } else {
                finish = true; //Termino solo se sfora di capacità
            }
        }

    } while (!finish && (int)solutionStart.size() < numNodes - 1);

    solutionStart.push_back(destNode);
    
    //Creiamo una solution e la restituiamo
    solution.nodes = solutionStart;
    solution.inPath[destNode] = 1;
    solution.cost = this->computeCost(solutionStart);
    solution.load = this->computeLoad(solutionStart);

    return solution;
}

//Mossa di aggiunta di un nodo
// partendo dalla soluzione attuale aggiungo un nodo per ogni posizione tra due nodi
// rispettando vincolo di capacità poi prendo la soluzione migliore e la ritorno costruendo il vicino
// quindi per ogni nodo rimanente seleziono in quale posizione lo metto ed è ammissibile
// lo faccio per il prossimo nodo e poi vedo quale è migliore e lo tengo, ritorno il migliore
Path addNodeMove(){

}

void TabuSearchAlgo::resetAlgorithm(int reset_level) {
    clearSolutions();
    initAlgorithm();
}