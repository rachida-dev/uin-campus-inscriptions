#include <iostream>
#include <memory>
#include <set>
#include <utility>
#include <fstream>
#include <vector>

#include "uincampus/inscriptions/Persistence.hpp"

namespace {

int total = 0;
int echecs = 0;

void verifier(bool condition, const char* nom) {
    ++total;
    std::cout << (condition ? "OK     : " : "ECHEC  : ") << nom << "\n";
    if (!condition) ++echecs;
}

// Vrai si la fonction lance l'exception attendue.
template <typename Exception, typename Fonction>
bool leve(Fonction f) {
    try {
        f();
    } catch (const Exception&) {
        return true;
    }
    return false;
}

}  // namespace

int main() {
    // --- CodeUE ---
    verifier(CodeUE{"INF101"}.texte() == "INF101", "code d'UE valide accepte");
    verifier(leve<std::invalid_argument>([] { const CodeUE c{""}; (void)c; }),
             "code d'UE vide refuse (erreur)");

    // --- Graphe des prerequis ---
    GraphePrerequis g;
    g.ajouter(CodeUE{"INF201"}, CodeUE{"INF101"});
    g.ajouter(CodeUE{"INF301"}, CodeUE{"INF201"});
    verifier(g.prerequisTransitifs(CodeUE{"INF301"}).size() == 2,
             "prerequis transitifs de INF301");
    verifier(leve<CycleDePrerequis>([&] { g.ajouter(CodeUE{"INF101"}, CodeUE{"INF101"}); }),
             "cycle de longueur 1 refuse (erreur)");
    verifier(leve<CycleDePrerequis>([&] { g.ajouter(CodeUE{"INF101"}, CodeUE{"INF201"}); }),
             "cycle de longueur 2 refuse (erreur)");
    verifier(leve<CycleDePrerequis>([&] { g.ajouter(CodeUE{"INF101"}, CodeUE{"INF301"}); }),
             "cycle de longueur 3 refuse (erreur)");
    verifier(g.prerequisDirects(CodeUE{"INF101"}).empty(),
             "cycle refuse sans modifier le graphe");

    // --- Maquette ---
    Groupe formation{"Licence Informatique"};
    auto bloc = std::make_unique<Groupe>("Bloc Programmation");
    bloc->ajouter(std::make_unique<LigneUE>(CodeUE{"INF201"}, "POO", 6, true));
    bloc->ajouter(std::make_unique<LigneUE>(CodeUE{"INF202"}, "Algo", 4, false));
    formation.ajouter(std::move(bloc));
    verifier(formation.credits() == 10, "total des credits de la maquette");
    verifier(leve<std::invalid_argument>(
                 [] { const LigneUE u{CodeUE{"X1"}, "Nul", 0, true}; (void)u; }),
             "UE a zero credit refusee (erreur)");

    // --- Inscription ---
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
    verifier(leve<InscriptionRefusee>(
                 [&] { service.inscrire(c3, inf301, {CodeUE{"INF101"}}); }),
             "prerequis transitif manquant refuse (erreur)");

    Contrat c4;
    service.inscrire(c4, inf101, {});
    verifier(leve<InscriptionRefusee>(
                 [&] { service.inscrire(c4, inf201, {CodeUE{"INF101"}}); }),
             "maximum de credits refuse (erreur)");
    verifier(c4.credits() == 4 && !c4.contient(CodeUE{"INF201"}),
             "refus sans effet sur le contrat");
    verifier(leve<InscriptionRefusee>([&] { service.inscrire(c1, inf101, {}); }),
             "double inscription refusee (erreur)");
    verifier(leve<InscriptionRefusee>([&] { service.verifierMinimum(c1); }),
             "minimum de credits refuse (erreur)");

    // --- Fichiers : a ajouter quand Persistance.hpp existera ---
    // aller-retour CSV : sauvegarder puis recharger, et comparer
    // fichier corrompu : doit etre refuse avec un message clair
    // --- Fichiers : aller-retour et fichier corrompu ---
    {
        std::vector<LigneUE> catalogue;
        catalogue.emplace_back(CodeUE{"INF101"}, "Intro", 4, true);
        catalogue.emplace_back(CodeUE{"INF201"}, "POO", 6, true);
        sauvegarderCatalogue("v_catalogue.csv", catalogue);
        sauvegarderPrerequis("v_prerequis.csv", g);

        const auto catalogue2 = chargerCatalogue("v_catalogue.csv");
        const auto g2 = chargerPrerequis("v_prerequis.csv");
        verifier(catalogue2.size() == 2
                     && g2.prerequisDirects(CodeUE{"INF201"}).contains(CodeUE{"INF101"}),
                 "aller-retour par fichier (catalogue et prerequis)");

        {
            std::ofstream out{"v_corrompu.csv"};
            out << "ue;prerequis\nINF201\n";
        }
        verifier(leve<ErreurFichier>([] { (void)chargerPrerequis("v_corrompu.csv"); }),
                 "fichier corrompu refuse (erreur)");
    }
    std::cout << "\n" << (total - echecs) << " / " << total << " verifications reussies\n";
    return echecs == 0 ? 0 : 1;
}
