# corail-Purple
Corail-Purple est un suite d'utilitaires écrit en C. Dans le même ordre d'idée que le projet <a href="https://github.com/gladir/corail">Corail</a> contenant une suite d'utilitaire le projet Corail-Purple ce veut uniquement des utilitaires proposés pour le langage de programmation C. Chaque commande est contenue dans un seul fichier source et ne demande aucune dépendance autre que la bibliothèque standard du système.

<h2>Liste des fichiers</h2>

Voici la liste des différents fichiers proposés dans Corail-Purple :

<table>
		<tr>
			<th>Nom</th>
			<th>Description</th>
		</tr>
		<tr>
			<td><b>gwbasic.c</b></td>
			<td>Cette commande permet de lancer l'interpréteur GW-BASIC.</td>
		</tr>
</table>

<h2>Compilation</h2>

Sous Linux, macOS ou tout autre système de type Unix :

```bash
cc -O2 -o gwbasic gwbasic.c -lm
```

Sous Windows avec MinGW :

```bash
gcc -O2 -o gwbasic.exe gwbasic.c
```

<h2>GWBASIC</h2>

Clone en C de <a href="https://github.com/gladir/corail/blob/master/GWBASIC.PAS">GWBASIC.PAS</a> du projet Corail.

```bash
./gwbasic
```

```bash
./gwbasic programme.bas
```

Les options `--help` et `--version` affichent l'aide et la version. La commande `SYSTEM` quitte l'interpréteur et `HELP` affiche la liste des mots réservés.

Les programmes peuvent être chargés en format texte ou en format binaire (en jetons) du GW-BASIC.

Différences avec un PC sous DOS :

- Le mode graphique (`SCREEN 1, 2, 7, 8, 9`) est dessiné dans le terminal avec des demi-blocs en couleurs 24 bits, sur 80 colonnes et 25 lignes. Il faut un terminal compatible ANSI.
- Il n'y a pas de son : `BEEP` émet le signal du terminal, `SOUND` et `PLAY` respectent seulement les durées.
- `LPRINT` et `LLIST` écrivent dans le fichier `LPT1.TXT`.
- La mémoire de `PEEK` et `POKE` est simulée. Le langage machine (`CALL`, `USR`) n'est pas disponible.
- `DATE$=` et `TIME$=` vérifient la valeur sans modifier l'horloge du système.
