// Menu en mode texte du module Inscriptions et prerequis.
// Codes de retour : 0 succes, 1 erreur de fichier, 2 saisie interrompue.
#include <algorithm>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "uincampus/inscriptions/Inscription.hpp"
#include "uincampus/inscriptions/Persistence.hpp"

namespace {

// Limites de credits d'un semestre (a adapter si besoin).
constexpr RegleCredits regleSemestre{6, 12};

// Leve quand l'entree est fermee (Ctrl+Z puis Entree sous Windows).
struct SaisieInterrompue {};

// Les donnees du module. Le service d'inscription garde une reference
// vers le graphe : cet objet ne doit donc pas etre deplace.
struct Donnees {
    std::vector<LigneUE> catalogue;
    GraphePrerequis graphe;
    std::map<std::string, Contrat> contrats;
};

std::string saisir(const std::string& invite) {
    std::cout << invite << std::flush;
    std::string ligne;
    if (!std::getline(std::cin, ligne))
        throw SaisieInterrompue{};
    return ligne;
}

std::optional<LigneUE> chercher(const Donnees& d, const std::string& code) {
    const auto it = std::ranges::find_if(
        d.catalogue, [&](const LigneUE& u) { return u.code().texte() == code; });
    if (it == d.catalogue.end())
        return std::nullopt;
    return *it;
}

std::set<CodeUE> lireCodes(const std::string& ligne) {
    std::set<CodeUE> codes;
    std::istringstream flux{ligne};
    std::string mot;
    while (flux >> mot)
        codes.insert(CodeUE{mot});
    return codes;
}

void afficherMenu() {
    std::cout << "\n=== Inscriptions pedagogiques ===\n"
                 "1. Afficher le catalogue des UE\n"
                 "2. Afficher les prerequis\n"
                 "3. Ajouter un prerequis\n"
                 "4. Inscrire un etudiant a une UE\n"
                 "5. Afficher le contrat d'un etudiant\n"
                 "6. Valider le contrat d'un etudiant\n"
                 "7. Sauvegarder\n"
                 "0. Quitter\n";
}

int choisirOption() {
    for (;;) {
        const std::string texte = saisir("Votre choix : ");
        try {
            std::size_t lus = 0;
            const int n = std::stoi(texte, &lus);
            if (lus == texte.size() && n >= 0 && n <= 7)
                return n;
        } catch (const std::exception&) {
        }
        std::cout << "Choix invalide : tapez un nombre entre 0 et 7.\n";
    }
}

void afficherCatalogue(const Donnees& d) {
    std::cout << "UE du catalogue :\n";
    for (const LigneUE& ue : d.catalogue)
        ue.afficher(std::cout, 1);
}

void afficherPrerequis(const Donnees& d) {
    if (d.graphe.adjacence().empty()) {
        std::cout << "Aucun prerequis.\n";
        return;
    }
    for (const auto& [ue, prerequis] : d.graphe.adjacence()) {
        std::cout << "  " << ue << " exige :";
        for (const CodeUE& p : prerequis)
            std::cout << ' ' << p;
        std::cout << '\n';
    }
}

void ajouterPrerequis(Donnees& d, bool& modifie) {
    const std::string ue = saisir("UE qui a un prerequis : ");
    const std::string prerequis = saisir("UE prerequise : ");
    if (!chercher(d, ue) || !chercher(d, prerequis)) {
        std::cout << "Refuse : UE inconnue du catalogue.\n";
        return;
    }
    try {
        d.graphe.ajouter(CodeUE{ue}, CodeUE{prerequis});
        modifie = true;
        std::cout << "Prerequis ajoute.\n";
    } catch (const std::exception& e) {
        std::cout << "Refuse : " << e.what() << "\n";
    }
}

void inscrire(Donnees& d, const ServiceInscription& service, bool& modifie) {
    const std::string matricule = saisir("Matricule de l'etudiant : ");
    if (matricule.empty()) {
        std::cout << "Matricule vide : operation annulee.\n";
        return;
    }
    const auto ue = chercher(d, saisir("Code de l'UE : "));
    if (!ue) {
        std::cout << "Refuse : UE inconnue du catalogue.\n";
        return;
    }
    const std::string validees = saisir(
        "UE deja validees par l'etudiant (codes separes par des espaces, vide si aucune) : ");
    try {
        // On travaille sur une copie : un refus ne change rien.
        Contrat contrat = d.contrats.contains(matricule) ? d.contrats.at(matricule) : Contrat{};
        service.inscrire(contrat, *ue, lireCodes(validees));
        d.contrats[matricule] = contrat;
        modifie = true;
        std::cout << "Inscription acceptee : " << ue->code() << " (" << ue->credits()
                  << " credits).\n";
    } catch (const std::exception& e) {
        std::cout << "Inscription refusee : " << e.what() << "\n";
    }
}

void afficherContrat(const Donnees& d) {
    const std::string matricule = saisir("Matricule de l'etudiant : ");
    const auto it = d.contrats.find(matricule);
    if (it == d.contrats.end()) {
        std::cout << "Aucun contrat pour ce matricule.\n";
        return;
    }
    it->second.afficher(std::cout);
}

void validerContrat(const Donnees& d, const ServiceInscription& service) {
    const std::string matricule = saisir("Matricule de l'etudiant : ");
    const auto it = d.contrats.find(matricule);
    if (it == d.contrats.end()) {
        std::cout << "Aucun contrat pour ce matricule.\n";
        return;
    }
    try {
        service.verifierMinimum(it->second);
        std::cout << "Contrat valide (" << it->second.credits() << " credits).\n";
    } catch (const InscriptionRefusee& e) {
        std::cout << "Contrat non valide : " << e.what() << " (" << it->second.credits()
                  << " credits).\n";
    }
}

bool sauvegarder(const Donnees& d, const std::string& dossier) {
    try {
        sauvegarderCatalogue(dossier + "catalogue.csv", d.catalogue);
        sauvegarderPrerequis(dossier + "prerequis.csv", d.graphe);
        sauvegarderContrats(dossier + "contrats.csv", d.contrats);
        std::cout << "Donnees sauvegardees dans " << dossier << "\n";
        return true;
    } catch (const ErreurFichier& e) {
        std::cout << "Erreur : " << e.what() << "\n";
        return false;
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string dossier = "donnees/";
    if (argc > 1) {
        const std::string arg = argv[1];
        if (arg == "--aide") {
            std::cout << "Usage : uin-inscriptions [dossier_des_donnees]\n"
                         "Le dossier contient catalogue.csv, prerequis.csv et contrats.csv.\n";
            return 0;
        }
        dossier = arg;
        if (dossier.back() != '/' && dossier.back() != '\\')
            dossier += '/';
    }

    Donnees d;
    const ServiceInscription service{d.graphe, regleSemestre};
    try {
        d.catalogue = chargerCatalogue(dossier + "catalogue.csv");
        d.graphe = chargerPrerequis(dossier + "prerequis.csv");
        verifierPrerequisConnus(dossier + "prerequis.csv", d.catalogue, d.graphe);
        d.contrats = chargerContrats(dossier + "contrats.csv", d.catalogue, d.graphe, service);
    } catch (const ErreurFichier& e) {
        std::cerr << "Erreur : " << e.what() << "\n";
        return 1;
    }
    std::cout << "Donnees chargees : " << d.catalogue.size() << " UE, "
              << d.contrats.size() << " contrat(s).\n";

    bool modifie = false;
    try {
        for (;;) {
            afficherMenu();
            switch (choisirOption()) {
                case 1: afficherCatalogue(d); break;
                case 2: afficherPrerequis(d); break;
                case 3: ajouterPrerequis(d, modifie); break;
                case 4: inscrire(d, service, modifie); break;
                case 5: afficherContrat(d); break;
                case 6: validerContrat(d, service); break;
                case 7:
                    if (sauvegarder(d, dossier))
                        modifie = false;
                    break;
                case 0:
                    if (modifie) {
                        const std::string reponse = saisir("Sauvegarder avant de quitter ? (o/n) : ");
                        if (reponse == "o" || reponse == "O")
                            sauvegarder(d, dossier);
                    }
                    std::cout << "Au revoir.\n";
                    return 0;
            }
        }
    } catch (const SaisieInterrompue&) {
        std::cerr << "\nSaisie interrompue.\n";
        return 2;
    }
}
