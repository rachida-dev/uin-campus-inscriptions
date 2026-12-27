#pragma once
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

// Code d'une UE (ex. "INF101").
// Invariant : jamais vide, sans espace.
class CodeUE {
public:
    explicit CodeUE(std::string valeur) : valeur_(std::move(valeur)) {
        if (valeur_.empty() || valeur_.find(' ') != std::string::npos)
            throw std::invalid_argument("Code d'UE invalide");
    }

    [[nodiscard]] const std::string& texte() const { return valeur_; }

    friend bool operator==(const CodeUE&, const CodeUE&) = default;
    friend auto operator<=>(const CodeUE&, const CodeUE&) = default;

    friend std::ostream& operator<<(std::ostream& os, const CodeUE& c) {
        return os << c.valeur_;
    }

private:
    std::string valeur_;
};