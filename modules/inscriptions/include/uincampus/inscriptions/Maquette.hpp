#pragma once
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "CodeUE.hpp"

// Élément de la maquette : une UE ou un regroupement d'éléments.
// Classe de base abstraite, destructeur virtuel.
// Interface sans donnée : pas d'invariant propre.
class ElementMaquette {
public:
    virtual ~ElementMaquette() = default;
    [[nodiscard]] virtual int credits() const = 0;
    virtual void afficher(std::ostream& os, int niveau) const = 0;
};

// Une UE de la maquette.
// Invariant : crédits strictement positifs.
class LigneUE final : public ElementMaquette {
public:
    LigneUE(CodeUE code, std::string intitule, int credits, bool obligatoire)
        : code_(std::move(code)), intitule_(std::move(intitule)),
          credits_(credits), obligatoire_(obligatoire) {
        if (credits_ <= 0)
            throw std::invalid_argument("Credits invalides");
    }

    [[nodiscard]] int credits() const override { return credits_; }
    [[nodiscard]] const CodeUE& code() const { return code_; }
    [[nodiscard]] const std::string& intitule() const { return intitule_; }
    [[nodiscard]] bool obligatoire() const { return obligatoire_; }

    void afficher(std::ostream& os, int niveau) const override {
        os << std::string(static_cast<std::size_t>(niveau) * 2, ' ')
           << code_ << " - " << intitule_ << " (" << credits_ << " cr, "
           << (obligatoire_ ? "obligatoire" : "optionnelle") << ")\n";
    }

private:
    CodeUE code_;
    std::string intitule_;
    int credits_;
    bool obligatoire_;
};

// Un regroupement : formation, année, semestre ou bloc.
// Il possède ses enfants (unique_ptr : pas de new ni delete).
class Groupe final : public ElementMaquette {
public:
    explicit Groupe(std::string nom) : nom_(std::move(nom)) {}

    void ajouter(std::unique_ptr<ElementMaquette> element) {
        if (!element)
            throw std::invalid_argument("Element nul");
        enfants_.push_back(std::move(element));
    }

    [[nodiscard]] int credits() const override {
        int total = 0;
        for (const auto& e : enfants_)
            total += e->credits();
        return total;
    }

    void afficher(std::ostream& os, int niveau) const override {
        os << std::string(static_cast<std::size_t>(niveau) * 2, ' ')
           << nom_ << " [" << credits() << " cr]\n";
        for (const auto& e : enfants_)
            e->afficher(os, niveau + 1);
    }

private:
    std::string nom_;
    std::vector<std::unique_ptr<ElementMaquette>> enfants_;
};