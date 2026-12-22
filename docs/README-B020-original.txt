SHAWARMA +213 — Version 1.0 / Build 020 — mise en service Windows x86.
100 % hors ligne | C++ natif, Win32/GDI+, SQLite.

IMPORTANT AVANT LA MISE EN SERVICE
- Conserver la version d'essai B019 et exporter une sauvegarde de test si nécessaire.
- Dans la version d'essai, désactiver « Démarrage Windows » avant de fermer le logiciel. Ne pas lancer les deux caisses simultanément.
- Installer Setup-SHAWARMA213-B020.exe dans son emplacement par défaut, différent de celui de l'essai.
- La nouvelle base de données de production est créée dans %LOCALAPPDATA%\Shawarma213-Production\caisse.db. Le catalogue de 21 produits est préchargé, mais aucun ticket, achat, stock initial ou mot de passe de test n'est importé. Les sauvegardes de test sont refusées. Les anciennes données restent dans leur dossier.
- Premier démarrage : propriétaire crée le mot de passe Admin (8 caractères minimum; aucun mot de passe par défaut). Après configuration, basculer en Vendeur. Les prochains démarrages passent directement en Vendeur.
- Admin > Réglages : Nom du vendeur, Mot de passe Admin, Démarrage Windows. Sélectionner l'imprimante XP-470B, largeur 80 mm, papier thermique continu, longueur variable (150 mm de référence), tester l'impression avant activation automatique.
- Le tiroir est facultatif et non validé matériellement. Bouton de vente retiré; réglages indépendants conservés. Laisser ouverture automatique désactivée.
- Vérifier le catalogue et saisir l'inventaire réel avant de débuter l'exploitation; les coûts et recettes doivent être renseignés pour que le bilan soit complet. Ne pas enregistrer de fausses ventes dans la base de production.
- Exporter les sauvegardes hors du PC sur une clé USB protégée; la désinstallation conserve les données.

VALIDATION
Base production neuve : 21 produits, total de contrôle 11 300 DA; panier 2 Sandwich shawarma + Tacos M + 2 Canettes = 1 550 DA; aucun ticket compté. Test de rejet de la base de test et tests d'accès Admin/nom vendeur réussis sous Linux. Compilé PE32 et installeur NSIS. Impression physique confirmée sur B016 avec le matériel du magasin; contrôle final sur B020 recommandé. L'installeur n'est pas signé numériquement. Ne pas désactiver les protections Windows. Ce fichier ne constitue pas une certification légale ou fiscale.
