# Feuille de route

Priorité : une version **stable et installable** avant d'ajouter des fonctionnalités.

## ✅ 0.1 — Socle

- Socle OpenBoard 1.7.7, renommé ClassBoard, interface française par défaut
- Assistant de disciplines, profil enseignant, barre de favoris
- Thème Fluent clair/sombre, nouvelles icônes, gros boutons
- Minuteur, Tirage au sort, fonds Seyès, polices Marelle/Écolier
- Installateurs exe / msi / zip, CI GitHub Actions, tests

## 0.2 — Validation en classe

- [ ] Tests sur TBI et vidéoprojecteurs interactifs **Epson réels** (stylet, tactile, multi-écran)
- [ ] Vérification du déploiement MSI silencieux sur un réseau **Kwartz**
- [x] Choix du dossier dans **Paramètres › Cours et sauvegarde**. Le réseau reste à tester sur site.
- [ ] Barre de favoris en mode bureau (annotation sur Windows)
- [x] Bandeau orange et retour à la souris avec Échap en mode Bureau
- [x] Reprise du dernier enregistrement automatique sur une copie
- [ ] Vérifier la licence des polices *Écriture A/B* et *GETypoLibre* héritées d'OpenBoard
      (retirées par Open-Sankoré CE pour raison de licence)

## 0.3 — Interface en test

- [x] Navigation commune, outils personnalisables et paramètres en onze rubriques
- [x] Galerie, outils de recherche, dossiers, favoris et organisation détaillée des cours
- [x] Fonds pointillés, lignage et portées, export UBZ et impression depuis le tableau
- [ ] Valider l’ergonomie sur les postes et les tableaux de l’établissement

## Modules disciplinaires envisagés

| Discipline | Modules prévus |
|---|---|
| Mathématiques | Fractions visuelles, éditeur LaTeX hors ligne, repère paramétrable |
| Français | Étiquettes grammaticales, tableau de conjugaison |
| Histoire-géographie | Frise chronologique, cartes muettes (fonds libres de droits) |
| Sciences | Tableau périodique, circuits électriques, verrerie |
| SVT | Schémas à légender |
| Langues | Flashcards, lecture audio |
| Technologie | Organigrammes, symboles normalisés |
| Arts plastiques | Palettes, calques |
| Musique | Portées, notes, métronome |
| EPS | Terrains, tactiques, constitution d'équipes |
| ULIS / SEGPA | Pictogrammes, mode accessibilité renforcée (police et contrastes) |
| Transversal | Cartes mentales |

## 0.4 et au-delà

- [ ] Signature de code des exécutables (si un certificat est disponible)
- [ ] Traductions de l'interface ClassBoard (anglais, langues de l'établissement)
- [ ] Reconnaissance d'écriture manuscrite (Windows Ink), à étudier
- [ ] Intégration des évolutions d'OpenBoard 1.8 (fusion `upstream/dev`)

## À étudier, sans promesse

- **Import des fichiers Interwrite Workspace (`.gwb`)** : format propriétaire non documenté.
  Faisabilité à démontrer sur de vrais fichiers fournis par des enseignants avant toute annonce.
- Réutilisation d'autres ressources d'Open-Sankoré Community Edition (icônes Phosphor, QML),
  licence par licence.
