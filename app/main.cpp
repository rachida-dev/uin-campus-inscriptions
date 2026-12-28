#include "uincampus/uincampus.hpp"
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <format>
#include <memory>
#include <optional>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

enum class Suite { Continuer, Terminer, Erreur };

struct Options {
  Suite suite{Suite::Continuer};
  std::optional<std::filesystem::path> donnees;
  std::optional<std::filesystem::path> exportCsv;
};

void afficherAide(std::string_view programme) {
  std::println("Usage : {} [--version | -v] [--aide | -h] "
               "[--donnees FICHIER.json] [--export-csv FICHIER.csv]",
               programme);
  std::println("  --version, -v           Affiche la version du programme");
  std::println("  --aide, -h              Affiche cette aide");
  std::println("  --donnees FICHIER       Charge les données si le fichier "
               "existe, sinon les saisit ;");
  std::println(
      "                          dans les deux cas, les sauvegarde dans "
      "ce fichier à la fin");
  std::println("  --export-csv FICHIER    Exporte les notes au format CSV "
               "(tableur)");
}

[[nodiscard]] Options traiterOptions(std::span<char *const> args) {
  Options options;
  const std::string_view programme = args.empty() ? "uin-campus" : args[0];

  for (std::size_t i{1}; i < args.size(); ++i) {
    const std::string_view arg{args[i]};
    if (arg == "--aide" || arg == "-h") {
      afficherAide(programme);
      options.suite = Suite::Terminer;
      return options;
    }
    if (arg == "--version" || arg == "-v") {
      std::println("UIN-Campus {}", uin::version());
      options.suite = Suite::Terminer;
      return options;
    }
    if (arg == "--donnees" || arg == "--export-csv") {
      if (i + 1 >= args.size()) {
        std::println(stderr, "L'option {} attend un chemin de fichier", arg);
        options.suite = Suite::Erreur;
        return options;
      }
      std::filesystem::path chemin{args[++i]};
      (arg == "--donnees" ? options.donnees : options.exportCsv) =
          std::move(chemin);
      continue;
    }
    std::println(stderr, "Option inconnue : {}", arg);
    afficherAide(programme);
    options.suite = Suite::Erreur;
    return options;
  }
  return options;
}

[[nodiscard]] uin::EtatCivil saisirEtatCivil() {
  return {
      .nom = uin::lireTexteNonVide("  Nom : "),
      .prenom = uin::lireTexteNonVide("  Prénom : "),
  };
}

[[nodiscard]] uin::Grade saisirGrade() {
  std::println("  1. Assistant  2. Maître-assistant  3. Maître de conférences  "
               "4. Professeur");
  return static_cast<uin::Grade>(uin::lireEntier("  Grade (1 à 4) : ", 1, 4) -
                                 1);
}

void afficherSignataire(std::string_view role, const uin::Personne &personne) {
  std::println("{:<26}{} ({})", role, personne.nomComplet(), personne.statut());
}

void afficherAnnuaire(std::span<const uin::Personne *const> personnes) {
  std::println("\n{:=<64}", "");
  std::println("Annuaire ({} personnes)", personnes.size());
  std::println("{:=<64}", "");
  for (const uin::Personne *p : personnes) {
    std::println("{:<26}{}", p->statut(), p->nomComplet());
  }
}

void afficherReleve(const uin::Etudiant &etudiant,
                    const uin::Enseignant &responsable,
                    const uin::Administratif &agent) {
  std::println("\n{:=<72}", "");
  std::println("Relevé de notes — {} ({})", etudiant.nomComplet(),
               etudiant.matricule());
  std::println("{:=<72}", "");
  std::println("{:<8} {:<30} {:>5} {:>8} {:>6} {}", "Code", "Intitulé", "Coef",
               "Crédits", "Note", "Statut");
  std::println("{:-<72}", "");
  for (const auto &[ue, note] : etudiant.resultats()) {
    std::println("{:<8} {:<30} {:>5} {:>8} {:>6.2f} {}", ue->code(),
                 ue->intitule(), ue->coefficient(), ue->credits(),
                 note.valeur(),
                 note.estValidante() ? "Validée" : "Non validée");
  }
  std::println("{:-<72}", "");
  if (etudiant.aDesResultats()) {
    std::println("Moyenne : {:.2f}\nCrédits : {} / {}\nMention : {}",
                 uin::arrondir(etudiant.moyenne()), etudiant.creditsObtenus(),
                 etudiant.creditsInscrits(), uin::libelle(etudiant.mention()));
  }
  std::println("{:-<72}", "");
  afficherSignataire("Visa du responsable :", responsable);
  afficherSignataire("Établi par :", agent);
}

[[nodiscard]] std::unique_ptr<uin::ModeEvaluation> saisirModeEvaluation() {
  std::println("  Mode d'évaluation : 1. Examen seul  2. Contrôle continu + "
               "examen  3. Moyenne de devoirs");
  uin::ParametresEvaluation p;
  switch (uin::lireEntier("  Choix (1 à 3) : ", 1, 3)) {
  case 1:
    p.type = uin::TypeEvaluation::ExamenSeul;
    break;
  case 2:
    p.type = uin::TypeEvaluation::ControleContinuEtExamen;
    p.poidsControleContinu =
        static_cast<double>(uin::lireEntier(
            "  Poids du contrôle continu en % (10 à 90) : ", 10, 90)) /
        100.0;
    break;
  default:
    p.type = uin::TypeEvaluation::MoyenneDesDevoirs;
    p.nombreDevoirs = uin::lireEntier("  Nombre de devoirs (2 à 10) : ", 2, 10);
    break;
  }
  return uin::creerModeEvaluation(p);
}

