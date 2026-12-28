#include <print>

#include "uincampus/inscriptions/GraphePrerequis.hpp"

int main() {
    GraphePrerequis g;
    g.ajouter(CodeUE{"INF201"}, CodeUE{"INF101"});
    g.ajouter(CodeUE{"INF301"}, CodeUE{"INF201"});

    std::println("INF301 exige {} UE (attendu : 2)",
                 g.prerequisTransitifs(CodeUE{"INF301"}).size());

    try {
        g.ajouter(CodeUE{"INF101"}, CodeUE{"INF101"});
        std::println("ERREUR : cycle de longueur 1 non detecte");
    } catch (const CycleDePrerequis&) {
        std::println("Cycle de longueur 1 refuse : OK");
    }
    try {
        g.ajouter(CodeUE{"INF101"}, CodeUE{"INF201"});
        std::println("ERREUR : cycle de longueur 2 non detecte");
    } catch (const CycleDePrerequis&) {
        std::println("Cycle de longueur 2 refuse : OK");
    }
    try {
        g.ajouter(CodeUE{"INF101"}, CodeUE{"INF301"});
        std::println("ERREUR : cycle de longueur 3 non detecte");
    } catch (const CycleDePrerequis&) {
        std::println("Cycle de longueur 3 refuse : OK");
    }
}
