# SilexCAD v0.8.1 — Sélection et première compilation sur un autre PC

Date : 6 décembre 2026. Base : version publiée v0.8.0, commit `deeae986e62d`.

## 1. Comportement de sélection

La v0.8.0 introduisait une sélection « corps d'abord » : le premier clic sélectionnait la pièce entière,
puis un autre clic sur cette pièce descendait à une face ou une arête. Cette alternance rendait le niveau
de sélection difficile à prévoir, notamment pour sélectionner seulement le couvercle d'un boîtier.

La v0.8.1 conserve l'option du menu **?**, avec des gestes explicites :

| Geste, option activée | Action |
| --- | --- |
| Clic gauche | Sélectionner uniquement la pièce cliquée |
| Ctrl+clic ou Maj+clic | Ajouter ou retirer cette pièce de la sélection |
| Double-clic | Sélectionner la face cliquée, y compris près d'une arête |
| Ctrl+A dans la vue 3D, hors édition | Sélectionner toutes les pièces visibles |
| Clic dans le vide ou Échap | Vider la sélection |
| Glisser dans le vide | Conserver la sélection par cadre |
| Deux clics simples espacés | Rester au niveau de la pièce entière |

Option décochée : fonctionnement historique conservé, clic face/arête et double-clic pièce. Le réglage
`ui/bodyFirst` déjà enregistré est conservé après mise à jour : s'il était décoché, il faut le recocher
pour essayer les nouveaux gestes. Le libellé et l'aide intégrée sont actualisés en français et en anglais.
Le double-clic sur un profil pour extruder et sur une étape de l'historique pour l'éditer est conservé.
La sélection pendant les sessions d'édition garde ses filtres et raccourcis propres.

L'option ne doit jamais sélectionner automatiquement toutes les pièces par un simple clic. Dans le projet
`Presence_biseau_V6.silex`, la coque est `Body1_1` et le couvercle est `Body1_2`. Un clic sur le couvercle
en mode pièce permet de le sélectionner seul avant `Suppr` ; `Ctrl+Z` annule la suppression.

## 2. Implémentation et vérifications

- `Workspace.cpp` : promotion constante vers la pièce au clic simple, face au double-clic en mode pièce,
  sélection des seuls corps visibles par Ctrl+A.
- `Selection.h` : politique de choix et mise à jour de la sélection partagées avec les tests ; un corps et
  ses faces/arêtes ne restent pas simultanément sélectionnés lors d'un changement de niveau.
- `MainWindow.cpp` et `resources/i18n/fr.json` : option, aide et messages mis à jour.
- `CMakeLists.txt` et `vcpkg.json` : version 0.8.1 ; dépendances et triplet inchangés.
- `tests/test_selection.cpp` : six tests sur les séquences de clic, le mode historique et la désélection.

Validation de la version : **137 tests sur 137 réussis**, dont six tests `SelectionClicks`, les tests IPC et
`RelocationTest` (exécution depuis une copie autonome). Durée de la suite complète observée : 191,19 s.
Le contrôle des traductions a trouvé 860 chaînes et aucune traduction française manquante.
Le diagnostic du paquet autonome donne **15 OK, 0 WARN, 0 FAIL**, exécuté hors du bac à sable de l'agent.

Vérifications réelles dans l'interface, sur une **copie** du boîtier : clic = `Body1_2` seul, second clic
simple = toujours `Body1_2`, double-clic = face, Ctrl+A = les deux corps, clic dans le vide = aucune sélection.
Ctrl+clic et le mode historique sont couverts par les tests de logique ; ils n'ont pas fait l'objet d'une
vérification complète à la souris. Aucun effacement ni enregistrement du projet original n'a été effectué.

## 3. Première compilation sur un autre PC

Cette version constitue la **première compilation du projet sur un autre PC que le poste de compilation
initial**. On a réutilisé l'archive `SilexCAD_Build_v08`, contenant les sources, les dépendances compilées,
l'outil vcpkg et son cache binaire. Les Build Tools ont été installés sur ce nouveau PC, sans l'éditeur
Visual Studio complet.

