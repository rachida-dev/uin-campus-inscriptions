#include <fstream>
#include <iostream>
#include <map>
#include <string>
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

template <typename Exception, typename Fonction>
bool leve(Fonction f) {
    try {
        f();
    } catch (const Exception& e) {
        std::cout << "         message : " << e.what() << "\n";
        return true;
    }
    return false;
}

void ecrire(const std::string& fichier, const std::string& contenu) {
    std::ofstream out{fichier};
    out << contenu;
}

}  // namespace

int main() {
    std::vector<LigneUE> catalogue;
    catalogue.emplace_back(CodeUE{"INF101"}, "Intro", 4, true);
    catalogue.emplace_back(CodeUE{"INF201"}, "POO en C++", 6, true);

    GraphePrerequis g;
    g.ajouter(CodeUE{"INF201"}, CodeUE{"INF101"});

    // --- Aller-retour : sauvegarder puis recharger ---
    sauvegarderCatalogue("t_catalogue.csv", catalogue);
    sauvegarderPrerequis("t_prerequis.csv", g);

    const auto catalogue2 = chargerCatalogue("t_catalogue.csv");
    verifier(catalogue2.size() == 2 && catalogue2[1].credits() == 6
                 && catalogue2[1].intitule() == "POO en C++",
             "aller-retour du catalogue");

    const auto g2 = chargerPrerequis("t_prerequis.csv");
    verifier(g2.prerequisDirects(CodeUE{"INF201"}).contains(CodeUE{"INF101"}),
             "aller-retour des prerequis");

    const ServiceInscription service{g2, RegleCredits{6, 10}};
    Contrat c;
    service.inscrire(c, catalogue2[0], {});
    service.inscrire(c, catalogue2[1], {CodeUE{"INF101"}});
    std::map<std::string, Contrat> contrats;
    contrats["E2026001"] = c;
    sauvegarderContrats("t_contrats.csv", contrats);

    const auto contrats2 = chargerContrats("t_contrats.csv", catalogue2, g2, service);
    verifier(contrats2.at("E2026001").credits() == 10
                 && contrats2.at("E2026001").contient(CodeUE{"INF201"}),
             "aller-retour des contrats");

    // --- Fichiers invalides : refus avec un message clair ---
    verifier(leve<ErreurFichier>([] { (void)chargerCatalogue("n_existe_pas.csv"); }),
             "fichier introuvable refuse (erreur)");

    ecrire("t_mauvais1.csv", "ue;prerequis\nINF201\n");
    verifier(leve<ErreurFichier>([] { (void)chargerPrerequis("t_mauvais1.csv"); }),
             "mauvais nombre de colonnes refuse (erreur)");

    ecrire("t_mauvais2.csv", "code;intitule;credits;obligatoire\nINF101;Intro;abc;1\n");
    verifier(leve<ErreurFichier>([] { (void)chargerCatalogue("t_mauvais2.csv"); }),
             "credits non numeriques refuses (erreur)");

    ecrire("t_cycle.csv", "ue;prerequis\nA1;B1\nB1;A1\n");
    verifier(leve<ErreurFichier>([] { (void)chargerPrerequis("t_cycle.csv"); }),
             "cycle dans le fichier refuse (erreur)");

    ecrire("t_inconnue.csv", "matricule;ue\nE2026002;ZZZ999\n");
    verifier(leve<ErreurFichier>([&] {
                 (void)chargerContrats("t_inconnue.csv", catalogue2, g2, service);
             }),
             "UE inconnue dans un contrat refusee (erreur)");

    std::cout << "\n" << (total - echecs) << " / " << total << " verifications reussies\n";
    return echecs == 0 ? 0 : 1;
}
