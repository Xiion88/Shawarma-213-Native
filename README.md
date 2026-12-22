# SHAWARMA +213 — Caisse native Windows
**Version 1.0 — Build 020 (22 décembre 2026)** · C++17 / Win32 / GDI+ / SQLite · Windows x86 · application 100 % hors ligne.

Ce dépôt conserve la version C++ native d'origine. Ce n'est ni la version Java, ni la version Android. La version B020 dispose de son propre dossier de données; elle n'écrase pas automatiquement les essais précédents.

## Télécharger et installer
Sur l'onglet **Releases**, ouvrir la publication **v1.0-b020** et télécharger `Setup-SHAWARMA213-B020.exe`. Le fichier ZIP n'est pas nécessaire pour installer l'application. Son programme d'installation NSIS est d'environ 2,3 Mo.

1. Sur l'ancien poste, si B019 ou une autre version d'essai est installée, conserver ses données et exporter sa sauvegarde si nécessaire. Dans cette version d'essai, désactiver « Démarrage Windows », puis fermer la caisse.
2. Copier le Setup sur une clé USB si le poste n'a pas Internet. Vérifier l'empreinte SHA-256 indiquée ci-dessous. Le Setup d'origine n'est pas signé numériquement; ne pas désactiver les protections de Windows.
3. Lancer le Setup et accepter l'autorisation administrateur Windows si elle est demandée. Conserver l'emplacement par défaut `Program Files\SHAWARMA +213`. L'installateur crée un raccourci sur le Bureau et dans Démarrer.
4. Ouvrir **SHAWARMA +213**. Au premier lancement, choisir soi-même un mot de passe Admin d'au moins 8 caractères et le confirmer. Aucun mot de passe par défaut.
5. Passer en mode **Vendeur**. Les démarrages suivants reviennent directement en mode Vendeur et l'accès Admin reste protégé.
6. Avant toute vente réelle, contrôler les 21 produits, régler les paramètres et l'imprimante, saisir l'inventaire initial réel et vérifier les procédures de sauvegarde. Ne pas utiliser la base de production pour générer des ventes fictives.

**Configuration cible** : Windows 7 SP1 (32 bits) sur un PC léger, ainsi que Windows 10 comme cible à vérifier; écran de référence 1024 × 768, clavier et souris. B020 est un EXE PE32 x86. Aucun Java, .NET, serveur ou Internet n'est attendu à l'exécution. Windows 7 n'est plus maintenu : maintenir le poste hors ligne si possible et ne pas présumer de la compatibilité d'un pilote.

## Mode d'emploi
| Action | Procédure |
|---|---|
| Vendre | Dans Caisse, cliquer sur une catégorie et un produit pour ajouter une unité. Sélectionner la ligne, utiliser +/−. Choisir Sur place ou À emporter. |
| Encaisser | Vérifier le panier et son total; ouvrir Encaisser (F8), saisir le montant reçu ou choisir Montant exact, contrôler la monnaie, puis confirmer une seule fois. Un montant insuffisant est refusé. |
| Commande suspendue | F9 / Mettre en attente. F5 permet de consulter et reprendre une commande, sans créer une vente avant paiement. |
| Annuler | F7 ou Échap dans la caisse; confirmer uniquement si l'annulation est voulue. |
| Journal | Entrer en mode Admin, F2 / Journal : consulter les tickets et réimprimer un ticket existant. Ne jamais encaisser à nouveau pour réimprimer. |
| Produits | Admin > Réglages > Produits : ajouter/modifier/désactiver le produit, ajuster prix et disponibilité, définir les composants/recettes si nécessaires. |
| Stock | Admin > Stock (F3) : saisir les mouvements et quantités réels, consommation/perte/inventaire; consulter l'historique. |
| Achats | Admin > Achats (F4) : saisir les bons fournisseur, articles, unités/quantités et paiement; régler la dette lorsqu'elle est effectivement payée. |
| Bilan | Admin > Bilan (F10) : consulter ventes, charges, coûts connus, gérer les dépenses et clôturer la caisse après décompte. |
| Réglages | Admin > Réglages (F6) : nom du vendeur, mot de passe Admin, démarrage Windows, plein écran, mode nuit, veille, sauvegardes et périphériques. |

Le vendeur accède à la caisse et à l'attente. Les écrans administratifs sont protégés. Les nouveaux tickets enregistrent le nom vendeur configuré par l'Admin; modifier ce nom ne réécrit pas les anciennes ventes.

