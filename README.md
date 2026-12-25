# SHAWARMA +213 — Caisse native Windows Build 32

Préversion de test, Windows x86 (32 bits), C++/Win32, SQLite, hors ligne.

- [Installer Windows 32 bits](Setup-SHAWARMA213-B032.exe)
- [Archive complète du code source B032](SHAWARMA213-B032-Source.zip)
- [Empreintes SHA-256](SHA256SUMS.txt)
- [Résultats des tests](Tests-Linux-B032.txt)

Cette branche conserve les sources historiques B020 et ajoute l'archive complète B032 pour téléchargement. Pour développer B032, **extraire l'archive source**, ne pas compiler l'ancien dossier Source B020. Le code historique reste sur [main](https://github.com/Xiion88/Shawarma-213-Native/tree/main).

## Corrections

- Contrôle du transfert complet de l'image du ticket au pilote.
- Conservation du travail en attente en cas d'échec de démarrage.
- Persistance de la préparation cuisine avant impression ; si l'état est incertain, aucune réimpression automatique. Bouton **Cuisine ?** pour vérifier le ticket et confirmer ou réimprimer explicitement.
- 21/21 suites de tests validées, dont 3 000 ventes, simulation de panne SQLite et redémarrage.
- Build PE32 / installateur NSIS vérifiés. Validation sur Windows 7 SP1/WavePOS et XP-237B réelle restante.
- Le logiciel ne peut pas certifier qu'un ticket physique est sorti exactement une fois sur la seule base des signaux du pilote.

## Installation
1. Fermer la caisse et faire une sauvegarde Admin > Réglages > Sauvegardes.
2. Télécharger l'EXE, vérifier son empreinte SHA-256, installer dans le dossier habituel; l'installateur n'est pas signé.
3. Régler l'imprimante XP-237B puis tester les deux tickets indépendamment avant de travailler en production.
