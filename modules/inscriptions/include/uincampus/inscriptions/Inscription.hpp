#pragma once
#include <ostream>
#include <set>
#include <stdexcept>
#include <string>

#include "CodeUE.hpp"
#include "GraphePrerequis.hpp"
#include "Maquette.hpp"

// Exception métier : une inscription est refusée.
class InscriptionRefusee : public std::runtime_error {
public:
    explicit InscriptionRefusee(const std::string& message)
        : std::runtime_error(message) {}
};

// Limites de crédits pour un semestre.
struct RegleCredits {
    int minimum;
    int maximum;
};

// Contrat pédagogique d'un étudiant : UE inscrites et crédits.
// Invariant : credits_ = somme des crédits des UE inscrites.
// Seul ServiceInscription peut ajouter une UE (donc l'invariant tient).
class Contrat {
public:
    [[nodiscard]] int credits() const { return credits_; }
    [[nodiscard]] bool contient(const CodeUE& code) const { return codes_.contains(code); }
    [[nodiscard]] const std::set<CodeUE>& codes() const { return codes_; }
    void afficher(std::ostream& os) const {
        os << "Contrat pedagogique : " << codes_.size() << " UE, "
           << credits_ << " credits\n";
        for (const CodeUE& c : codes_)
            os << "  - " << c << "\n";
    }

private:
    friend class ServiceInscription;

    void ajouter(const CodeUE& code, int credits) {
        codes_.insert(code);
        credits_ += credits;
    }

    std::set<CodeUE> codes_;
    int credits_ = 0;
};

// Vérifie les règles d'inscription (prérequis, crédits).
// Invariant : minimum <= maximum (vérifié par le constructeur).
class ServiceInscription {
public:
    ServiceInscription(const GraphePrerequis& graphe, RegleCredits regle)
        : graphe_(graphe), regle_(regle) {
        if (regle_.minimum < 0 || regle_.minimum > regle_.maximum)
            throw std::invalid_argument("Regle de credits invalide");
    }

    // Garantie forte : toutes les vérifications ont lieu AVANT de modifier
    // le contrat. Une inscription refusée n'a donc aucun effet.
    void inscrire(Contrat& contrat, const LigneUE& ue,
                  const std::set<CodeUE>& validees) const {
        if (contrat.contient(ue.code()))
            throw InscriptionRefusee(ue.code().texte() + " : deja inscrit");

        for (const CodeUE& p : graphe_.prerequisDirects(ue.code()))
            if (!validees.contains(p))
                throw InscriptionRefusee(ue.code().texte()
                                         + " : prerequis non valide (" + p.texte() + ")");

        if (contrat.credits() + ue.credits() > regle_.maximum)
            throw InscriptionRefusee(ue.code().texte()
                                     + " : maximum de credits depasse");

        contrat.ajouter(ue.code(), ue.credits());
    }

    // À appeler quand l'étudiant valide son contrat complet.
    void verifierMinimum(const Contrat& contrat) const {
        if (contrat.credits() < regle_.minimum)
            throw InscriptionRefusee("Minimum de credits non atteint");
    }

private:
    const GraphePrerequis& graphe_;
    RegleCredits regle_;
};