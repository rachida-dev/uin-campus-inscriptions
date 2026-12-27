# UIN-Campus - Module Inscriptions et prérequis

Module C++23 de gestion des inscriptions pédagogiques : maquette de formation,
prérequis entre UE (sans cycle), contrat pédagogique et vérification des crédits.
Les données sont sauvegardées en fichiers CSV.

## Équipe
- [Aboubacar malam mossou fanta] - [le socle , l'adaptateur]
- [Mahamidou ali rachida] - [les classes du module, la persistance CSV, le menu et les fichiers de donnees, les tests et le programme de verification, le README.md, le dossier de conception]

## Prérequis
- GCC 14 ou plus (MSYS2 UCRT64 sous Windows), CMake 3.20 ou plus, Ninja

## Construction et tests
    cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++
    cmake --build build
    ctest --test-dir build --output-on-failure

## Utilisation
    .\build\modules\inscriptions\uin-inscriptions.exe modules\inscriptions\donnees

Menu : afficher le catalogue et les prérequis, ajouter un prérequis, inscrire un
étudiant, afficher et valider un contrat, sauvegarder. Option : --aide.
Codes de retour : 0 succès, 1 erreur de fichier, 2 saisie interrompue.

## Jeux de données
Dossier modules/inscriptions/donnees/ :
- catalogue.csv : code;intitule;credits;obligatoire (1 = obligatoire, 0 = optionnelle)
- prerequis.csv : ue;prerequis
- contrats.csv : matricule;ue

## Programme de vérification
    .\build\modules\inscriptions\verification.exe

Il affiche chaque vérification (cas normaux et cas d'erreur) puis le bilan.

## État du projet
Réalisé : maquette, prérequis sans cycle, inscription avec vérification des
prérequis et des crédits, contrat pédagogique, sauvegarde et chargement CSV, menu.
À faire : lien avec le socle UIN-Campus, fonctionnalités avancées.
Limite : les UE validées d'un étudiant sont saisies dans le menu, pas encore lues
depuis le socle.