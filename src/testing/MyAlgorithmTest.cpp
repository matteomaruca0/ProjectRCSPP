#include <algorithm>

//Contiene l'implementazione
#include "MyAlgorithmTest.h"

TabuSearchAlgo::TabuSearchAlgo(std::string name, Problem* problem) 
    : Algorithm(name, problem){
    setType(ALGO_HEURISTIC);
}

void TabuSearchAlgo::solve() {
    std::vector<int> lengths = getLengthsTabuList();

    //Creo 10 soluzioni iniziali e per ogni soluzione iniziale runno l'algoritmo per ogni lunghezza di test
    for (unsigned int i = 0; i < 10; i++)
    {
        Solution solution = getStartSolution(i);
        //Ripeto il test per una serie di lunghezze diverse della tabu list
        for (int length : this->getLengthsTabuList()) {
            
        }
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

//Genero la soluzione iniziale generando un nodo casuale di volta in volta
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
Move TabuSearchAlgo::addNodeMove(const Solution& currentSolution){
    Move bestAdd;

    bestAdd.type    = 0;
    bestAdd.pos     = -1;
    bestAdd.node    = -1;
    bestAdd.nodeOut = -1;
    bestAdd.delta   = std::numeric_limits<long long>::max();

    std::vector<int> nodes = currentSolution.nodes;
    Resource* cap = problem->getRes(0);
    int origin = problem->getOrigin();
    int dest   = problem->getDestination();

    for (int i = 0; i < problem->getNumNodes(); i++) {
        if (i == origin || i == dest)
            continue;
        
        if (std::find(nodes.begin(), nodes.end(), i) == nodes.end()) {
            //Se il nodo non è già dentro lo aggiungo in ogni punto possibile del vettore e vedo dove è ammissibile e dove è 
            for ( int j = 1; j < currentSolution.nodes.size(); j++) {
                nodes.insert(nodes.begin() + j, i);

                std::vector<int> load = computeLoad(nodes);
                if (cap->isFeasible(load[0])) {
                    long long d = computeCost(nodes) - currentSolution.cost;       //    delta = costo nuovo - costo vecchio
                    if (d < bestAdd.delta)                                // 3. salvo se è la migliore finora
                        bestAdd = {0, j, i, -1, d};
                }
                
                nodes.erase(nodes.begin() + j);
            }
            
        }
        
    }
    
    return bestAdd;
}

Move TabuSearchAlgo::removeNodeMove(const Solution& currentSolution){
    Move bestRemove;

    return bestRemove;
}

Move TabuSearchAlgo::replaceNodeMove(const Solution& currentSolution){
    Move bestReplace;

    return bestReplace;
}

void TabuSearchAlgo::resetAlgorithm(int reset_level) {
    clearSolutions();
    initAlgorithm();
}

long long TabuSearchAlgo::computeCost(const std::vector<int>& nodes) {
    auto* obj = problem->getObj();          // adatta -> o . al tipo che ritorna
    long long cost = 0;
    for (size_t k = 0; k < nodes.size(); ++k) {
        cost += obj->getNodeCost(nodes[k]);                  // costo/premio del nodo
        if (k + 1 < nodes.size())
            cost += obj->getArcCost(nodes[k], nodes[k + 1]); // costo dell'arco verso il successivo
    }
    return cost;
}

std::vector<int> TabuSearchAlgo::computeLoad(const std::vector<int>& nodes) {
    std::vector<int> load(problem->getNumRes());
    for (int r = 0; r < problem->getNumRes(); ++r) {
        Resource* res = problem->getRes(r);
        int value = res->getInitValue();
        for (size_t k = 1; k < nodes.size(); ++k)
            value = res->extend(value, nodes[k - 1], nodes[k]);
        load[r] = value;
    }
    return load;
}