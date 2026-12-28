#include <iostream>
#include <memory>

#include "uincampus/inscriptions/Maquette.hpp"

int main() {
    Groupe formation{"Licence Informatique"};
    auto s3 = std::make_unique<Groupe>("Semestre 3");
    auto bloc = std::make_unique<Groupe>("Bloc Programmation");

    bloc->ajouter(std::make_unique<LigneUE>(CodeUE{"INF201"}, "POO en C++", 6, true));
    bloc->ajouter(std::make_unique<LigneUE>(CodeUE{"INF202"}, "Algorithmique", 4, false));

    s3->ajouter(std::move(bloc));
    formation.ajouter(std::move(s3));

    formation.afficher(std::cout, 0);
}
