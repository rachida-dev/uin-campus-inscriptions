#pragma once
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "CodeUE.hpp"

// Exception métier : l'ajout d'un prérequis créerait un cycle.
class CycleDePrerequis : public std::runtime_error {
public:
    explicit CycleDePrerequis(const std::string& message)
        : std::runtime_error(message) {}
};

// Graphe des prérequis entre UE (liste d'adjacence indexée par code d'UE).
// Invariant : le graphe ne contient jamais de cycle.
class GraphePrerequis {
public:
    // Déclare que `ue` exige `prerequis`.
    // Garantie forte : si un cycle apparaîtrait, on lance une exception
    // AVANT de modifier quoi que ce soit.
    void ajouter(const CodeUE& ue, const CodeUE& prerequis) {
        if (ue == prerequis || exigeTransitivement(prerequis, ue))
            throw CycleDePrerequis("Cycle de prerequis : " + ue.texte()
                                   + " <-> " + prerequis.texte());
        adjacence_[ue].insert(prerequis);
    }

    [[nodiscard]] std::set<CodeUE> prerequisDirects(const CodeUE& ue) const {
        const auto it = adjacence_.find(ue);
        return it == adjacence_.end() ? std::set<CodeUE>{} : it->second;
    }

    // Tous les prérequis, directs et indirects (parcours en profondeur).
    [[nodiscard]] std::set<CodeUE> prerequisTransitifs(const CodeUE& ue) const {
        std::set<CodeUE> vus;
        std::vector<CodeUE> pile{ue};
        while (!pile.empty()) {
            const CodeUE courant = pile.back();
            pile.pop_back();
            for (const CodeUE& p : prerequisDirects(courant))
                if (vus.insert(p).second) pile.push_back(p);
        }
        return vus;
    }

    [[nodiscard]] bool exigeTransitivement(const CodeUE& ue, const CodeUE& autre) const {
        return prerequisTransitifs(ue).contains(autre);
    }
    // Toutes les paires (UE, prérequis), utile pour la sauvegarde.
    [[nodiscard]] const std::map<CodeUE, std::set<CodeUE>>& adjacence() const {
        return adjacence_;
    }
private:
    std::map<CodeUE, std::set<CodeUE>> adjacence_;
};