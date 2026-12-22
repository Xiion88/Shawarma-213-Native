# Contrôle de publication B020 — 22 décembre 2026

## Contrôles frais de l'archive et des sources
- Setup d'origine : 2 296 167 octets, SHA-256 `2fd6ec2509d596bd39a145f108a085debf6590cfad784fae741f8aa06831ecbd`. Le binaire publié correspond octet pour octet au programme d'installation original, y compris la copie contenue dans l'archive historique.
- Archive historique : contrôle ZIP complet sans erreur. Non publiée (historique de travail du propriétaire).
- Contrôle statique : Setup NSIS et exécutables PE32 x86 ; aucune signature numérique revendiquée.
- La distribution source conserve les fichiers C++17 d'origine, SQLite, les photos et ressources graphiques d'origine, le script NSIS, des tests et des guides. Aucune donnée d'exploitation, base SQLite peuplée, export, compte ou secret réel n'est inclus. Les identifiants et mots de passe présents dans les fichiers de test sont fictifs.

## Réexécution locale de six tests du code source B020
| Test | Résultat |
|---|---|
| test-production.cpp | OK — base de production neuve, 21 produits / 11 300 DA, panier 1 550 DA sans vente, refus de base d'essai |
| test-admin-password.cpp | OK — nom vendeur protégé et persistant ; ancien mot de passe refusé après changement |
| test-local.cpp | OK — vendeur direct, accès Admin contrôlé, ticket et restauration conservés |
| test-stock.cpp | OK — achats, unités, doublon, crédit, stock et paiement idempotent |
| test-finance.cpp | OK — FIFO, dépenses, règlements, clôture, bilans |
| test-complete.cpp | OK — prix historiques, packs, recettes, déduction unique, sauvegarde et restauration |

Ces six tests ont été compilés avec g++ C++17 et SQLite/OpenSSL système Linux. Ils n'ont pas utilisé la base réelle du magasin. Aucun défaut de ces scénarios n'a été constaté. Cela ne garantit pas que le logiciel est exempt de défauts.

## Limites
Pas de nouveau test du programme d'installation, de l'interface Windows 7/10, des pilotes, de l'impression réelle B020 ni de l'ouverture du tiroir sur le matériel physique. Impression réelle antérieure B016 rapportée dans les notes de test d'origine ; ne pas extrapoler à B020. Valider sur le poste cible.
