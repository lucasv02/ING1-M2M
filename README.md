<br/>
<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" width="27%" srcset="https://www.imt-atlantique.fr/sites/default/files/ecole/logos/imtatlantique/imtatlantique-rvb-reserve.svg">
    <img alt="Logo de l'IMT Atlantique'" width="27%" src="https://www.imt-atlantique.fr/sites/default/files/ecole/logos/imtatlantique/imtatlantique-rvb.svg">
  </picture>
</p>
<br/>

# SAÉ FIP INF 150 - Simulateur et assembleur M2M

## Introduction

Création d'un processeur M2M (simulateur, assembleur, ...)

On simule :

- une mémoire de 512 mots de 16 bits
- des registres :
  - ACC --> Accumulateur (registre où l'on va effectuer les calculs)
  - XR --> registre d'index
  - PC --> adresse de la prochaine instruction
  - N --> flag (vaut N=1) si le résultat est négatif
  - Z --> flag (vaut Z=1) si le résultat est nul

### Documentation (Doxygen)

Lucas ayant utilisé en BUT Informatique Doxygen, nous avons choisi de l'utiliser ici afin d'avoir une documentation claire de notre code en plus du README.

Les commentaires du code (fichiers `.c` et `.h`) sont écrits au format Doxygen (`@file`, `@brief`, `@param`, `@return`). Les fichiers `Doxyfile` et `accueil.md`, à la racine du projet, configurent la documentation et sa page d'accueil. Les graphes d'appel des fonctions sont activés.

La génération nécessite les programmes `doxygen` et `graphviz`. Elle se lance depuis la racine du projet :

```bash
doxygen Doxyfile
```

La documentation est créée dans le dossier `docs/` (ignoré par git). Elle s'ouvre avec le fichier `docs/html/index.html`.

### Organisation du code

| Fichier | Contenu |
|---|---|
| Code/simulateur.h | Types (instructions, modes, erreurs, processeur) et prototypes du simulateur |
| Code/simulateur.c | Fonctions du simulateur : décodage, validation, exécution, chargement d'un binaire |
| Code/assembleur.h | Types (label, programme, codes d'erreur) et prototypes de l'assembleur |
| Code/assembleur.c | Assembleur : lecture du fichier .m2m, analyse syntaxique, liste des instructions et table des symboles, assemblage et écriture du fichier binaire |
| Code/tests.h, Code/tests.c | Tests du simulateur et de l'assembleur |
| Code/client.c | Programme principal : choisit entre le simulateur, l'assembleur et les tests |
| Code/fichiers-binaire/ | Programmes de test : sources (.m2m), binaires (.bin) et contenu lisible (.hex) |
| Doxyfile, accueil.md | Configuration de la documentation Doxygen et sa page d'accueil |

### Compilation

Les commandes sont à lancer depuis le dossier `Code`. Un seul programme, `client`, contient le simulateur, l'assembleur et les tests :

```bash
gcc -Wall -Wextra client.c simulateur.c assembleur.c tests.c -o client
```

| Mode | Commande |
|---|---|
| Simulateur | `./client simulateur fichiers-binaire/addition.bin` |
| Assembleur | `./client assembleur fichiers-binaire/addition.m2m fichiers-binaire/addition.bin` |
| Tests | `./client test` |

Sans nom de fichier fournis, le simulateur exécute `fichiers-binaire/memory.bin`.

# SAÉ FIP INF 150 - Simulateur

Le simulateur charge un programme binaire (fichier .bin), puis on l'exécute instruction par instruction en reproduisant le fonctionnement du processeur M2M (mémoire de 512 mots de 16 bits, registres ACC, XR, PC et flags N et Z).

```mermaid
flowchart TD
    A(["addition.bin<br/>programme binaire"]) --> B["1. Chargement du fichier<br/>lecture_fichier (5.3)<br/>mots de 16 bits en mémoire"]
    B --> C["2. Lecture de l'instruction<br/>execution<br/>IR = memoire[PC]"]
    C --> D["3. Décodage et validation (5.1)<br/>decoder, validation<br/>opcode, mode, opérande"]
    D --> E["4. Résolution de l'opérande (5.2)<br/>resolution_valeur, resolution_adressage<br/>valeur à lire ou adresse à écrire"]
    E --> F["5. Exécution de l'opération<br/>switch sur l'opcode, calcul_NZ<br/>mise à jour de ACC, XR, mémoire, N et Z"]
    F --> G{"STP ou erreur ?<br/>executer_programme"}
    G -- non --> C
    G -- oui --> H(["Affichage du résultat<br/>affichage_erreur et mémoire"])
```

## Section 5.1 - Déclaration des structures de données et Décodage d'une instruction (25/11/2026)

Cette étape consiste à décoder un mot binaire en une instruction lisible et compréhensible. Une segmentation est effectuée sur ce mot pour le rendre lisible.

Pour les structures de données, nous avons choisi de les déclarer dans un fichier séparé `simulateur.h` pour pouvoir, par anticipation, accéder aux structures dans tous les fichiers futurs. 

Dans le sujet, deux stratégies nous sont proposées. La première stratégie consiste à écrire à la main des fonctions pour extraire les bits qui nous intéressent à l'aide des masques binaire et de décalage. La deuxième stratégie utilise des constructions idiomatiques du C pour faire cela, à base de bit-fields et d'union. Pour ce projet, nous avons choisi la première stratégie que nous avons trouvé plus compréhensible. Cette stratégie nous a permis d'avancer par petites étapes (faire des petites fonctions qui effectuent une action spécifique relativement simple). Puis, chaque fonction minime est appelée dans une fonction plus conséquente (qui est execution() dans notre partie simulateur). 

- simulateur.h contient 5 déclarations de données : 
  - OPCODE qui associe (dans l'ordre donné dans le sujet) un entier naturel à chaque opcode (par exemple CPA = 8)
  - ADDRMODE qui associe les 4 modes d'adressage (immédiat, direct, indirect, indexed) à un entier naturel
  - ERRORCODE qui associe les différents codes d'erreur à un entier naturel
  - INSTRUCTION qui range les 3 parties d'une instruction 16 bits
  - PROC qui structure et déclare les registres de notre processeur (nous avons fait le choix de déclarer les flags N et Z en bool (0 ou 1). Les registres ACC et XR sont déclarés en int16_t car leurs valeurs peuvent être négatives.)

  Au début du projet, nous avons choisi de déclarer les données sous forme de #define . Or lors de nos comparaisons pour vérifier dans les `case` d'un switch par exemple, il est plus simple de faire un typedef enum. On lit plus simplement le nom de l'instruction au lieu d'un nombre.

- La fonction `decoder` prend en paramètre un mot 16 bits (non signé) et retourne un objet de type instruction 

- La fonction validation vérifie que l'instruction passée en paramètre soit valide et retourne un code d'erreur sinon. Nous n'avons pas fait le choix ici d'utiliser un tableau de booléens. Nous trouvions plus simple d'écrire directement nos conditions dans 3 `if` différents pour traiter les différentes erreurs possibles.

## Section 5.2 - Exécution d'une instruction (01/12/2026)

- Pour commencer, nous avons regroupé la mémoire et tous les registres dans une structure PROC plutôt que d'utiliser des variables globales. Tout ce qui concerne le processeur est rangé au même endroit. Nous avons évité d'utiliser des variables globales car il faudrait lire tout le code d'une fonction pour savoir quels registres elle touche. Alors que dans notre cas, on passe simplement notre `*processeur` en paramètre. De plus, cela nous permet de travailler directement sur notre structure PROC.

- La fonction initialisation reset les registres et la mémoire à 0 et reset les flags N et Z sur false (revient à dire qu'ils sont reset également à 0). Nous avons choisi de traiter RG_SR en départageant ses composantes PC, N et Z. Nous avons réalisé cette décomposition pour que notre code soit plus compréhensible et lisible mais, surtout pour debugger notre code plus facilement lors du développement.

- La fonction affichage_etat est appelée à chaque nouvelle instruction et affiche à l'utilisateur les valeurs des différents registres.

- La fonction affichage_erreur précise le type d'erreur renvoyé à l'utilisateur. Elle est appelée dans client.c une seule fois, quand l'exécution s'arrête (à cause d'une erreur ou parce qu'on est arrivé à l'instruction STP).

- La fonction calcul_NZ modifie l'état des flags en fonction du résultat passé en paramètre (s'il est négatif ou égal à 0).

- Dans le sujet, il nous était proposé soit de faire une fonction distincte pour la lecture et pour l'écriture, soit de regrouper les deux. Dans notre cas, nous avons choisi une solution entre les deux : nous avons écrit 2 fonctions, resolution_adressage (écriture) et resolution_valeur (lecture), dont la seconde réutilise la première (en quelque sorte, cela revient à faire une seule et même fonction...). Nous trouvons plus simple de toujours segmenter une grande tâche en plusieurs sous-tâches pour une meilleure compréhension.

- Nous avons décidé de renvoyer le code d'erreur avec `return` et la valeur via un pointeur. Nous avons fait ce choix car la plupar de nos fonctions (validation, resolution_adressage, resolution_valeur, execution, ...) renvoient un `ERRORCODE` de la même façon. Dans ce cas, on teste l'erreur juste après chaque appel de la fonction, et cela nous permet d'arrêter l'exécution si une erreur est détectée.

## Section 5.3 - Exécution d'un programme (01/12/2026)

- Création de client.c pour l'exécution du simulateur (fonction main)

- La fonction lecture_fichier lit les 512 mots du fichier et les stocke dans la mémoire du processeur (retourne true si le fichier a été ouvert sinon false)

- La fonction resolution_adressage calcule l'adresse visée par l'opérande. Elle prend en paramètre le processeur, l'instruction et un pointeur `adresse` qui reçoit le résultat, et elle renvoie un code d'erreur. Le calcul dépend du mode d'adressage : en mode direct l'adresse est l'opérande, en mode indirect c'est le contenu de la mémoire à l'adresse donnée par l'opérande, et en mode indexé c'est l'opérande plus le registre XR. Si l'adresse obtenue sort de la mémoire (0 à 511), elle renvoie ERR_ADDRESS. La fonction resolution_valeur calcule la valeur de l'opérande pour les instructions qui lisent : en mode immédiat c'est l'opérande lui-même, sinon elle appelle resolution_adressage puis lit la mémoire à l'adresse obtenue.

- La fonction execution (le plus gros travail sur notre partie simulateur) prend en paramètre un objet `PROC`. On charge dans un premier temps l'instruction dans le registre IR, puis nous appliquons la fonction decoder sur celle-ci. Ensuite, on incrémente notre compteur ordinal (PC) et va chercher l'adresse si l'instruction écrit, ou la valeur si elle lit. Pour terminer, en fonction du mnémonique décodé, on effectue les opérations nécessaires au bon déroulement du processus.

# SAÉ FIP INF 150 - Assembleur

L'assembleur lit un programme écrit en langage M2M (fichier texte .m2m), le comprend, puis le traduit en binaire pour que le simulateur puisse l'exécuter.

```mermaid
flowchart TD
    A(["branch.m2m<br/>programme écrit en texte"]) --> B["1. Lecture du fichier (Step 4)<br/>lecture_fichier_assembleur<br/>on enlève commentaires et lignes vides"]
    B --> C["2. Découpage de chaque ligne (Step 4)<br/>extraction_ligne<br/>label, code, opérande"]
    C --> D["3. Analyse syntaxique (Step 5)<br/>analyse_syntaxe<br/>code connu, valeur valide, mode autorisé"]
    D --> E{"Erreur ?"}
    E -- oui --> X(["Arrêt avec un message<br/>ligne en cause"])
    E -- non --> F["4. Rangement de la ligne (Step 6)<br/>ajouter_ligne<br/>adresse, liste des instructions, table des labels"]
    F --> G{"Autre ligne ?"}
    G -- oui --> C
    G -- non --> H["5. Assemblage, seconde passe (Step 7)<br/>assemblage, encoder<br/>labels remplacés par leur valeur"]
    H --> I{"Label inconnu ou<br/>hors limites ?"}
    I -- oui --> X
    I -- non --> J["6. Écriture du fichier binaire (Step 7)<br/>ecriture_fichier_bin<br/>poids faible en premier"]
    J --> K(["branch.bin<br/>lu et exécuté par le simulateur"])
```

## Section 6.1 - Analyse lexicale (08/12/2026)

L'objectif de cette étape est de lire les chaînes de caractères --> analyse lexicale

- la fonction verification_ligne prend en paramètre une ligne et vérifie si la ligne est un commentaire. On retourne `true` si la ligne est un commentaire et aussi si la ligne est vide.

- La fonction lecture_fichier_assembleur lit le fichier .m2m et stocke uniquement les lignes qui nous intéressent, c'est-à-dire les lignes qui ne sont pas des commentaires.

  - Tout d'abord, nous avons choisi de lire tout le fichier avant de commencer l'analyse. Toutes nos lignes utiles sont d'abord rangées dans le tableau data (au maximum MAX_LIGNES lignes), puis on les analyse une par une. Par conséquent, chaque fonction ne fait qu'une seule chose, ce qui est plus simple à tester et à débugger.

  - Comme le recommandait le sujet, nous utilisons la fonction fgets, qui lit une ligne du fichier et la stocke dans notre buffer ligne de taille 100 max (très largement suffisant pour des instructions assembleur M2M avec commentaires).

  - Pour chaque ligne lue, on vérifie avec la fonction verification_ligne s'il s'agit d'un commentaire. Si ce n'est pas le cas, on la garde.

  - Pour la garder, on utilise strcpy(data[compteur], ligne), qui copie la ligne lue (le buffer ligne) dans la case compteur du tableau data. On en a besoin car ligne est écrasé à chaque tour par fgets, et en C on ne peut pas copier une chaîne avec =.

  - Enfin, la fonction renvoie le nombre de lignes de code stockées, pour pouvoir itérer dessus plus facilement.

  - Pour découper une ligne, nous avons choisi d'utiliser la fonction `sscanf`. Elle fonctionne comme `scanf`, mais lit dans une chaîne de caractères au lieu du clavier. Chaque `%s` lit un mot (il saute les espaces avant et s'arrête à l'espace suivant).

  - On regarde d'abord le premier caractère de la ligne (avec `isspace`) :
    - si la ligne ne commence pas par un espace, il y a un label et on lit 3 mots : `sscanf(ligne, "%s %s %s", label, instruction, operande)` ;
    - si elle commence par un espace, il n'y a pas de label et on lit 2 mots : `sscanf(ligne, "%s %s", instruction, operande)`.

  - Comme `sscanf` ne lit que le nombre de mots demandés, le reste de la ligne n'est pas lu : on fait le choix de le considérer comme un commentaire.

  Exemple : `main LDA 5   commentaire` --> label = `main`, instruction = `LDA`, operande = `5`


## Section 6.2 - Analyse syntaxique (08/12/2026)

L'étape précédente nous a permis de récupérer les mots de notre langage. Il faut maintenant s'assurer que l'on a les bons mots dans le respect de la syntaxe.

Tout d'abord, nous avons choisi de déclarer les 18 mnémoniques sous forme de constantes, dans un tableau MNEMONIQUES. Au départ, nous avions utilisé un typedef enum, mais ce type nous a posé plusieurs problèmes. Le principal est apparu quand nous avons voulu afficher le code nettoyé à l'utilisateur : avec un enum, nous ne pouvions pas retrouver la chaîne de caractères qui correspond au numéro d'un mnémonique. Les opcodes restent toutefois définis par l'enum du simulateur (simulateur.h) : le tableau MNEMONIQUES sert uniquement à faire le lien entre le texte et le numéro associé.

Par analogie, on a choisi de déclarer un tableau DIRECTIVES sous forme de constantes.
Le sujet proposait d'utiliser un seul tableau ou 2. Nous avons choisi de déclarer 2 tableaux et nous avons numéroté les directives à la suite des mnémoniques (DAT = 18, VAR = 19, CON = 20).

De surcroît, nous avons décidé de décomposer chaque étape en sous-fonctions élémentaires (est_nombre, est_label, trouver_mode, ...). Chaque fonction ne fait qu'une seule chose, ce qui rend le code plus lisible et plus facile à tester et à débugger : en cas d'erreur, on sait directement quelle fonction regarder. Cela permet aussi de réutiliser une même fonction à plusieurs endroits (par exemple est_nombre pour les directives et pour les opérandes). La fonction principale analyse_syntaxe se contente ensuite d'appeler ces sous-fonctions les unes après les autres, comme nous l'avions fait avec la fonction execution du simulateur. 

- La fonction trouver_opcode parcourt le tableau `MNEMONIQUES` et renvoie l'opcode du mnémonique. Pour comparer deux chaînes de caractères, on choisit d'utiliser `strcmp` (comme le recommande le sujet), qui renvoie 0 si elles sont identiques. Elle parcourt aussi le tableau `DIRECTIVES`. Grâce à la numérotation des directives à la suite des mnémoniques, une seule fonction suffit pour reconnaître les deux. Il ne suffit plus qu'à tester `opcode >= NB_MNEMONIQUES` pour savoir si le mot est une directive ou - La fonction extraction_ligne découpe une ligne en label, instruction et opérande.

- Pour rappel, certains modes d'adressage sont interdits pour certains mnémoniques, par conséquent, nous avons repris la même implémentation que dans notre partie simulateur (optimisation). Notre fonction analyse_syntaxe appelle directement la fonction validation de notre simulateur.

- La fonction est_nombre renvoie true si le mot est un nombre. Elle permet de vérifier que le mot est bien un nombre avant de le convertir avec strtol. strtol pour convertir un char en int (en réalité strtol retourne un type long --> codé sur 32bits qui permet d'avoir une plus grande plage de valeurs...)

- La fonction valeur_valide renvoie true si la valeur tient dans l'opérande. En mode immédiat, la valeur est un entier signé. Par conséquent, cette valeur doit être comprise entre -256 et 255. Dans tous les autres modes, la valeur est une adresse (comprise entre 0 et 511 --> Taille de notre mémoire).

- La fonction est_label renvoie true si le mot est un label valide. D'après le sujet, un label contient de 1 à 4 caractères alphanumériques. Nous avons ajouté que le 1er caractère doit être une lettre pour qu'un label ne puisse pas être confondu avec un nombre.

- La fonction trouver_mode renvoie le mode d'adressage selon le 1er caractère de l'opérande. On a par exemple `&` pour le mode direct.

- La fonction affichage_erreur_asm affiche à l'utilisateur un message qui précise le type d'erreur que l'on a détectée lors de l'analyse syntaxique. Par exemple, on a des erreurs de type label invalide, instruction inconnue, opérande invalide...

## Section 6.3 - Arbre syntaxique abstrait et Table des symboles (10/12/2026)

Dans cette partie, on ne peut pas traduire chaque ligne directement en binaire. C'est pourquoi le sujet nous préconise de travailler en deux temps. Une 1ère stratégie qui mémorise toutes les lignes et note l'adresse de chaque label, puis une 2ème stratégie qui remplace les labels par leur valeur et génère le binaire souhaité.

Tout d'abord, nous avons regroupé l'AST, la table des symboles, leurs compteurs (`nb_instructions`, `nb_labels`) et l'adresse courante dans une structure nommée PROGRAMME (passée par pointeur aux fonctions). L'adresse courante indique où sera rangée la prochaine ligne dans la mémoire du processeur.

Nous avons fait le même choix que pour PROC dans notre simulateur, pour les mêmes raisons :
- tout ce qui concerne le programme en cours d'assemblage est rangé au même endroit !
- on évite les variables globales : pour les mêmes raisons que dans notre partie simulateur.
- grâce au pointeur, les fonctions modifient directement le programme (on ne fait pas de copie)

Le langage du M2M est très linéaire (on a une instruction par ligne, les unes après les autres). Le sujet nous proposait une liste chaînée ou un tableau de taille fixe. Nous avons choisi d'implémenter un tableau, avec comme indice `nb_instructions` pour savoir où l'on en est dans le remplissage. Nous avons réalisé ce choix car une liste chaînée demanderait d'avoir la mémoire de chaque élément (on devrait alors faire un malloc) et de gérer les pointeurs. On trouve que cela est long à écrire et que c'est, de plus, source d'erreurs supplémentaires... ce qui explique le choix d'implémenter un tableau (de surcroît, la mémoire est limitée à 512 mots, donc la taille mémoire maximale est connue d'avance).

En outre, pour enregistrer l'adresse de l'instruction, l'opcode, le mode d'adressage et l'opérande, nous avons choisi de réutiliser la structure INSTRUCTION du simulateur qui contenait déjà l'opcode, le mode et l'opérande. On a seulement ajouté un label (nom et adresse). Par conséquent, on évite de créer une nouvelle structure quasiment identique et cela nous permet aussi d'appeler directement les fonctions du simulateur comme validation par exemple.

D'autre part, nous avons choisi de stocker les labels utilisés comme opérande dans un tableau à part (operandes_label). Comme on ne connait pas la valeur d'un label lors de la 1ère étape, on ne peut donc pas la mettre dans le champ `operand`. On le place alors dans notre tableau operandes_label, à la même position que l'instruction dans l'AST. Puis, lors de la 2ème étape, il suffit de regarder cette case pour savoir s'il y a un label à remplacer par sa valeur. Ce choix nous a évité de modifier davantage la structure INSTRUCTION (qui est partagée avec le simulateur par ailleurs).

Concernant notre table des symboles, elle associe chaque label à son adresse. Le sujet proposait ici aussi une liste chaînée ou un tableau. Pour les mêmes raisons que pour notre AST, nous avons (encore) choisi un tableau de taille fixe (table_labels) avec un compteur `nb_labels`. Chaque case contient le nom du label et son adresse associée.

Par ailleurs, nous avons aussi choisi d'y placer nos constantes CON avec leur valeur (à la place de mettre une adresse). Par conséquent, lors de la 2ème étape, une constante est remplacée par sa valeur de la même manière qu'un label est remplacé par son adresse.

- La fonction initialisation_programme met à 0 les compteurs et l'adresse courante, avant de commencer la première étape.

- La fonction chercher_label parcourt la table avec `strcmp`. Elle renvoie true si le label existe et sa valeur (via un pointeur).

- La fonction ajouter_label ajoute un label dans la table. Elle appelle d'abord chercher_label et renvoie l'erreur ASM_ERR_DEFINI si le label est déjà défini (un label défini deux fois serait ambigu, on ne saurait pas quelle adresse utiliser). Elle renvoie l'erreur ASM_ERR_TABLE si la table est pleine.

- La fonction ajouter_ligne ajoute une ligne dans l'AST. Elle note son adresse et elle déclare son label (s'il y en a un). Elle fait avancer l'adresse courante selon la ligne : de 1 mot pour une instruction ou VAR, de n mots pour DAT (qui réserve n mots, n ≥ 1), et de 0 mot pour CON (qui va directement dans la table des symboles et doit donc avoir un label). Elle renvoie une erreur si le programme dépasse 512 mots (ASM_ERR_MEMOIRE).

- La fonction construire_programme réalise la première étape. Pour chaque ligne, elle appelle la fonction extraction_ligne pour la découper puis, la fonction analyse_syntaxe pour la vérifier, puis la fonction ajouter_ligne pour la ranger. Nous avons réalisé plusieurs choix dans celle-ci :
  - On s'arrête à la 1ère erreur rencontrée, en affichant le numéro de la ligne de code problématique.
  - On vérifie toujours que le programme commence par une instruction (et non par une directive). Une donnée placée à l'adresse 0 pourrait être exécutée comme une instruction.
  - On vérifie toujours que le fichier contient au moins une instruction (on n'a rien à assembler sinon...)

- La fonction affichage_programme affiche l'AST et la table des symboles. Elle nous a principalement servi au débuggage et pour vérifier que la première étape fonctionnait (adresses, labels, opérandes).

## Section 6.4 - Assembleur (12/12/2026)

Après la 1ère étape, toutes les lignes sont rangées dans notre AST et tous les labels sont connus dans la table des symboles. La 2ème étape consiste alors à parcourir une seconde fois notre AST pour remplacer les labels par leur valeur, encoder chaque instruction sur 16 bits, puis écrire le résultat dans un fichier binaire que le simulateur pourra exécuter.

Tout d'abord, nous avons choisi de construire la mémoire avant d'écrire le fichier. On aurait pu écrire chaque mot dans le fichier dès qu'il est encodé, mais on a préféré remplir d'abord un tableau `memoire[512]` (mis à 0 au départ), en plaçant chaque mot à l'adresse notée lors de la 1ère étape. On l'écrit ensuite dans le fichier en une seule fois. Par conséquent, la directive DAT n'a besoin d'aucun code particulier (on passe simplement à la ligne suivante et les mots réservés restent à 0). De plus, si une erreur est détectée (un label non défini par exemple), on s'arrête avant d'ouvrir le fichier de sortie... ce qui nous évite de créer un fichier binaire à moitié écrit.

D'autre part, pour encoder une instruction, nous avons choisi d'utiliser des masques et des décalages (comme pour la fonction decoder du simulateur). On trouve cela plus cohérent avec ce que nous avions déjà fait dans le simulateur. La fonction encoder fait exactement l'inverse de notre decoder dans notre partie simulateur.

En outret, nous avons choisi d'écrire la valeur des VAR directement dans la mémoire, sans passer par notre fonction encoder. Une directive VAR est une donnée (et non une instruction). La valeur doit donc occuper les 16 bits du mot.

Concernant les labels utilisés comme opérande, on ne pouvait pas vérifier leur valeur lors de la 1ère étape (puisqu'elle n'était pas encore connue). On vérifie donc maintenant que le label existe, et que sa valeur est autorisée pour le mode d'adressage. Pour cela, nous avons choisi de réutiliser la fonction valeur_valide à la place d'écrire une nouvelle vérification.

Par ailleurs, le sujet nous mettait en garde contre l'endianness. Avec fwrite, l'ordre des octets écrits dépendrait de la machine utilisée. Par conséquent, nous avons choisi d'écrire chaque mot octet par octet avec fputc. D'abord l'octet de poids faible, puis l'octet de poids fort. C'est dans cet ordre que la fonction lecture_fichier lit les octets dans le simulateur. Par conséquent, l'assembleur et le simulateur se comprennent sur n'importe quelle machine.

Enfin, nous avons choisi de n'écrire que les mots réellement utilisés par le programme (le nombre donné par l'adresse courante à la fin de la 1ère étape), et non les 512 mots de la mémoire. Le fichier binaire a donc la taille exacte de notre programme.

- La fonction encoder construit le mot de 16 bits d'une instruction : l'opcode (bits 0 à 4), le mode (bits 5 et 6) et l'opérande (bits 7 à 15). C'est la fonction inverse de decoder.

- La fonction assemblage réalise la 2ème étape. Elle met d'abord la mémoire à 0, puis elle parcourt notre AST :
  - Pour DAT, elle ne fait rien (les mots réservés restent à 0).
  - Pour VAR, elle écrit directement la valeur sur 16 bits.
  - Pour une instruction, elle remplace le label par sa valeur (s'il y en a un) grâce à la fonction chercher_label, elle vérifie cette valeur, puis elle place le mot encodé à l'adresse de l'instruction.
  
  Comme pour la 1ère étape, on s'arrête à la 1ère erreur rencontrée.

- La fonction ecriture_fichier_bin ouvre le fichier de sortie en mode binaire (`"wb"`) et on y écrit les mots (octet de poids faible en premier). Elle vérifie aussi le résultat de fclose car certaines erreurs d'écriture n'apparaissent qu'à la fermeture du fichier.

- La fonction assembler_fichier enchaîne toutes les étapes de notre assembleur : la lecture du fichier, la 1ère étape, l'affichage du programme, puis la 2ème étape et l'écriture du fichier binaire. Elle s'arrête dès qu'une étape échoue.


## Auteurs

Lucas Vieira & [Charles Vinardi](https://github.com/Chaloutte2) (étudiants en FIP1A)
