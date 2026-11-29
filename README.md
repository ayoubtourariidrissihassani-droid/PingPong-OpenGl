# PingPong à la royale

Scène 3D interactive en OpenGL 3.3 core et C++17 : une table de ping-pong dans une
salle de jeux rétro et nocturne. Le joueur affronte l'ordinateur pendant que la caméra
orbite autour de la table.

Projet de l'ENSAD Casablanca, filière Game Design & Animation (S5),
matière Interactive Computer Graphics (OpenGL).

**Binôme :** TOURARI IDRISSI HASSANI Ayoub, MIMOUNI Nabil

## Compilation

Prérequis : Visual Studio 2022 avec « Développement Desktop en C++ » et
« Outils CMake C++ pour Windows ».

1. Ouvrir le dossier du projet (Fichier > Ouvrir > Dossier).
2. Attendre la fin de la génération CMake.
3. Choisir la configuration `x64-Debug` (ou `x64-Release`) et l'élément de démarrage `app.exe`.
4. Lancer avec F5.

En ligne de commande :

    cmake -S . -B build
    cmake --build build --config Release

## Lancement

Le programme cherche les dossiers `shaders/` et `assets/` dans son dossier de travail
(les textures et les modèles sont aussi cherchés dans les dossiers parents).
Si la console affiche « Cannot open shader file » ou « texture not found », lancer
le programme depuis le dossier qui contient ces deux dossiers.

## Commandes

La touche **H** affiche cette liste dans la console.

| Touche | Action |
|---|---|
| Espace | Servir la balle |
| W / A / S / D | Déplacer la raquette du joueur |
| Flèches | Tourner la caméra autour de la table |
| Souris | Tourner la caméra |
| Molette ou Q / E | Zoom avant / arrière |
| L | Allumer / éteindre la lampe |
| G | Arrêter / relancer le balancement de la lampe |
| F | Activer / couper le brouillard |
| R / T | Moins / plus de brouillard |
| O | Afficher / cacher les panneaux transparents |
| V | Carte spéculaire : normale, ignorée, affichée en noir et blanc |
| H | Afficher la liste des commandes |
| Échap | Quitter |

Les touches sont repérées par leur position sur un clavier QWERTY. Sur un clavier
AZERTY, W correspond à la touche Z et A à la touche Q.

## Règles du jeu

Espace sert la balle vers l'ordinateur, qui la renvoie toujours. Il faut la renvoyer
avec la raquette rouge. Si elle est ratée, elle tombe de la table, puis revient au centre.
Chaque renvoi accélère la balle.

## Fonctionnalités techniques

- Modèle de Phong avec trois sources : spot de la lampe (animé), néon violet le long
  des murs, néon cyan qui court autour de la table.
- Graphe de scène à trois niveaux (la lampe : support, tête, ampoule).
- Textures avec mipmaps, carte diffuse et carte spéculaire sur le sol.
- Brouillard exponentiel réglable.
- Trois panneaux transparents, triés par distance.

## Organisation du projet

| Élément | Rôle |
|---|---|
| `src/main.cpp` | Boucle de rendu, scène, jeu, entrées |
| `src/TransformNode.h` | Noeud du graphe de scène (matrice locale et matrice monde) |
| `src/AssimpLoader.h` | Import des modèles OBJ avec Assimp |
| `shaders/base.vert`, `shaders/base.frag` | Shaders : Phong, 3 sources de lumière, textures, brouillard, transparence |
| `assets/` | Modèles, textures |

## Crédits et licences

| Ressource | Usage | Source | Licence |
|---|---|---|---|
| GLFW | Fenêtre et entrées | glfw.org | zlib/libpng |
| GLAD | Chargement d'OpenGL | glad.dav1d.de | MIT |
| GLM | Mathématiques | glm.g-truc.net | MIT |
| stb_image | Lecture des images | github.com/nothings/stb | Domaine public / MIT |
| Assimp | Import des modèles | assimp.org | BSD 3 clauses |
| Modèles de la table et des raquettes | Objets de la scène | TOURARI IDRISSI HASSANI Ayoub |
| Textures du sol (`floor.png`, `floor_spec.png`) | Sol | MIMOUNI Nabil |
| Textures des murs (`wall_*.png`) | Murs | À COMPLÉTER | MIMOUNI Nabil |