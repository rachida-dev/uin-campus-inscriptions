#pragma once
#include <algorithm>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "Inscription.hpp"

// Erreur de lecture ou d'ecriture d'un fichier, avec le nom du fichier,
// le numero de ligne (0 = non applicable) et la cause.
// Invariant : le message contient le fichier, la ligne éventuelle et la cause.
class ErreurFichier : public std::runtime_error {
public:
    ErreurFichier(const std::string& fichier, int ligne, const std::string& cause)
        : std::runtime_error(fichier
                             + (ligne > 0 ? " (ligne " + std::to_string(ligne) + ")" : "")
                             + " : " + cause) {}
};

namespace csv {

// Coupe une ligne sur les points-virgules.
inline std::vector<std::string> decouper(const std::string& ligne) {
    std::vector<std::string> champs;
    std::string courant;
    std::stringstream flux{ligne};
    while (std::getline(flux, courant, ';'))
        champs.push_back(courant);
    if (!ligne.empty() && ligne.back() == ';')
        champs.emplace_back();
    return champs;
}

// Lit un fichier : ignore l'en-tete (ligne 1) et les lignes vides,
// et verifie le nombre de colonnes de chaque ligne.
inline std::vector<std::pair<int, std::vector<std::string>>>
lire(const std::string& fichier, std::size_t colonnes) {
    std::ifstream in{fichier};
    if (!in)
        throw ErreurFichier(fichier, 0, "fichier introuvable ou illisible");

    std::vector<std::pair<int, std::vector<std::string>>> lignes;
    std::string texte;
    int numero = 0;
    while (std::getline(in, texte)) {
        ++numero;
        if (!texte.empty() && texte.back() == '\r')
            texte.pop_back();
        if (numero == 1 || texte.empty())
            continue;
        auto champs = decouper(texte);
        if (champs.size() != colonnes)
            throw ErreurFichier(fichier, numero,
                                "nombre de colonnes incorrect (attendu "
                                    + std::to_string(colonnes) + ")");
        lignes.emplace_back(numero, std::move(champs));
    }
    return lignes;
}

inline int entier(const std::string& fichier, int ligne, const std::string& texte) {
    try {
        std::size_t lus = 0;
        const int valeur = std::stoi(texte, &lus);
        if (lus != texte.size())
            throw std::invalid_argument("reste");
        return valeur;
    } catch (const std::exception&) {
        throw ErreurFichier(fichier, ligne, "nombre invalide : " + texte);
    }
}

inline std::ofstream ouvrirEcriture(const std::string& fichier) {
    std::ofstream out{fichier};
    if (!out)
        throw ErreurFichier(fichier, 0, "impossible d'ecrire le fichier");
    return out;
}

}  // namespace csv

// ---------- Catalogue des UE : code;intitule;credits;obligatoire ----------

inline void sauvegarderCatalogue(const std::string& fichier,
                                 const std::vector<LigneUE>& ues) {
    auto out = csv::ouvrirEcriture(fichier);
    out << "code;intitule;credits;obligatoire\n";
    for (const LigneUE& ue : ues) {
        if (ue.intitule().find(';') != std::string::npos)
            throw ErreurFichier(fichier, 0,
                                "l'intitule de " + ue.code().texte() + " contient un ';'");
        out << ue.code() << ';' << ue.intitule() << ';' << ue.credits() << ';'
            << (ue.obligatoire() ? 1 : 0) << '\n';
    }
}

inline std::vector<LigneUE> chargerCatalogue(const std::string& fichier) {
    std::vector<LigneUE> ues;
    std::set<CodeUE> vus;
    for (const auto& [ligne, c] : csv::lire(fichier, 4)) {
        try {
            const int credits = csv::entier(fichier, ligne, c[2]);
            if (c[3] != "0" && c[3] != "1")
                throw ErreurFichier(fichier, ligne, "obligatoire doit valoir 0 ou 1");
            LigneUE ue{CodeUE{c[0]}, c[1], credits, c[3] == "1"};
            if (!vus.insert(ue.code()).second)
                throw ErreurFichier(fichier, ligne, "UE en double : " + c[0]);
            ues.push_back(std::move(ue));
        } catch (const std::invalid_argument& e) {
            throw ErreurFichier(fichier, ligne, e.what());
        }
    }
    return ues;
}

// ---------- Prerequis : ue;prerequis ----------

inline void sauvegarderPrerequis(const std::string& fichier, const GraphePrerequis& g) {
    auto out = csv::ouvrirEcriture(fichier);
    out << "ue;prerequis\n";
    for (const auto& [ue, prerequis] : g.adjacence())
        for (const CodeUE& p : prerequis)
            out << ue << ';' << p << '\n';
}

inline GraphePrerequis chargerPrerequis(const std::string& fichier) {
    GraphePrerequis g;
    for (const auto& [ligne, c] : csv::lire(fichier, 2)) {
        try {
            g.ajouter(CodeUE{c[0]}, CodeUE{c[1]});
        } catch (const std::invalid_argument& e) {
            throw ErreurFichier(fichier, ligne, e.what());
        } catch (const CycleDePrerequis& e) {
            throw ErreurFichier(fichier, ligne, e.what());
        }
    }
    return g;
}

// Verifie que toutes les UE du graphe existent dans le catalogue.
inline void verifierPrerequisConnus(const std::string& fichier,
                                    const std::vector<LigneUE>& catalogue,
                                    const GraphePrerequis& g) {
    std::set<CodeUE> connus;
    for (const LigneUE& ue : catalogue)
        connus.insert(ue.code());
    for (const auto& [ue, prerequis] : g.adjacence()) {
        if (!connus.contains(ue))
            throw ErreurFichier(fichier, 0, "UE inconnue du catalogue : " + ue.texte());
        for (const CodeUE& p : prerequis)
            if (!connus.contains(p))
                throw ErreurFichier(fichier, 0,
                                    "prerequis inconnu du catalogue : " + p.texte());
    }
}

// ---------- Contrats : matricule;ue ----------

inline void sauvegarderContrats(const std::string& fichier,
                                const std::map<std::string, Contrat>& contrats) {
    auto out = csv::ouvrirEcriture(fichier);
    out << "matricule;ue\n";
    for (const auto& [matricule, contrat] : contrats)
        for (const CodeUE& c : contrat.codes())
            out << matricule << ';' << c << '\n';
}

inline std::map<std::string, Contrat>
chargerContrats(const std::string& fichier, const std::vector<LigneUE>& catalogue,
                const GraphePrerequis& graphe, const ServiceInscription& service) {
    std::map<std::string, Contrat> contrats;
    for (const auto& [ligne, c] : csv::lire(fichier, 2)) {
        if (c[0].empty())
            throw ErreurFichier(fichier, ligne, "matricule vide");
        const auto it = std::ranges::find_if(
            catalogue, [&](const LigneUE& u) { return u.code().texte() == c[1]; });
        if (it == catalogue.end())
            throw ErreurFichier(fichier, ligne, "UE inconnue : " + c[1]);
        try {
            // Les prerequis ont deja ete verifies lors de l'inscription d'origine :
            // on les considere donc valides. Le doublon et le maximum de
            // credits sont, eux, reverifies.
            service.inscrire(contrats[c[0]], *it, graphe.prerequisDirects(it->code()));
        } catch (const InscriptionRefusee& e) {
            throw ErreurFichier(fichier, ligne, e.what());
        }
    }
    return contrats;
}