#pragma once

#include "uincampus/administratif.hpp"
#include "uincampus/enseignant.hpp"
#include "uincampus/etudiant.hpp"
#include "uincampus/semestre.hpp"
#include <filesystem>
#include <span>
#include <vector>

namespace uin {

/// Ensemble des données d'une session UIN-Campus (sans Promotion/Matricule).
struct DonneesUIN {
  Semestre semestre;
  std::vector<Etudiant> etudiants;
  Enseignant responsable;
  Administratif agent;
};

/// Version du format des fichiers écrits par sauvegarder().
inline constexpr int versionFormat = 1;

/// Sauvegarde au format JSON : écriture dans un fichier temporaire, puis
/// remplacement.
/// @throws ErreurFichier si l'écriture échoue
void sauvegarder(const DonneesUIN &donnees,
                 const std::filesystem::path &chemin);

/// Recharge des données sauvegardées ; tous les objets sont reconstruits par
/// leurs constructeurs.
/// @throws FormatInvalide si le fichier est illisible, incohérent ou d'une
/// autre version
[[nodiscard]] DonneesUIN charger(const std::filesystem::path &chemin);

/// Exporte les notes au format CSV pour tableur (BOM UTF-8, « ; », virgule
/// décimale).
/// @throws ErreurFichier si l'écriture échoue
void exporterNotesCsv(std::span<const Etudiant> etudiants,
                      const std::filesystem::path &chemin);

} // namespace uin