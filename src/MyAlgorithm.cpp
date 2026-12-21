#include <algorithm>
#include <chrono>

//Contiene l'implementazione
#include "MyAlgorithm.h"

TabuSearchAlgo::TabuSearchAlgo(std::string name, Problem* problem) 
    : Algorithm(name, problem){
    setType(ALGO_HEURISTIC);

    collector.setCollectionName(name);   // nome del file CSV

    //Modifico le colonne perche io faccio 50 diversi lanci di tabusearch (solo nel testing)
    if (Parameters::isCollecting()) {
        collector.init("max_no_improve", 0);
        collector.init("tenure", 0);
        collector.init("run_iters", 0);
        collector.init("stop_reason", 0);
        collector.setHeader();
    }
}

//Scelta della dimensione della lista Tabu

//Scelta della soluzione iniziale

//s <- soluzione iniziale scelta; migliore <- s
//lista tabu <- vuota

//loop condizione d'arresto (tot di tempo/iterazioni o quando non migliora più)

    // s <- migliore vicino di s non tabu (criterio di aspirazione)
    // aggiungiamo la mossa alla lista tabu (se è piena esce la piu vecchia)

    //se f(s) < f(migliore)
        //migliore <- s

//restituisci migliore

//Metodi run + solve
void TabuSearchAlgo::solve() {
    collector.startGlobalTime();
    setStatus(ALGO_OPTIMIZING);

    using Clock = std::chrono::steady_clock;

    Solution startSolution = getStartSolution();

    if (startSolution.nodes.empty()) {
        stopReason = 3;              // 3 = nessuna soluzione iniziale ammissibile
        collector.stopGlobalTime();
        setStatus(ALGO_DONE);
        collectRun();
        collector.writeData();
        collector_sol.writeData();
        return;
    }

    Solution bestAllSolution = startSolution;   // migliore trovata
    Solution currentSol      = startSolution;   // soluzione corrente
    this->tabuList.clear();
    genTenureTabuList();

    const int maxNoImprove = problem->getNumNodes();
    int cont = 0;

    const double timeLimit = 2.0;
    auto startTime = Clock::now();

    countIter = 0;
    stopReason = -1;

    while (cont < maxNoImprove
        && std::chrono::duration<double>(Clock::now() - startTime).count() < timeLimit) {

        ++countIter;

        Move best = computeBestMove(currentSol, bestAllSolution);

        // Aspirazione di default: se tutte le mosse sono tabu,
        // tolgo il divieto più vecchio e riprovo
        while (best.delta == std::numeric_limits<long long>::max() && !tabuList.empty()) {
            tabuList.pop_front();
            best = computeBestMove(currentSol, bestAllSolution);
        } //Uso un while perche togliendo l'ultima non è garantito di avere delle mosse ammissibili

        //Tengo lo stesso l'if perche nel caso in cui proprio un problema non abbia nessun nodo intermedio che si possa aggiungere per problemi di capacità nessuna mossa è ammissibile
        if (best.delta == std::numeric_limits<long long>::max()) {   
            stopReason = 2;
            break; // vicolo cieco: nessuna mossa ammissibile nemmeno senza tabu
        }

        applyMove(currentSol, best);
        addTabuMove(best.node, best.nodeOut);

        if (currentSol.cost < bestAllSolution.cost) {
            bestAllSolution = currentSol;
            cont = 0;
        } else {
            cont++;
        }
    }

    if (stopReason == -1)
        stopReason = (cont >= maxNoImprove) ? 1 : 0;


    collector.stopGlobalTime();
    setStatus(ALGO_DONE);

    Path p = toPath(bestAllSolution);
    addSolution(p);
    updateIncumbent((int) bestAllSolution.cost);

    collectRun();          

    collector.writeData();  
    collector_sol.writeData();

}

//Metodo che mi torna la mossa migliore tra add/remove/replace (creo un metodo perche dopo l'aspect di default devo eseguire questo passaggio piu volte)
Move TabuSearchAlgo::computeBestMove(const Solution& currentSol, const Solution& bestAllSolution){
        Move bestAdd = addNodeMove(currentSol, bestAllSolution.cost);
        Move bestRemove = removeNodeMove(currentSol, bestAllSolution.cost);
        Move bestReplace = replaceNodeMove(currentSol, bestAllSolution.cost);

        return std::min({bestAdd, bestRemove, bestReplace},
                             [](const Move& a, const Move& b) { return a.delta < b.delta; });
}