[[nodiscard]] uin::UE saisirUE(int numero) {
  std::println("\nUE {}", numero);
  std::string code = uin::lireTexteNonVide("  Code : ");
  std::string intitule = uin::lireTexteNonVide("  Intitulé : ");
  const int credits = uin::lireEntier("  Crédits (1 à 30) : ", 1, 30);
  const int coefficient =
      uin::lireEntier("  Coefficient (1 à 10, 0 = égal aux crédits) : ", 0, 10);
  auto evaluation = saisirModeEvaluation();
  return uin::UE{std::move(code), std::move(intitule), credits,
                 static_cast<double>(coefficient == 0 ? credits : coefficient),
                 std::move(evaluation)};
}

[[nodiscard]] uin::Note saisirNoteFinale(const uin::UE &ue) {
  const uin::ModeEvaluation &evaluation = ue.evaluation();
  std::vector<uin::Note> epreuves;
  epreuves.reserve(evaluation.nombreEpreuves());
  for (std::size_t k{0}; k < evaluation.nombreEpreuves(); ++k) {
    epreuves.emplace_back(uin::lireNote(std::format(
        "    {} — {} : ", ue.code(), evaluation.libelleEpreuve(k))));
  }
  return ue.noteFinale(epreuves);
}

[[nodiscard]] uin::DonneesUIN saisirDonnees() {
  std::println("Responsable pédagogique");
  uin::EtatCivil etatCivilResponsable = saisirEtatCivil();
  const uin::Grade grade = saisirGrade();
  uin::Enseignant responsable{std::move(etatCivilResponsable), grade,
                              uin::lireTexteNonVide("  Spécialité : ")};

  std::println("\nAgent de scolarité");
  uin::Administratif agent{saisirEtatCivil(), "Scolarité",
                           uin::lireTexteNonVide("  Fonction : ")};

  uin::Semestre semestre{
      uin::lireTexteNonVide("\nSemestre (ex. B2 Informatique — S3) : ")};
  const int nbUE = uin::lireEntier("Nombre d'UE (1 à 30) : ", 1, 30);
  for (int i{1}; i <= nbUE; ++i) {
    try {
      semestre.ajouterUE(saisirUE(i));
    } catch (const uin::ConflitDonnees &e) {
      std::println(stderr, "  {} — UE ignorée", e.what());
    }
  }

  std::println("\nProgramme — {} ({} crédits)", semestre.libelle(),
               semestre.totalCredits());
  for (const auto &ue : semestre.ues()) {
    std::println("  {:<8} {:<30} {:>2} cr. {}", ue->code(), ue->intitule(),
                 ue->credits(), ue->evaluation().description());
  }

  const int nbEtudiants = uin::lireEntier("\nNombre d'étudiants : ", 1, 200);
  std::vector<uin::Etudiant> etudiants;
  etudiants.reserve(static_cast<std::size_t>(nbEtudiants));

  for (int i{1}; i <= nbEtudiants; ++i) {
    std::println("\nÉtudiant {}", i);
    uin::Etudiant etudiant{{
        .matricule = uin::lireTexteNonVide("Matricule : "),
        .nom = uin::lireTexteNonVide("Nom : "),
        .prenom = uin::lireTexteNonVide("Prénom : "),
    }};

    for (const auto &ue : semestre.ues()) {
      etudiant.enregistrerResultat(ue, saisirNoteFinale(*ue));
    }

    etudiants.push_back(std::move(etudiant));
  }

  return uin::DonneesUIN{
      .semestre = std::move(semestre),
      .etudiants = std::move(etudiants),
      .responsable = std::move(responsable),
      .agent = std::move(agent),
  };
}

void afficherRapports(const uin::DonneesUIN &d) {
  for (const auto &ue : d.semestre.ues()) {
    std::println("UE {} partagée par {} propriétaire(s)", ue->code(),
                 ue.use_count());
  }

  for (const uin::Etudiant &etudiant : d.etudiants) {
    afficherReleve(etudiant, d.responsable, d.agent);
  }

  std::vector<const uin::Personne *> annuaire{&d.responsable, &d.agent};
  annuaire.reserve(d.etudiants.size() + 2);
  for (const uin::Etudiant &etudiant : d.etudiants) {
    annuaire.push_back(&etudiant);
  }
  afficherAnnuaire(annuaire);
}

} // namespace

int main(int argc, char *argv[]) {
  const Options options =
      traiterOptions(std::span{argv, static_cast<std::size_t>(argc)});
  if (options.suite == Suite::Terminer) {
    return EXIT_SUCCESS;
  }
  if (options.suite == Suite::Erreur) {
    return EXIT_FAILURE;
  }

  try {
    std::println("UIN-Campus {}\n", uin::version());

    const bool fichierExistant =
        options.donnees && std::filesystem::exists(*options.donnees);
    uin::DonneesUIN donnees =
        fichierExistant ? uin::charger(*options.donnees) : saisirDonnees();
    if (fichierExistant) {
      std::println("Données chargées depuis {}", options.donnees->string());
    }

    afficherRapports(donnees);

    if (options.donnees) {
      uin::sauvegarder(donnees, *options.donnees);
      std::println("\nDonnées sauvegardées dans {}", options.donnees->string());
    }
    if (options.exportCsv) {
      uin::exporterNotesCsv(donnees.etudiants, *options.exportCsv);
      std::println("Notes exportées dans {}", options.exportCsv->string());
    }
  } catch (const uin::SaisieInterrompue &e) {
    std::println(stderr, "\n{}", e.what());
    return 2;
  } catch (const uin::ErreurUIN &e) {
    std::println(stderr, "Erreur : {}", e.what());
    return EXIT_FAILURE;
  } catch (const std::exception &e) {
    std::println(stderr, "Erreur inattendue : {}", e.what());
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}