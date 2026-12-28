#include <iostream>
#include <set>

#include "uincampus/inscriptions/Inscription.hpp"

namespace {

int echecs = 0;

void verifier(bool condition, const char* nom) {
    std::cout << (condition ? "OK     : " : "ECHEC  : ") << nom << "\n";
    if (!condition) ++echecs;
}

bool refuse(Contrat& c, const ServiceInscription& s, const LigneUE& ue,
            const std::set<CodeUE>& validees) {
    try {
        s.inscrire(c, ue, validees);
        return false;
    } catch (const InscriptionRefusee&) {
        return true;
    }
}

}  // namespace

int main() {
    GraphePrerequis g;
    g.ajouter(CodeUE{"INF201"}, CodeUE{"INF101"});
    g.ajouter(CodeUE{"INF301"}, CodeUE{"INF201"});

    const ServiceInscription service{g, RegleCredits{6, 9}};
    const LigneUE inf101{CodeUE{"INF101"}, "Intro", 4, true};
    const LigneUE inf201{CodeUE{"INF201"}, "POO", 6, true};
    const LigneUE inf301{CodeUE{"INF301"}, "Avance", 6, true};

    Contrat c1;
    service.inscrire(c1, inf101, {});
    verifier(c1.credits() == 4, "inscription sans prerequis");

    Contrat c2;
    service.inscrire(c2, inf201, {CodeUE{"INF101"}});
    verifier(c2.contient(CodeUE{"INF201"}), "prerequis direct valide");

    Contrat c3;
    verifier(refuse(c3, service, inf301, {CodeUE{"INF101"}}),
             "prerequis transitif manquant refuse");

    Contrat c4;
    service.inscrire(c4, inf101, {});
    verifier(refuse(c4, service, inf201, {CodeUE{"INF101"}}),
             "maximum de credits refuse");
    verifier(c4.credits() == 4 && !c4.contient(CodeUE{"INF201"}),
             "refus sans effet sur le contrat");

    verifier(refuse(c1, service, inf101, {}), "double inscription refusee");

    bool minimumRefuse = false;
    try {
        service.verifierMinimum(c1);
    } catch (const InscriptionRefusee&) {
        minimumRefuse = true;
    }
    verifier(minimumRefuse, "minimum de credits refuse");

    c2.afficher(std::cout);
    return echecs == 0 ? 0 : 1;
}
