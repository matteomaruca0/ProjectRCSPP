//Contiene la classe
#pragma once

#include "solver.h"

struct Solution {
    std::vector<int>  nodes;     // origine, ..., destinazione (in ordine di visita)
    std::vector<char> inPath;    // inPath[v] = 1 se il nodo v è nel cammino
    long long cost;              // costo totale corrente (archi + nodi), interi scalati
    std::vector<int> load;       // consumo corrente di ogni risorsa
};
struct Move { 
    int type;  // 0 -> add, 1 -> remove 2 -> replace
    int pos; 
    int node; 
    int nodeOut; 
    long long delta; 
};

struct TabuMove {
    int addBanned;      // nodo che non posso aggiungere, -1 se nessuno
    int removeBanned;   // nodo che non posso rimuovere, -1 se nessuno
};

class TabuSearchAlgo : public Algorithm {
    public:
        TabuSearchAlgo(std::string name, Problem* problem);
        ~TabuSearchAlgo() = default;

        //Solve
        void solve() override;

        //Moves
        Move addNodeMove(const Solution& currentSolution);
        Move removeNodeMove(const Solution& currentSolution);
        Move replaceNodeMove(const Solution& currentSolution);

        //Reset
        void resetAlgorithm(int reset_level) override;

    protected:
    private:
        Solution getStartSolution(unsigned seed); 
        std::vector<int> getLengthsTabuList();
        long long computeCost(const std::vector<int>& tour);
        std::vector<int> computeLoad(const std::vector<int>& tour);
        Solution currentSolution;
        std::deque<TabuMove> tabuList;
        unsigned int tenure;
};