Move TabuSearchAlgo::addNodeMove(const Solution& currentSolution, long long bestCost){
    Move bestAdd;

    bestAdd.type = 0;
    bestAdd.pos = -1;
    bestAdd.node = -1;
    bestAdd.nodeOut = -1;
    bestAdd.delta = std::numeric_limits<long long>::max();

    std::vector<int> nodes = currentSolution.nodes;
    Resource* cap = problem->getRes(0);
    int origin = problem->getOrigin();
    int dest   = problem->getDestination();

    for (int i = 0; i < problem->getNumNodes(); i++) {
        if (i == origin || i == dest)
            continue;
        
        if (!currentSolution.inPath[i]) {
            //Se il nodo non è già dentro lo aggiungo in ogni punto possibile del vettore e vedo dove è ammissibile e dove è 
            for ( int j = 1; j < currentSolution.nodes.size(); j++) {
                nodes.insert(nodes.begin() + j, i);

                std::vector<int> load = computeLoad(nodes);
                if (arcsExist(nodes) && cap->isFeasible(load[0])) {
                    long long d = computeCost(nodes) - currentSolution.cost;       //delta = costo nuovo - costo vecchio
                    Move cand = {0, j, i, -1, d};
                    bool aspiration = (currentSolution.cost + d) < bestCost;
                    if ((!isTabuMove(i, -1) || aspiration) && d < bestAdd.delta)  // 3. salvo se è la migliore finora
                        bestAdd = cand;
                }
                
                nodes.erase(nodes.begin() + j);
            }
            
        }
        
    }
    
    return bestAdd;
}

Move TabuSearchAlgo::removeNodeMove(const Solution& currentSolution, long long bestCost){
    Move bestRemove;

    bestRemove.type = 1;
    bestRemove.pos = -1;
    bestRemove.node = -1;
    bestRemove.nodeOut = -1;
    bestRemove.delta = std::numeric_limits<long long>::max();

    std::vector<int> nodes = currentSolution.nodes;

    for (int i = 1; i < (int)nodes.size() - 1; i++) {
        
        int removed = nodes[i];
        nodes.erase(nodes.begin() + i); 

        if (arcsExist(nodes)) {
            long long d = computeCost(nodes) - currentSolution.cost;       //    delta = costo nuovo - costo vecchio
            Move cand = {1, i, -1, removed, d};     //    delta = costo nuovo - costo vecchio
            bool aspiration = (currentSolution.cost + d) < bestCost;
            if ((!isTabuMove(-1, removed) || aspiration) && d < bestRemove.delta)  // 3. salvo se è la migliore finora
                bestRemove = cand;
        }
        nodes.insert(nodes.begin() + i, removed);
        
    }
    return bestRemove;
}

Move TabuSearchAlgo::replaceNodeMove(const Solution& currentSolution, long long bestCost){
    Move bestReplace;

    bestReplace.type = 2;
    bestReplace.pos = -1;
    bestReplace.node = -1;
    bestReplace.nodeOut = -1;
    bestReplace.delta = std::numeric_limits<long long>::max();

    std::vector<int> nodes = currentSolution.nodes;
    Resource* cap = problem->getRes(0);
    int origin = problem->getOrigin();
    int dest   = problem->getDestination();

    for (int i = 0; i < problem->getNumNodes(); i++) {
        if (i == origin || i == dest)
            continue;
        
        if (!currentSolution.inPath[i]) {

            for ( int j = 1; j < currentSolution.nodes.size()-1; j++) {
                int removed = nodes[j];
                nodes[j] = i;

                std::vector<int> load = computeLoad(nodes);
                if (arcsExist(nodes) && cap->isFeasible(load[0])) {
                    long long d = computeCost(nodes) - currentSolution.cost;  
                    Move cand = {2, j, i, removed, d};     //    delta = costo nuovo - costo vecchio
                    bool aspiration = (currentSolution.cost + d) < bestCost;
                    if ((!isTabuMove(i, removed) || aspiration) && d < bestReplace.delta) // 3. salvo se è la migliore finora
                        bestReplace = cand;
                }
                
                nodes[j] = removed;
            }
            
        }
        
    }
    
    return bestReplace;
}

void TabuSearchAlgo::resetAlgorithm(int reset_level) {
    clearSolutions();
    initAlgorithm();
}


