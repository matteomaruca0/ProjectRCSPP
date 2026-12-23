#include <algorithm>
#include <chrono>
#include <random>

//Contiene l'implementazione
#include "MyAlgorithmTest.h"

TabuSearchAlgo::TabuSearchAlgo(std::string name, Problem* problem) 
    : Algorithm(name, problem){
    setType(ALGO_HEURISTIC);
    collector.setCollectionName(name);   // nome del file CSV

    //Modifico le colonne perche io faccio 50 diversi lanci di tabusearch (solo nel testing)
    if (Parameters::isCollecting()) {
        collector.init("max_no_improve", 0);
        collector.init("seed", 0);
        collector.init("tenure", 0);
        collector.init("run_iters", 0);
        collector.init("run_time", 0.0);
        collector.init("stop_reason", 0);
        collector.setHeader();
    }
}

void TabuSearchAlgo::solve() {
    collector.startGlobalTime();
    setStatus(ALGO_OPTIMIZING);

    std::vector<int> lengths = getLengthsTabuList();

    //Creo 10 soluzioni iniziali e per ogni soluzione iniziale runno l'algoritmo per ogni lunghezza di test
    for (unsigned int seed = 0; seed < 10; seed++)
    {
        Solution solutionStart = getStartSolution(seed);
        if (solutionStart.nodes.empty())
            continue;// seed scartato: nessuna soluzione iniziale ammissibile

        //Ripeto il test per una serie di lunghezze diverse della tabu list
        for (int tenure : lengths) {
            auto t0 = std::chrono::steady_clock::now();
            Solution best = run(solutionStart, tenure);
            double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

            Path p = toPath(best);
            addSolution(p);                 // aggiorna best_solution_id se è migliore
            updateIncumbent((int) best.cost);
            collectRun(seed, tenure, t);
        }
    }
    
    collector.stopGlobalTime();
    setStatus(ALGO_DONE);

    collector.writeData();      // una volta sola, alla fine
    collector_sol.writeData();
}

//Posso favorire una certa mossa piuttosto che un altra in determinate situazioni
//(per esempio )
Solution TabuSearchAlgo::run(const Solution& startSolution, int tenure){
    stopReason = -1;
    countIter = 0;

    using Clock = std::chrono::steady_clock;

    Solution bestAllSolution = startSolution;   // migliore trovata
    Solution currentSol      = startSolution;   // soluzione corrente
    this->tabuList.clear();
    this->tenure = tenure;

    const int maxNoImprove = problem->getNumNodes();
    int cont = 0;

    const double timeLimit = 2.0;
    auto startTime = Clock::now();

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
            stopReason = 2;   // vicolo cieco: nessuna mossa ammissibile nemmeno senza tabu
            break;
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

    return bestAllSolution;
}

//Metodo che mi torna la mossa migliore tra add/remove/replace (creo un metodo perche dopo l'aspect di default devo eseguire questo passaggio piu volte)
Move TabuSearchAlgo::computeBestMove(const Solution& currentSol, const Solution& bestAllSolution){
        Move bestAdd = addNodeMove(currentSol, bestAllSolution.cost);
        Move bestRemove = removeNodeMove(currentSol, bestAllSolution.cost);
        Move bestReplace = replaceNodeMove(currentSol, bestAllSolution.cost);

        return std::min({bestAdd, bestRemove, bestReplace},
                             [](const Move& a, const Move& b) { return a.delta < b.delta; });
}

//Genero una serie di valori interi per determinare quale valore calcolato è migliore per la lunghezza della tabulist
//Idea genero n numeri basati sul numero totale di nodi eseguo tabusearch per ogni valore
//Verifico quale mi ha dato i risultati migliori
std::vector<int> TabuSearchAlgo::getLengthsTabuList(){
    std::vector<int> lengths;

    //Eseguo una progressione geometrica partendo da un valore di partenza
    int numeroNodi = this->problem->getNumNodes();

    //Valore di partenza la radice quadrata del numero totale di nodi
    double startValue = std::sqrt(numeroNodi);

    for (double c : {0.25, 0.5, 1.0, 2.0, 4.0})
        lengths.push_back((int) std::round(startValue*c));

    return lengths;
}