### Raccourcis clavier
| Touche | Fonction | Accès |
|---|---|---|
| F1 | Caisse | Tous |
| F2 | Journal | Admin |
| F3 | Stock | Admin |
| F4 | Achats | Admin |
| F5 | Attente | Tous |
| F6 | Réglages | Admin |
| F7 | Annuler le panier | Tous |
| F8 | Encaisser | Tous |
| F9 | Mettre en attente | Tous |
| F10 | Bilan | Admin |
| F11 / Alt+F6 | Plein écran | Tous |
| F12 | Mode nuit | Admin |

Tab / Maj+Tab, Entrée, Échap et touches +/− selon l'écran et le focus.

## Imprimante thermique et tiroir
1. Installer le pilote correspondant à l'imprimante Windows. Le modèle utilisé lors des essais était Xprinter XP-470B, USB.
2. Admin > Réglages > Périphériques : sélectionner l'imprimante. Utiliser un rouleau thermique de 80 mm, réglage Continu / longueur variable, Thermique direct / Déchirer, longueur de référence 150 mm; conserver les marges adaptées au pilote.
3. Lancer un test d'impression avant autorisation de l'impression automatique. Tester un ticket long, les bords gauche/droit, le montant final et le manque de papier.
4. Si l'impression échoue, conserver la vente enregistrée puis réimprimer depuis Journal : ne pas recommencer le paiement. L'impression réelle a été confirmée sur B016; la validation physique finale B020 reste à effectuer.
5. Le tiroir est facultatif; ouverture automatique désactivée. Utiliser uniquement une connexion compatible et validée. Aucun mouvement du tiroir n'a été confirmé physiquement, ne pas forcer le port RJ11.

## Données et sauvegardes
La base de production est créée lors du premier lancement dans :
```
%LOCALAPPDATA%\Shawarma213-Production\caisse.db
```
Aucun ticket, compte, mot de passe, fournisseur réel ou niveau de stock n'est fourni. Le catalogue de départ contient 21 produits (Tacos M = 650 DA), somme de contrôle 11 300 DA. Les bases d'essai incompatibles sont refusées.

- Admin > Réglages > Sauvegardes : exporter une sauvegarde vers une clé USB fiable. Une copie automatique quotidienne est tentée pendant l'utilisation.
- Conserver au moins une sauvegarde hors du poste; ne jamais l'ajouter au dépôt GitHub. Une sauvegarde contient des données commerciales et des comptes protégés.
- Restaurer seulement une sauvegarde de cette version et confirmer le remplacement. Une copie de sécurité est réalisée avant restauration; le logiciel revient en mode vendeur.
- Désinstaller via Windows n'efface pas son dossier LocalAppData. Sauvegarder impérativement avant toute réinstallation de Windows ou migration.
- Protection des comptes : PBKDF2-SHA256, sel aléatoire, pas de mot de passe en clair; fichier SQLite local, pas une base chiffrée de bout en bout. Utiliser les protections d'accès Windows et ne pas partager le fichier.

## Compiler et développer
Le dossier [Source](Source) contient le code C++ d'origine, SQLite amalgamé, les ressources, l'installeur NSIS et les tests. Suivre le [guide de compilation](docs/COMPILATION.md). Aucun fichier de base de données, export, compte ou identifiant réel n'est conservé dans Git.

## Validation
- ZIP d'origine testé sans erreur. Setup séparé identique octet pour octet au Setup du ZIP.
- Setup NSIS PE32 et exécutables graphiques Windows x86 vérifiés statiquement.
- Résultats originaux dans [docs/tests](docs/tests); six scénarios supplémentaires ont été recompilés et réexécutés à partir du code B020 lors de la publication (voir [contrôle de publication](docs/CONTROLE-B020.md)). Le panier de contrôle 2 × Sandwich shawarma, 1 × Tacos M, 2 × Canettes donne 1 550 DA; aucun ticket de démonstration dans la base de départ.
- Les tests logiques et tests de données Linux ne remplacent pas un essai réel sur le poste Windows cible. Tester la configuration finale et les périphériques avant toute exploitation. Aucune certification fiscale ni signature numérique n'est revendiquée.

**SHA-256 du Setup original B020**  
`2fd6ec2509d596bd39a145f108a085debf6590cfad784fae741f8aa06831ecbd`

L’archive source publiée est une copie nettoyée destinée au partage (code, ressources, tests et guides). Le ZIP historique de livraison n’est pas publié. Vérifiez les fichiers téléchargeables à l’aide de `SHA256SUMS` joint à la publication.

[دليل التثبيت والاستعمال بالعربية](docs/GUIDE-AR.md) · [Droits et attribution](NOTICE.md)