| Outil | Version validée |
| --- | --- |
| Visual Studio Build Tools 2022 | 17.14.45, installation 17.14.37906.3 |
| Compilateur MSVC x64, v143 | 19.44.35230 |
| Dossier du toolset MSVC | 14.44.35207 |
| CMake | 3.31.6-msvc6 |
| Ninja | 1.12.1 |
| SDK Windows | 10.0.26100.0 |
| Python utilisé par les scripts du projet | 3.12.0 |
| Qt réutilisé | 6.11.3 |
| OpenCascade réutilisé | 8.0.1 |

Composants demandés à l'installateur : `Microsoft.VisualStudio.Component.VC.Tools.x86.x64`,
`Microsoft.VisualStudio.Component.VC.CMake.Project` et `Microsoft.VisualStudio.Component.Windows11SDK.26100`,
avec leurs dépendances nécessaires. Les composants optionnels MFC, ATL, C++/CLI et les compilateurs ARM
n'ont pas été demandés. Aucun redémarrage n'a été requis.

```powershell
cd C:\Temp\SilexCAD_Build_v08\SilexCAD_Build\Silex
.\tools\build.ps1 -Offline -Test
```

**Qt, OpenCascade et les autres dépendances n'ont pas été recompilés.** Le premier passage a reconstruit les
sources de Silex car le dossier `build` n'était pas inclus dans la sauvegarde. Les compilations suivantes
sont incrémentales. `-Offline` a maintenu `VCPKG_MANIFEST_INSTALL=OFF` ; les bibliothèques existantes dans
`vcpkg_installed` ont été réutilisées. Il ne faut pas déduire une durée universelle de cette expérience :
CPU, stockage, antivirus et nombre de tâches parallèles changent la durée.

## 4. Documentation et distribution

Le README, le guide technique, le générateur du manuel et le manuel Word sont actualisés pour la v0.8.1.
Les instructions de sélection, de combinaison, de propriétés, de suppression et le récapitulatif des
raccourcis ont été revus. Le guide de compilation distingue une restauration avec dépendances compilées
d'un checkout neuf qui aurait besoin de les construire. Les anciens rapports v0.8 restent des documents
historiques ; ce rapport décrit leur évolution en v0.8.1.

Le paquet Windows autonome contient `silex.exe`, les DLL requises, les plugins Qt, les ressources, les
textes légaux, le pont MCP et le runtime C++ redistribuable. Les exécutables de test, les DLL GoogleTest et
`testdata` sont exclus. Livrables : `Silex-0.8.1-windows-x64.zip`, sources et notes de release.
Les archives de distribution ne contiennent pas l'environnement complet de compilation.

## 5. Dossier à sauvegarder sur SSD

**Zipper le dossier entier `C:\Temp\SilexCAD_Build_v08\SilexCAD_Build`, pas uniquement son sous-dossier
`Silex`, ni le dossier de release.** Il contient les trois éléments qui évitent les heures de reconstruction :

1. `Silex/vcpkg_installed` : bibliothèques, en-têtes et métadonnées des dépendances déjà compilées ;
2. `vcpkg` : exécutable, scripts de toolchain et ports ;
3. `vcpkg-archives` : cache binaire de secours recommandé.

Conserver aussi les sources, `.git`, les tests, les ressources, les scripts, les rapports et les fichiers
de configuration. `Silex/build` est facultatif : son omission impose de recompiler Silex, sans recompiler
les dépendances. Les Build Tools et le SDK restent à installer sur chaque PC ; ils ne sont pas dans l'archive.

Après extraction **à un autre chemin**, renommer l'ancien `Silex/build` s'il a été archivé : le cache CMake
contient des chemins absolus. Vérifier ou corriger `VCPKG_ROOT`, puis lancer `build.ps1 -Offline -Test`.
Garder le triplet `x64-windows-release` et une chaîne compatible. Le cache binaire de secours ne garantit
pas une réutilisation si l'ABI, les dépendances ou la chaîne changent.

Avant de supprimer la copie HDD, vérifier le ZIP, son empreinte SHA-256 après copie sur SSD et, idéalement,
faire une extraction et une compilation `-Offline -Test` sur le SSD. Voir la procédure détaillée dans
`docs/DEVELOPPEMENT.md`, section « Sauvegarde SSD et recompilation sans reconstruire les dépendances ».
