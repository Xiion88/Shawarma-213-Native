# SHAWARMA +213 — Caisse native Windows B031-r1

Version 1.0, Build 31 révisée avec Codex (25 décembre 2026). **Préversion de test**, Windows x86 (32 bits), C++/Win32, SQLite, hors ligne.

- [Installer Windows 32 bits](Setup-SHAWARMA213-B031-r1.exe)
- [Archive complète du code source B031-r1](SHAWARMA213-B031-r1-Source.zip)
- [Empreintes SHA-256](SHA256SUMS.txt)

Cette branche conserve le dossier historique B020 et ajoute l'archive complète B031-r1 pour téléchargement. Pour développer B031-r1, **extraire l'archive source**, ne pas compiler l'ancien répertoire B020. Le code historique reste sur [main](https://github.com/Xiion88/Shawarma-213-Native/tree/main).

## Révision

- Ticket cuisine compact, longueur calculée suivant les articles, boissons exclues.
- Contrôle du transfert complet de l'image du ticket au pilote.
- Conservation du travail d'impression si le démarrage du travailleur échoue.
- 19 suites de tests métier existantes + 1 test supplémentaire validés sous Linux; compilation Win32 PE32 et installeur NSIS produits.
- Reste à vérifier sur Windows 7 SP1 / WavePOS et Xprinter XP-237B (papier 50,8 mm, configuration ajustable).
- Risque résiduel : doublon cuisine si l'impression aboutit mais la consignation SQLite échoue. Contrôler les tickets avant usage réel.

## Installation

1. Fermer la caisse et sauvegarder les données depuis Admin > Réglages > Sauvegardes.
2. Télécharger l'EXE, vérifier son empreinte, installer dans le dossier habituel. Ne pas désactiver les protections Windows; l'installeur n'est pas signé.
3. Dans Réglages > Périphériques, choisir XP-237B puis tester séparément client et cuisine. Aucun test réel de l'imprimante n'est revendiqué.

Aucune base de données commerciale, mot de passe ou donnée de vente n'est fournie.