//Genero la soluzione iniziale con una nearest neighbor pesata in base agli archi
Solution TabuSearchAlgo::getStartSolution(unsigned seed) {
    Solution solution;

    std::vector<int> solutionStart;

    std::mt19937 rng(seed); 

    int numNodes = this->problem->getNumNodes();

    int startNode = problem->getOrigin();
    int destNode = problem->getDestination();

    Resource* capacity = problem->getRes(0);
    int load = capacity->getInitValue();
    int last = startNode;

    bool finish = false;

    solution.inPath.assign(numNodes, 0); //Riempie inPath[] di 0
    solutionStart.push_back(startNode);
    solution.inPath[startNode] = 1;

    auto* obj = problem->getObj();
   
    do {
        const std::vector<int>& neighbors = problem->getNeighbors(last, true); // true -> archi uscenti

        std::vector<int> candidates;

        for (int neighbor : neighbors)
        {   // Un candidato è accettabile solo se ha un arco con il nodo di destinazione così posso uscire quando voglio
            if (neighbor == destNode || solution.inPath[neighbor]) continue;
            if (!problem->areNeighbors(neighbor, destNode, true)) continue;

            // provo neighbor + chiusura verso dest
            solutionStart.push_back(neighbor);
            solutionStart.push_back(destNode);
            bool ok = capacity->isFeasible(computeLoad(solutionStart)[0]);
            solutionStart.pop_back();
            solutionStart.pop_back();

            if (ok) candidates.push_back(neighbor);
        }

        if (candidates.empty()) 
        {
            //Metto la destinazione
            solutionStart.push_back(destNode);
            solution.inPath[destNode] = 1;
            finish = true; //Per uscire

        } else {
            std::vector<long long> costs;

            //per ogni candidato vedo il suo arco che lo collega a last e il suo premio e determino il peso
            for (int node : candidates)
            {
                costs.push_back(obj->getArcCost(last, node) + obj->getNodeCost(node));
            }
            
            long long cmax = *std::max_element(costs.begin(), costs.end());

            std::vector<double> weights;
            for (long long c : costs)
                weights.push_back((double)(cmax - c) + 1.0);

            //Funzione pratica trovata online
            std::discrete_distribution<int> pick(weights.begin(), weights.end());
            int nodeGenerated = candidates[pick(rng)];

            //Aggiungo alla soluzione iniziale
            solutionStart.push_back(nodeGenerated);
            solution.inPath[nodeGenerated] = 1;

            last = nodeGenerated;

        }

    } while (!finish);
    
    //Creiamo una solution e la restituiamo
    solution.nodes = solutionStart;
    solution.cost = this->computeCost(solutionStart);
    solution.load = this->computeLoad(solutionStart);

    return solution;
}

//Mossa di aggiunta di un nodo
// partendo dalla soluzione attuale aggiungo un nodo per ogni posizione tra due nodi
// rispettando vincolo di capacità poi prendo la soluzione migliore e la ritorno costruendo il vicino
// quindi per ogni nodo rimanente seleziono in quale posizione lo metto ed è ammissibile
// lo faccio per il prossimo nodo e poi vedo quale è migliore e lo tengo, ritorno il migliore
Move TabuSearchAlgo::addNodeMove(const Solution& currentSolution, long long bestCost){
    Move bestAdd;

    //Se nessuna è ammissibile ritorna questa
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
                    long long d = computeCost(nodes) - currentSolution.cost;       //    delta = costo nuovo - costo vecchio
                    Move cand = {0, j, i, -1, d};
                    bool aspiration = (currentSolution.cost + d) < bestCost;
                    if ((!isTabuMove(i, -1) || aspiration) && d < bestAdd.delta)                                // 3. salvo se è la migliore finora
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
            if ((!isTabuMove(-1, removed) || aspiration) && d < bestRemove.delta)                                // 3. salvo se è la migliore finora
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
                    if ((!isTabuMove(i, removed) || aspiration) && d < bestReplace.delta)                                // 3. salvo se è la migliore finora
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

bool TabuSearchAlgo::isTabuMove(int nodeIn, int nodeOut) {
    for (const TabuMove& move : this->tabuList) {
        if (nodeIn != -1 && move.addBanned == nodeIn)
            return true;

        if (nodeOut != -1 && move.removeBanned == nodeOut)
            return true;
        
    }
    return false;
}

//Li metto al contrario ovviamente perche se aggiungo un nodo 
//la mossa tabu è poterlo togliere così anche la remove e replace
void TabuSearchAlgo::addTabuMove(int nodeIn, int nodeOut){
    this->tabuList.push_back({nodeOut, nodeIn}); 

    if (this->tabuList.size() > tenure) {
        this->tabuList.pop_front(); //Esce la mossa piu vecchia
    }
}

//Doppio controllo, passando un tour (vettore di nodi) controlla a coppie l'esistenza di un arco
bool TabuSearchAlgo::arcsExist(const std::vector<int>& nodes) {
    for (size_t k = 0; k + 1 < nodes.size(); k++)
        if (!problem->areNeighbors(nodes[k], nodes[k + 1], true))
            return false;
    return true;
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
void TabuSearchAlgo::collectRun(unsigned seed, int tenure, double runTime){
    collector.collect("executionID", executionID);
    if (!Parameters::isCollecting()) return;

    collector.collect("iterations", ++iterations);
    collector.collect("max_no_improve", problem->getNumNodes());
    collector.collect("seed", (int) seed);
    collector.collect("tenure", tenure);
    collector.collect("run_iters", countIter);
    collector.collect("run_time", runTime);
    collector.collect("stop_reason", (int) stopReason);
    collector.collect("ub", incumbent);
    collector.collect("algo_status", algo_status);
    collector.saveRecord();

    collectSolution((int) solutions.size() - 1);  // tour di questa esecuzione
}
