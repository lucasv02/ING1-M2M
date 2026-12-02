<br/>
<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" width="27%" srcset="https://www.imt-atlantique.fr/sites/default/files/ecole/logos/imtatlantique/imtatlantique-rvb.svg">
    <img alt="Logo de l'IMT Atlantique'" width="27%" src="https://www.imt-atlantique.fr/sites/default/files/ecole/logos/imtatlantique/imtatlantique-rvb.svg">
  </picture>
</p>
<br/>

# SAÉ FIP INF 150 — Simulateur et assembleur M2M


## Introduction

Création d'un processeur M2M (simulateur, compilateur, ...)

On simule :

- une mémoire de 512 mots de 16 bits
- des registres :
  - ACC --> Accumulateur (regsitre où l'on va effectuer les calculs)
  - XR --> registre d'index
  - PC --> adresse de la prochaine instruction
  - N --> flag (vaut N=1) si le résultat est nul
  - Z --> flag (vaut Z=1) si le résultat est négatif

### Organisation du code

| Fichier | Contenu |
|---|---|
| Code/simulateur.h | Types (instructions, modes, erreurs, machine) et prototypes |
| Code/simulateur.c | Fonctions du simulateur |
| Code/client.c | Programme principal : charge un binaire et l'exécute |
| Code/fichiers-binaire/ | Programmes de test (.bin) et leur contenu lisible (.hex) |

## Section 5.1  - Déclaration des structures de données et Décodage d'une instruction (25/11/2026)

Cette étape consiste à décoder un "mot" binaire en une instruction lisible et compréhensible. Une segmentation est effectuée sur ce mot pour le rendre lisible.

Pour les structures de données, nous avons choisi de les déclarer dans un fichier séparé "simulateur.h" pour pouvoir, par anticipation, accèder aux structures dans tous les fichiers futurs. 

- simulateur.h contient 5 déclarations de données : 
  - OPCODE qui associe (dans l'ordre donné dans le sujet) un entier naturel à chaque opcode (par exemple CPA = 8)
  - ADDRMODE qui associe les 4 modes d'adressage (immédiat, direct, indirect, indexed) à un entier naturel
  - ERRORCODE qui associe les différents codes d'erreur à un entier naturel
  - INSTRUCTION qui range les 3 parties d'une instruction 16 bits
  - PROC qui structure et déclare les registres de notre processeur (nous avons fait le choix de déclarer les flags N et Z en bool (0 ou 1). Les regitres ACC et XR sont déclarés en int16_t car leurs valeurs peuvent être négatives.)

- La fonction "decode" prend en paramètre un mot 16 bits (non signé) et retourne un object de type instruction 

- La fonction validate vérifie que l'instruction passée en paramètre soit valide et retourne un code d'erreur sinon.

## Section 5.2  - Exécution d'une instruction (01/12/2026)

- La fonction initialisation reset les registres et la mémoire à 0 et reset les flags N et Z sur false (revient à dire qu'ils sont reset également à 0)

- La fonction affichage_etat est appelée à chaque nouvelle instruction et affiche à l'utilisateur les valeurs des différents registres.

- La fonction affichage_erreur précise le type d'erreur renvoyé à l'utilisateur. Elle est appelée dans client.c tant qu'aucune erreur n'ait été détectée ou tant que l'on ne soit pas arrivé à la fin de toutes les instructions.

- La fonction update_NZ modifie l'état des flags en fonction du résultat passé en paramètre (s'il est négatif ou égal à 0).

## Section 5.3  - Exécution d'un programme (01/12/2026)

- Création de client.c pour l'exécution du simulateur (fonction main)

- La fonction lecture_fichier lit les 512 mots du fichier et les stocke dans la mémoire du processeur (retourne true si le fichier a été ouvert sinon false)

- La fonction resolution_ecriture calcule l'adresse visée par l'opérande. Elle prend en paramètre. Le calcul de la prochaine adresse dépend du mode d'adressage --> à revoir

- La fonction execution (le plus gros travail sur notre partie simulateur) prend en paramètre un objet "PROC". On charge dans un premier temps l'instruction dans le registre IR, puis nous appliquons la fonction decode sur celle-ci. Ensuite, on incrémente notre compteur ordianal (PC) et va chercher l'adresse si l'instruction écrit, ou la valeur si elle lit. Pour terminer, en fonction du mnémonique décodé, on effectue les opérations nécessaires au bon déroulement du processus.


## Auteurs 

Lucas Vieira & Charles Vinardi (étudiants en FIP1A)