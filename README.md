# Dynamic AutoDeafen
Cible : Windows x64, Geometry Dash 2.2091, Geode 6.1.0. Projet source non compilé.

## Compilation sans installer Visual Studio
Créer un dépôt GitHub vide, y déposer tous les fichiers (y compris `.github/workflows/build.yml`), puis ouvrir Actions > Build Dynamic AutoDeafen > Run workflow si nécessaire. Après un build réussi, télécharger l'artifact DynamicAutoDeafen-Windows, extraire le .geode et le placer dans le dossier `geode/mods` du jeu fermé. Relancer GD.

## Compilation locale
Installer les outils C++ de Visual Studio, CMake et Geode CLI selon https://docs.geode-sdk.org/getting-started/ ; installer le SDK 6.1.0, ouvrir un terminal dans le projet et lancer `geode build`. Le .geode est dans le dossier build si la compilation réussit.

## Configuration
Discord bureau > Paramètres utilisateur > Raccourcis clavier > Activer/désactiver la surdité (Toggle Deafen) > Ctrl+Shift+F10. Dans Geode, activer le mod (désactivé par défaut), régler Normal Deafen (70%) et StartPos Offset (10%). Les modificateurs et F1-F12 sont personnalisables. Désactiver les autres mods AutoDeafen. Commencer avec Discord non deafened ; ne pas changer manuellement son état pendant un run. Le mod simule un raccourci et ne lit pas l'état Discord, il ne peut donc pas garantir la synchronisation si Discord ignore un raccourci, si un mod tiers intervient ou si le jeu plante. Un seuil >100 ne déclenche rien. Le mode platformer est exclu. Practice est désactivé par défaut. Les paramètres sont globaux.

## Validation
La logique de seuil peut être testée avec un compilateur C++ standard (voir tests.cpp). Les hooks Geode, la précision du premier échantillon, StartPos Switcher et Discord doivent être testés dans le jeu. Aucun binaire Geode n'est fourni.
