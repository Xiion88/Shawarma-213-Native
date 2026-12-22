# Recompiler B020
Source C++17, Win32/GDI+, SQLite (amalgamation incluse), NSIS. Le build d'origine utilise llvm-mingw 20261215 msvcrt en x86, cible API Windows 7 (_WIN32_WINNT=0x0601). Pour les commandes historiques, voir [Source/BUILD.txt](../Source/BUILD.txt).

## Windows / compilation croisée
Depuis `Source/`, avec les binaires llvm-mingw x86 dans PATH :
```sh
i686-w64-mingw32-clang -O2 -D_WIN32_WINNT=0x0601 -DSQLITE_THREADSAFE=1 -DSQLITE_OMIT_LOAD_EXTENSION -c sqlite/sqlite3.c -o sqlite-x86.o
i686-w64-mingw32-windres src/app.rc -O coff -o app-res.o
i686-w64-mingw32-clang++ -std=c++17 -O2 -D_WIN32_WINNT=0x0601 -I sqlite -municode -mwindows -static src/windows.cpp sqlite-x86.o app-res.o -o Caisse213-B020.exe -lgdiplus -lshell32 -lole32 -luser32 -lgdi32 -ladvapi32 -lbcrypt -lcomdlg32 -lwinspool
i686-w64-mingw32-clang++ -std=c++17 -O2 -D_WIN32_WINNT=0x0601 -municode -mwindows -static src/drawer_bridge.cpp -o Drawer213-Bridge.exe -lbcrypt -lshell32
```
Sous Linux (ou environnement shell équivalent), préparer la disposition de fichiers attendue par Setup.nsi :
```sh
mkdir -p livraison/SHAWARMA213-B020
cp Caisse213-B020.exe Drawer213-Bridge.exe livraison/SHAWARMA213-B020/
cp ../docs/README-B020-original.txt livraison/SHAWARMA213-B020/README.txt
cp -r assets livraison/SHAWARMA213-B020/
makensis Setup.nsi
```
Le résultat est `Source/Setup-SHAWARMA213-B020.exe`. Il s'agit d'une recompilation et non nécessairement d'un fichier octet pour octet identique (horodatages et outils de compilation peuvent différer). La publication v1.0-b020 conserve le binaire d'origine.

## Tests automatiques Linux
Depuis `Source/`, avec g++, openssl et SQLite disponibles (bibliothèques développement installées si nécessaire) :
```sh
mkdir -p tests/bin
for src in tests/test*.cpp; do
  name=$(basename "$src" .cpp)
  g++ -std=c++17 -O2 "$src" -Wl,-l:libsqlite3.so.0 -lcrypto -o "tests/bin/$name" || exit 1
  "tests/bin/$name" || exit 1
done
```
Les tests sont destinés à un environnement isolé. Certains créent/suppriment des bases temporaires de test avec noms fixes sous `/tmp` et `tests/`. Ne pas les exécuter contre le dossier de production de la caisse. Les chaînes de mots de passe dans les tests ne sont que des données factices.

Les tests Linux ne valident pas l'affichage GDI+, le pilote Windows, les performances du WavePOS ou les périphériques. La version compilée doit être vérifiée sur une machine Windows adaptée, avant de remplacer un poste en service.
