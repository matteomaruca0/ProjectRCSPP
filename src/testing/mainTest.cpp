#include <iostream>
#include <vector>
#include <iomanip>
#include <cmath>
#include "solver.h"
#include "MyAlgorithmTest.h"

//Creato un main di test per determinare la grandezza della lista tabu e la soluzione iniziale
// Noi sappiamo che la grandezza della lista non può essere scelta a caso, 
// se troppo piccola permette cicli e non impedisce scelte già prese poco tempo prima,
// se troppo grande rifiuta scelte che sono da tempo nella lista tabu e che potrebbero essere diventate ottimali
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

    //per ogni nodo stampiamo
    //std::cout << "Nodo | costo nodo | consumo risorsa 0" << std::endl;
    //for (int i = 0; i < pw.getNumberOfNodes(); i++)
    //{
    //    std::cout << i << " | " << pw.getNodeCost(i) << " | " << pw.getResNodeConsumption(0, i) << std::endl;
    //}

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

    // --- Dettaglio delle esecuzioni: ordine seed x tenure, come nel ciclo di solve ---
    auto& sols = tabu->getSolutions();
    std::cout << "run | costo | gap %\n";
    for (size_t k = 0; k < sols.size(); k++) {
        double g = 100.0 * (sols[k].getObjective() - opt->getObjective()) / std::abs((double) opt->getObjective());
        std::cout << k << " | " << sols[k].getObjective() << " | " << g << "\n";
    }

    return 0;
}