<p align="center">
  <img alt="Logo de l'IMT Atlantique" width="27%" src="https://www.imt-atlantique.fr/sites/default/files/ecole/logos/imtatlantique/imtatlantique-rvb.svg">
</p>

# SAÉ FIP INF 150 - Simulateur et assembleur M2M {#mainpage}

Simulateur et assembleur d'un processeur M2M en C, réalisés par Lucas Vieira et Charles Vinardi (FIP1A, IMT Atlantique).

Le processeur simulé a une mémoire de 512 mots de 16 bits et les registres ACC (accumulateur), XR (index), PC (prochaine instruction) ainsi que les flags N (résultat négatif) et Z (résultat nul).

## Simulateur

Il charge un fichier binaire (.bin), puis exécute les instructions une par une : décodage et validation, résolution de l'opérande, exécution, mise à jour des registres et des flags.

## Assembleur

Il traduit un fichier texte (.m2m) en fichier binaire (.bin) en deux passes :

1. **Première passe** : lecture du fichier, analyse de chaque ligne, puis construction de la liste des instructions (AST) et de la table des symboles.
2. **Seconde passe** : remplacement des labels par leur valeur, encodage de chaque instruction sur 16 bits et écriture du fichier binaire.

## Organisation du code

| Fichier | Contenu |
|---|---|
| Code/simulateur.h, Code/simulateur.c | Types et fonctions du simulateur |
| Code/assembleur.h, Code/assembleur.c | Types et fonctions de l'assembleur |
| Code/tests.h, Code/tests.c | Tests du simulateur et de l'assembleur |
| Code/client.c | Programme principal : simulateur, assembleur ou tests |
| Code/fichiers-binaire/ | Programmes de test (.m2m, .bin, .hex) |

## Compilation et utilisation

Depuis le dossier `Code` :

```
gcc -Wall -Wextra client.c simulateur.c assembleur.c tests.c -o client
```

| Mode | Commande |
|---|---|
| Simulateur | `./client simulateur fichiers-binaire/addition.bin` |
| Assembleur | `./client assembleur fichiers-binaire/addition.m2m fichiers-binaire/addition.bin` |
| Tests | `./client test` |