// ===== Metodi di supporto (uguali alla fase di test) =====
Solution TabuSearchAlgo::getStartSolution(){
    Solution solution;

    std::vector<int> solutionStart;

    //Randomico basato sul tempo
    std::srand(static_cast<unsigned>(std::chrono::high_resolution_clock::now().time_since_epoch().count()));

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

    int tries = 0;
    const int maxTries = 10 * numNodes;
    
    //Genero un nodo controllo che non è già compreso nel vettore e poi ripeto finche la capacità non sfora
    //quando sfora esco

    do {
        //genero un nodo casuale (in teoria già cosi escludo inizio e fine)
        int generatedNode = std::rand() % (numNodes - 2) + 1;

        //Tramite la classe Resource estendo il nodo generato 
        //e poi verifico se ammissibile estraendo la nuova capacità
        int newLoad = capacity->extend(load, last, generatedNode);

        //Verifico che non sia già presente nel tour iniziale e poi verifico che esista l'arco fra i due
        if (!solution.inPath[generatedNode] && problem->areNeighbors(last, generatedNode, true)) {
            if (capacity->isFeasible(newLoad, generatedNode)) { //verifico che la capacità non sfori
                load = newLoad;
                last = generatedNode;
                solutionStart.push_back(generatedNode);

                solution.inPath[generatedNode] = 1;
            } else {
                finish = true; //Termino solo se sfora di capacità
            }
        }

    } while (!finish && (int)solutionStart.size() < numNodes - 1 && ++tries < maxTries);


    //Tolgo nodi dalla coda finché l'ultimo è collegato alla destinazione
    //e il percorso completo rispetta la capacità
    while (solutionStart.size() > 1) {
        int tail = solutionStart.back();
        solutionStart.push_back(destNode);
        bool ok = problem->areNeighbors(tail, destNode, true)
               && capacity->isFeasible(computeLoad(solutionStart)[0]);
        solutionStart.pop_back();

        if (ok) break;

        solution.inPath[tail] = 0;
        solutionStart.pop_back();
    }

    solutionStart.push_back(destNode);

    //Se anche togliendo nodi non c'è un collegamento valido, la soluzione non è ammissibile
    if (!arcsExist(solutionStart))
        return Solution{};      // nodes vuoto = soluzione non valida
    
    //Creiamo una solution e la restituiamo
    solution.nodes = solutionStart;
    solution.inPath[destNode] = 1;
    solution.cost = this->computeCost(solutionStart);
    solution.load = this->computeLoad(solutionStart);

    return solution;
}

bool TabuSearchAlgo::isTabuMove(int nodeIn, int nodeOut){
    for (const TabuMove& move : this->tabuList) {
        if (nodeIn != -1 && move.addBanned == nodeIn)
            return true;

        if (nodeOut != -1 && move.removeBanned == nodeOut)
            return true;
        
    }
    return false;
}

//TODO: Ottimizzare
bool TabuSearchAlgo::arcsExist(const std::vector<int>& nodes){
    for (size_t k = 0; k + 1 < nodes.size(); k++)
        if (!problem->areNeighbors(nodes[k], nodes[k + 1], true))
            return false;
    return true;
}

void TabuSearchAlgo::addTabuMove(int nodeIn, int nodeOut){
    this->tabuList.push_back({nodeOut, nodeIn}); 

    if (this->tabuList.size() > tenure) {
        this->tabuList.pop_front(); //Esce la mossa piu vecchia
    }
}

void TabuSearchAlgo::applyMove(Solution& currentSolution, const Move& move){
    switch (move.type)
    {
    case 0: //ADD
        currentSolution.nodes.insert(currentSolution.nodes.begin() + move.pos, move.node);
        currentSolution.inPath[move.node] = 1;
        break;
    case 1: //REMOVE
        currentSolution.nodes.erase(currentSolution.nodes.begin() + move.pos);
        currentSolution.inPath[move.nodeOut] = 0;
        break;
    case 2: //REPLACE
        currentSolution.nodes[move.pos] = move.node;
        currentSolution.inPath[move.node] = 1;
        currentSolution.inPath[move.nodeOut] = 0;
        break;
    }

    currentSolution.cost += move.delta;
    currentSolution.load = computeLoad(currentSolution.nodes);
}

//Questo è diverso non generiamo più un vettore perche dopo l'analisi si sceglie sempre un valore sempre in modo geometrico
void TabuSearchAlgo::genTenureTabuList(){
    int numeroNodi = this->problem->getNumNodes();

    double startValue = std::sqrt(numeroNodi);

    //Dalla fase di testing il migliore era sempre con questa lunghezza di tabu list
    tenure = std::round(startValue*1);
}

long long TabuSearchAlgo::computeCost(const std::vector<int>& tour){
    auto* obj = problem->getObj();          // adatta -> o . al tipo che ritorna
    long long cost = 0;
    for (size_t k = 0; k < tour.size(); ++k) {
        cost += obj->getNodeCost(tour[k]);                  // costo/premio del nodo
        if (k + 1 < tour.size())
            cost += obj->getArcCost(tour[k], tour[k + 1]); // costo dell'arco verso il successivo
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

//Convertiamo a soluzione per pathwhyse
Path TabuSearchAlgo::toPath(const Solution& s) {
    Path p;
    p.setTour(std::list<int>(s.nodes.begin(), s.nodes.end()));
    p.setObjective((int) s.cost);
    p.setConsumption(s.load);
    p.setElementary(true);
    p.setStatus(PATH_FEASIBLE);   // euristica: ammissibile, non ottima
    return p;
}

//Sempre per pathwhyse, dargli i risultati
void TabuSearchAlgo::collectRun() {
    collector.collect("executionID", executionID);
    if (!Parameters::isCollecting()) return;

    collector.collect("iterations", ++iterations);
    collector.collect("max_no_improve", problem->getNumNodes());
    collector.collect("tenure", (int) tenure);
    collector.collect("run_iters", countIter);
    collector.collect("stop_reason", (int) stopReason);
    collector.collect("ub", incumbent);
    collector.collect("algo_status", algo_status);
    collector.saveRecord();

    collectSolution((int) solutions.size() - 1);  // tour di questa esecuzione
}