# Journal de bord

Sujet 4 : Inscriptions pédagogiques et prérequis.
Équipe : [Mahamidou Ali Rachida] et [Aboubacar malam mossou fanta].

## Semaine du 7 au 13 décembre
**[mahamidou ali rachida]**
- Réception du sujet (8 déc.) et lecture du cahier des charges.
- Choix de travailler sous Windows avec VS Code et GitHub,parceque mon ubuntu ne marche pas et pour ne pas perdre du temps.
- Installation de Git et de CMake.
- Difficulté : winget échouait avec la connexion lente. Solution : installateurs
  téléchargés directement

## Semaine du 14 au 20 décembre
**[mahamidou ali rachida]**
- Installation de MSYS2 avec GCC 16 (l'ancien GCC 10 ne gérait pas C++23) et
  réglage du PATH.
- Écriture et test de CodeUE, GraphePrerequis (détection de cycle), Maquette
  et Inscription.
- Création du dépôt GitHub, ajout de la binôme comme collaboratrice.
- Rédaction du dossier de conception.
- Difficulté : erreur de liaison avec std::println, résolue avec la
  bibliothèque stdc++exp.

## Semaine du 21 au 28 décembre
**[mahamidou ali rachida]**
- Programme de vérification, puis persistance CSV (catalogue, prérequis,
  contrats) avec tests.
- Menu en mode texte, README, structure CMake, mise à jour du rapport.
- Difficulté : fichiers non enregistrés avant compilation (erreur WinMain).

**[aboubacar malam mossou fanta]**
- Prise en charge du socle UIN-Campus et de l'adaptateur.
## Semaine du 28 décembre

### Travail réalisé
- Nettoyage de l'index Git pour retirer `build/` (`git rm -r --cached build`), ajout de `build/` dans `.gitignore` et suppression du dossier local pour garder un dépôt propre.
- Mise en place de `CMakePresets.json` (preset `debug`, générateur Ninja, sortie isolée dans `build/debug/`).
- Configuration et compilation validées (`cmake --preset debug`, `cmake --build --preset debug` → `[28/28] Linking CXX executable uin_campus_app`).
- Vérification de démarrage de `./build/debug/uin_campus_app` (affichage `UIN-Campus 0.1.0` et invite `Responsable pédagogique`).

### Décisions prises
- Isoler les artefacts de compilation hors de la racine suivie par Git (alignement ET-02 / hygiène dépôt).

### Difficultés / Points de vigilance
- Clarification du périmètre (`uin-campus-inscriptions`) et de la distinction entre fichiers sources et dossiers générés avant de retirer `build/`.
- Exécution interrompue manuellement (`^C`) à la saisie du nom : à retester avec un scénario complet et un cas d'erreur/EOF (EF-C05).

### Prochaines étapes
- Vérifier `CMakeLists.txt` (dépendances / presets), finaliser la CI et compléter les tests/vérifications (ET-03, ET-30/ET-31, ET-36).
-

## Décisions communes
- Classes dans des fichiers d'en-tête, exceptions métier, vérifications avant toute modification (garantie forte).
- Lien avec le socle par un seul fichier, l'adaptateur.
- Répartition : [mahamidou ali rachida] module, CSV, menu, tests et rapport ;
  [aboubacar malam mossou fanta] socle et adaptateur.