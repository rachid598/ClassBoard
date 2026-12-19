# HANDOVER — reprendre le développement de ClassBoard

Document de passation destiné à un développeur ou une IA qui reprend le projet.
**À tenir à jour à chaque étape importante.** Mis à jour le 19 décembre 2026.

## 1. Le projet en une minute

- **Objectif** : remplacer Interwrite Workspace dans un collège (TBI/vidéoprojecteurs
  interactifs Epson, Windows 10/11, réseau Kwartz), pour toutes les disciplines.
- **Base** : fork d'OpenBoard 1.7.7 (branche `master` amont, historique conservé,
  remote `upstream` = https://github.com/OpenBoard-org/OpenBoard).
- Le [dépôt public](https://github.com/rachid598/ClassBoard) conserve la branche
  par défaut `claude/gifted-turing-1gc7gi`. La refonte 0.3 est en essai sur
  `codex/classboard-0.3-interface`. Aucun tag de publication pour cet essai.
- **Langage** : C++17 / Qt 6 (6.8.3 sous Windows, 6.4 sous Ubuntu 24.04). Pas de Rust (voir ARCHITECTURE.md).
- **Contraintes** : hors connexion, sans compte, sans télémétrie, RGPD, sans droits
  administrateur, GPL-3.0, interface française par défaut.

## 2. Version 0.3 en test

| Fonction | Point d’entrée |
|---|---|
| Choix des 15 matières et profil enseignant | `ClassBoardSetupDialog`, `ClassBoardDisciplines`, `ClassBoardProfile` |
| Couleurs, contrastes et typographie embarquée | `ClassBoardTheme`, `ClassBoardIcons`, `resources/classboard/ui/` |
| Commandes communes, barre latérale, titre et miniatures | `ClassBoardWorkspace`, `ClassBoardBoardChrome` |
| Fonds, modèles de page, formes et favoris | `ClassBoardBackgroundPopover`, `ClassBoardToolsDrawer` |
| Onze rubriques de réglages | `ClassBoardSettings`, `UBPreferencesController` |
| Galerie, dossiers, recherche, récents, favoris et organisation détaillée | `ClassBoardCourses`, `UBDocumentController` |
| Impression, raccourcis et copie de reprise | `ClassBoardSession` |
| Palette Bureau et retour à la souris | `UBDesktopPalette`, `UBDesktopAnnotationController` |
| Navigateur et captures | `UBWebController` |
| Minuteur, Tirage au sort, Vocabulaire, Étiquettes, Lecteur audio | `resources/library/applications/*.wgt` |
| Version portable, dossier des cours et profil | `UBSettings`, `ClassBoardProfile` |

Essais effectués sous Ubuntu 24.04 ARM64 avec Qt 6.4 et Xvfb sur des profils
temporaires. Les captures de `docs/images/` illustrent des cours fictifs en 1440 × 900.
Le démarrage, le tableau, le menu, la barre d’outils et les dossiers ont également
été vérifiés en 1280 × 720.

- CTest couvre le profil, l’ordre des outils, le mode portable et les ressources des widgets.
- Essais en application avec pointeur simulé, changement de page, fonds, galerie,
  favoris, thèmes, réglages, navigation Web et retour du bureau avec Échap.
- Capture Web vers une nouvelle page. Sous X11, annotation d’un exercice externe,
  clic sur le bouton entouré après Échap, annulations successives, effacement et
  fermeture normale vérifiée sous GDB. Les zones de clic suivent le tracé.
- Projecteur rond et carré, mode par pression ou fixe, fermeture au bouton et
  par Échap, changement de page, réouverture et fermeture normale sous GDB.
- Import en renommant la copie en cas de conflit, mise à la corbeille et retour par
  glisser-déposer. Les deux SVG du document d’origine restent identiques.
- Export PDF et aller-retour UBZ sur deux pages avec tracés et minuteur. Essai du
  mode portable Linux dans un répertoire temporaire, import et lancement du minuteur.
- Compatibilité testée avec la version 0.2.2 recompilée à partir de `303f322`.
  Après import et réexport en 0.3, les SVG des deux pages du cours témoin ne
  diffèrent que par leur identifiant. Les deux miniatures sont identiques.
  Les métadonnées reflètent le nouveau document, son dossier et la date d’import.
  En sens inverse, la 0.2.2 lit le dessin et le minuteur, avec un fond uni à la
  place des pointillés.
- Interruption provoquée après enregistrement automatique puis ouverture d’une copie
  sur la deuxième page. Les empreintes des deux SVG sources sont restées identiques.
  Les changements postérieurs à l’enregistrement restent hors de portée de la reprise.

## 3. Ce qui n'a PAS été vérifié

- Matériel Epson, toucher et pression du stylet, projection sur plusieurs écrans.
- Impression sur papier, campagne complète des formats, macOS et Wayland.
- Le test de démarrage Windows de la CI ne simule pas un cours en classe.
- Déploiement MSI et sauvegarde sur un partage réseau **Kwartz** réel.
- Import des fichiers **Workspace `.gwb`** : non étudié en pratique (aucun fichier d'exemple).

## 4. État de la CI et des Releases

Workflow `Build` (`.github/workflows/build.yml`) : https://github.com/rachid598/ClassBoard/actions
Releases téléchargeables : https://github.com/rachid598/ClassBoard/releases

- **Release `v0.2.0`** (26/11/2026) : publiée et vérifiée verte (Linux ✓, Windows x64 ✓,
  GitHub Release ✓) avec les 4 paquets : `ClassBoard-Setup-x64.msi`, `ClassBoard-Setup-x64.exe`,
  `ClassBoard-Portable-x64.zip`, `SHA256SUMS.txt`.
- **Release `v0.2.1`** (27/11/2026) : publiée et vérifiée verte (Linux ✓, Windows x64 ✓,
  GitHub Release ✓).
- **Release `v0.2.2`** (27/11/2026) : suppression de l'ancien tiroir gris `UBRightPalette`
  en mode Bureau et modernisation des sous-palettes couleurs/épaisseurs du mode Bureau.
- **Publication de Release** : pousser un tag `vX.Y.Z` (`git tag vX.Y.Z && git push origin vX.Y.Z`)
  déclenche automatiquement le job `release` (`softprops/action-gh-release@v2`) qui joint les
  4 fichiers Windows x64 à la GitHub Release.
- Pour la 0.3, consulter les [compilations du code de la branche de test](https://github.com/rachid598/ClassBoard/actions/runs/50516625748).
  Les artefacts de test sont conservés 30 jours.
- Les exécutions s’enchaînent sans annulation (`cancel-in-progress: false`).
- Les modifications de `*.md` et `docs/**` seules ne déclenchent pas la CI.

Corrections déjà faites :
1. `tools: tools_jom` d'install-qt-action ne fonctionne plus (aqt ne trouve pas l'outil) →
   `jom` installé par Chocolatey.
2. Le test `classboard_widgets` échouait tant que les widgets n'étaient pas poussés (normal).

## 5. Pièges connus

- La barre d'outils d'OpenBoard (`boardToolBar`) est **masquée mais toujours créée** :
  les groupes de couleurs, le menu ClassBoard et les raccourcis en dépendent. Ne pas la supprimer.
- Les outils « Zoom + / Zoom − » sont masqués (`setVisible(false)`) mais restent dans le
  groupe de la barre des outils : l'ordre des actions y correspond à l'énumération
  `UBStylusTool`, ne pas les retirer de la liste.
- Profils INI de test : la section générale s'écrit `[%General]` (convention QSettings),
  pas `[General]`.

- `UBApplication::eventFilter` suppose que `mainWindow`/`boardController` existent :
  une garde a été ajoutée car l'assistant s'affiche avant leur création (sinon plantage).
- Même piège pour `UBApplication::toolBarDisplayTextChanged` : le profil applique le
  réglage « libellés » avant la création de la fenêtre ; garde ajoutée (plantage au
  démarrage si l'enseignant désactivait les libellés). **Tout slot relié à un `UBSetting`
  modifié avant `mainWindow` doit tolérer `mainWindow == nullptr`.**
- Ubuntu : la compilation exige `libpoppler-private-dev` (en-têtes Splash).
- Les traductions françaises (`resources/i18n/OpenBoard_fr.ts`) ont été adaptées
  (« ClassBoard ») ; les nouvelles chaînes ClassBoard sont écrites directement en
  français dans `tr()` et répertoriées dans `resources/i18n/ClassBoard_fr.ts`.
- `OpenBoard.pro` et les fichiers `OpenBoard_*.ts` gardent leur nom pour faciliter les
  fusions amont ; la cible produite est `ClassBoard.exe` (`TARGET` dans `.pro`), et
  `classboard` sous Linux (`OUTPUT_NAME` CMake ; projet CMake toujours nommé `openboard`).
- Les polices *Écriture A/B* et *GETypoLibre* héritées d'OpenBoard ont une licence à vérifier.
- Le profil est dans `%APPDATA%` (itinérant), les documents dans `%LOCALAPPDATA%` (hérité).

## 6. Prochaines étapes conseillées (par priorité)

1. Tester la version portable de la branche sur un poste Epson avec des copies de cours.
   Contrôler le stylet, le toucher, la projection, les raccourcis et le réseau Kwartz.
2. Envisager de renommer la branche de travail en `main` (branche par défaut).
3. Fichier `resources/i18n/ClassBoard_en.ts` pour l'anglais (si besoin d'interface bilingue).
4. Modules disciplinaires web complémentaires (voir `ROADMAP.md`).

## 7. Commandes utiles

```bash
# Compiler et tester sous Linux
cmake -S . -B build -G Ninja -DQT_VERSION=6 -DCLASSBOARD_BUILD_TESTS=ON -DCMAKE_INSTALL_PREFIX=/opt
cmake --build build && ctest --test-dir build --output-on-failure

# Lancer sans écran et capturer
Xvfb :99 & export DISPLAY=:99
HOME=/tmp/cbhome QTWEBENGINE_CHROMIUM_FLAGS=--no-sandbox classboard &
import -window root capture.png

# Régénérer les icônes
python3 tools/icons/generate_icons.py

# Intégrer OpenBoard amont
git fetch upstream && git merge upstream/master
```
