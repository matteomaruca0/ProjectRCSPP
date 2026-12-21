#include <iostream>
#include <vector>
#include <iomanip>
#include "solver.h"
#include "MyAlgorithm.h"

// Vogliamo ottenere un cammino elementare dal nodo di partenza al nodo di destinazione
// che minimizzi il costo rispettando i limiti di capacità
// per ogni c'è un premio (si somma al costo) e un consumo (che consuma la capacità)
// per ogni arco ce un costo (si somma al costo)
int main(int argc, char** argv){
    std::string instance = (argc > 1) ? argv[1] : "instances/toy.txt";
    std::cout << std::fixed << std::setprecision(1);

    Solver pw;
    pw.readProblem(instance);
    pw.setAlgorithms({"PWDefault"});
    pw.addAlgorithm(*new TabuSearchAlgo("Tabu Search Test", pw.getProblem()));
    pw.solve();

    //Dati del problema
    std::cout << "Nome: " << pw.getName() << " | nodi: " << pw.getNumberOfNodes() << std::endl;
    std::cout << "Origine: " << pw.getOrigin() << " | destinazione: " << pw.getDestination() << std::endl;
    std::cout << "Orientato: " << ((pw.isDirected() == 1) ? "Si" : "No") << " | ciclico: " << ((pw.isGraphCyclic() == 1) ? "Si" : "No") << " | simmetrico: " << ((pw.isSymmetric() == 1) ? "Si" : "No" ) << std::endl;
    std::cout << "Risorse (numero di risorse diverse): " << pw.getNumRes() << " | limiti risorsa 0: " << pw.getResLB(0) << " - " << pw.getResUB(0) << std::endl;

    std::cout << std::endl;

    // PWDefault (che raggiunge l'ottimo)
    Path* opt = pw.getAlgorithm(0)->getBestSolution();
    if (!opt) { std::cout << "PWDefault: nessuna soluzione\n"; return 0; }
    std::cout << "\nOttimo PWDefault: " << opt->getTourAsString()
              << " | costo: " << opt->getObjective() << "\n";

    // Tabu Search
    Algorithm* tabu = pw.getAlgorithm(1);
    Path* best = tabu->getBestSolution();
    if (!best) { std::cout << "Tabu: nessuna soluzione\n"; return 0; }

    std::cout << "Migliore Tabu:    " << best->getTourAsString()
              << " | costo: " << best->getObjective()
              << " | risorsa 0: " << best->getConsumption(0) << " / " << pw.getResUB(0) << "\n";

    double gap = 100.0 * (best->getObjective() - opt->getObjective()) / std::abs((double) opt->getObjective());
    std::cout << "Gap: " << gap << " %\n\n";
    
    return 0;
}