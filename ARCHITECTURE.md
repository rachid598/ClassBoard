# Architecture de ClassBoard

## 1. Décision : partir d'OpenBoard

| Projet audité | Langage / état | Licence | Décision |
|---|---|---|---|
| [OpenBoard](https://github.com/OpenBoard-org/OpenBoard) | C++17 / Qt 6, très actif (1.7.7 stable, 1.8 en développement), installateurs Windows officiels | GPL-3.0 + exception OpenSSL | **Socle retenu** (branche `master`, v1.7.7) |
| [Open-Sankoré Community Edition](https://github.com/davidguyomarch/Sankore) | C++ / Qt 6, interface QML, relancé en 2026 | GPL-3.0 + exception OpenSSL | Source de **ressources** (polices scolaires). Code non fusionné : base plus ancienne et divergente d'OpenBoard. |
| [ppInk](https://github.com/pubpub-zz/ppInk) | C# / .NET Framework, WinForms, Windows uniquement | MIT | **Inspiration UX** pour l'annotation du bureau (préréglages de stylos, raccourcis). Code non réutilisable dans une application Qt. |

Pourquoi OpenBoard :

- moteur d'écriture éprouvé (pression, lissage, reconnaissance de formes), instruments
  de géométrie, documents `.ubz`, import PDF via Poppler, annotation du bureau Windows ;
- base la plus maintenue, déjà en Qt 6, avec une procédure de compilation Windows
  connue (dépôt `OpenBoard-ThirdParty`) ;
- compatibilité directe avec les documents existants des enseignants (OpenBoard et
  Open-Sankoré utilisent le même format `.ubz`).

Le dépôt ClassBoard **conserve tout l'historique** d'OpenBoard. Le remote `upstream`
pointe vers OpenBoard pour intégrer ses évolutions (`git fetch upstream && git merge upstream/master`).

### Rust ?

Écarté : il faudrait réécrire tout le moteur (écriture, PDF, annotation du bureau,
instruments, format de fichier). Contraire à l'objectif « ne pas repartir de zéro ».

## 2. Principe : un module ClassBoard autour du moteur, des retouches minimales dedans

```
ClassBoard/
├── src/                      Moteur OpenBoard (modifications minimales, commentées « ClassBoard : »)
│   └── classboard/           ★ Module ClassBoard (nouveau code)
│       ├── ClassBoardProfile        profil enseignant (INI, QtCore seul, testé)
│       ├── ClassBoardDisciplines    catalogue des 15 disciplines et de leurs favoris
│       ├── ClassBoardTheme          thème clair/sombre, couleurs, feuille de style
│       ├── ClassBoardIcons          jeu d'icônes SVG appliqué aux actions à l'exécution
│       ├── ClassBoardSetupDialog    accueil et sélection des disciplines
│       ├── ClassBoardWorkspace      navigation, menus et actions des différents modes
│       ├── ClassBoardBoardChrome    barres du tableau, pages, zoom, titre et outils
│       ├── ClassBoardToolsDrawer    formes, outils recherchables et favoris
│       ├── ClassBoardBackgroundPopover  fonds de page et aperçus
│       ├── ClassBoardCourses        galerie et lien avec la gestion des pages
│       ├── ClassBoardSettings       réglages du profil et contrôles natifs
│       └── ClassBoardSession        reprise, impression et raccourcis
├── resources/
│   ├── classboard/           ★ logo, icônes SVG, Manrope, licences et classboard.qrc
│   ├── etc/ClassBoard.css    ★ thème clair (ClassBoard-dark.css : thème sombre)
│   ├── etc/ClassBoard.config réglages par défaut (anciennement OpenBoard.config)
│   ├── customizations/fonts  polices (dont Marelle, Écolier)
│   └── library/applications  widgets web, dont les cinq outils de classe hors ligne
├── tests/                    ★ tests Qt Test + contrôle des widgets (CTest)
├── scripts/windows/          ★ build.ps1, deploy.ps1, smoke-test.ps1, package.ps1
├── packaging/windows/        ★ ClassBoard.iss (Inno Setup), ClassBoard.wxs (WiX 5)
├── tools/icons/              ★ générateur d'icônes (source unique des tracés)
└── .github/workflows/        ★ build.yml : Linux + Windows + Release sur tag
```

### Points d'accroche dans le moteur OpenBoard

Les modifications de l’amont portent un commentaire `// ClassBoard :`.

| Fichier | Intégration |
|---|---|
| `core/UBApplication.cpp` | Initialise l’accueil, le thème et le profil, puis installe la navigation et la reprise une fois les contrôleurs disponibles. |
| `core/UBSettings.cpp` | Gère le mode portable et le choix du dossier des cours. |
| `core/UBPreferencesController.cpp` | Réutilise les objets de la fenêtre Qt Designer et leurs connexions dans les onze rubriques de `ClassBoardSettings`. |
| `board/UBBoardPaletteManager.*` | Crée et positionne les commandes sans modifier la scène projetée. |
| `board/UBBoardController.cpp` | Signale la sauvegarde et actualise l’intervalle d’enregistrement. |
| `document/UBDocumentController.cpp` | Conserve le modèle des dossiers, les contrôles d’import et la gestion détaillée des pages. |
| `desktop/UBDesktopPalette.*`, `desktop/UBDesktopAnnotationController.*` | Gèrent la palette du bureau, le bandeau d’annotation et le retour à la souris. |
| `tools/UBGraphicsCache.*`, `gui/UBCachePropertiesWidget.cpp` | Partagent le projecteur de la page avec les commandes du tableau. La scène possède le masque et le libère une seule fois. |
| `web/UBWebController.cpp` | Intègre les commandes Web à la navigation partagée. |
| `core/UBPersistenceManager.cpp` | Renouvelle les identifiants de pages sur la copie lors d’une duplication. |
| `domain/UBGraphicsScene.cpp`, `adaptors/UBSvgSubsetAdaptor.cpp` | Dessinent, lisent et enregistrent les nouveaux fonds. |

### Navigation et documents

`ClassBoardWorkspace` et `ClassBoardBoardChrome` appellent les `QAction` existantes
pour conserver les raccourcis et les règles d’activation. La barre du moteur reste
instanciée. L’ordre visuel choisi par l’enseignant ne modifie pas les groupes d’actions.

`ClassBoardCourses` associe les vignettes à des `QPersistentModelIndex` du modèle
documentaire et charge uniquement les images visibles. Les filtres, les dossiers et
la recherche travaillent sur les métadonnées. L’ouverture, le classement, les favoris,
l’export et la suppression passent par le modèle et les contrôleurs du moteur.

Le signal `autosaved()` mémorise le dossier et l’index de page dans le profil.
Une fermeture normale efface ce repère. Après une interruption, la reprise vérifie
que le cours existe encore dans les documents, puis propose une copie. La récupération
est limitée au contenu déjà enregistré.

### Compatibilité des fonds

Les pages restent des SVG dans le conteneur UBZ. Les fonds historiques gardent
leur représentation. Les nouveaux fonds portent un attribut facultatif
`data-classboard-paper` (`dots`, `lines`, `seyes` ou `staves`). Un lecteur qui
ignore cet attribut voit un fond uni pour le pointillé ou les portées et un
lignage standard pour les deux fonds d’écriture. Réenregistrer avec un ancien
lecteur peut donc supprimer le détail du fond.

## 3. Données et vie privée

| Donnée | Emplacement (Windows) | Remarque |
|---|---|---|
| Profil ClassBoard (disciplines, thème, favoris) | `%APPDATA%\ClassBoard\ClassBoardProfile.ini` | Profil **itinérant** : suit l'enseignant sur un réseau Kwartz |
| Réglages du moteur | `%LOCALAPPDATA%\ClassBoard\ClassBoardUser.config` | Hérité d'OpenBoard |
| Documents | `%LOCALAPPDATA%\ClassBoard\document\` | Export/enregistrement possible vers un lecteur réseau |
| Mode portable | `<dossier de ClassBoard>\settings\` | Activé par `portable.txt` |

Aucune donnée n'est transmise. Les seules connexions réseau possibles sont celles que
l'enseignant déclenche (mode Web, widgets en ligne de la bibliothèque OpenBoard).

## 4. Extensibilité : ajouter un outil pédagogique

1. **Outil web (recommandé)** : créer `resources/library/applications/MonOutil.wgt/`
   (`config.xml`, `index.html`, `icon.png`). HTML/JS autonome, sans ressource réseau.
   Les préférences se sauvent dans le document via `window.sankore.setPreference`.
2. **Le proposer à une discipline** : ajouter `widget:MonOutil` à la liste de la
   discipline dans `ClassBoardDisciplines.cpp` et, si besoin, une icône dans
   `tools/icons/generate_icons.py` + `ClassBoardIcons::iconNameForFavorite`.
3. **Outil natif C++** : s'inspirer des instruments de `src/tools/` (règle, compas…)
   enregistrés dans `UBToolsManager` (URI `openboardtool://…`).

Les modules sont indépendants du moteur : un widget web ne demande aucune recompilation.

## 5. Compilation et livraison

- **Windows** : Qt 6.8.3 (MSVC 2022 x64) installé par `install-qt-action`, bibliothèques
  précompilées d'`OpenBoard-ThirdParty` (Poppler, OpenSSL, zlib, QuaZip), compilation
  `qmake` + `jom`, déploiement `windeployqt`, runtime VC++ copié localement (aucun
  prérequis à installer), empaquetage Inno Setup et WiX 5.
- **Linux** : CMake + Ninja, utilisé par la CI pour un contrôle rapide et les tests.
- Le fichier projet `OpenBoard.pro` garde son nom d'origine pour simplifier les fusions
  avec OpenBoard ; la cible produite s'appelle `ClassBoard.exe`.
