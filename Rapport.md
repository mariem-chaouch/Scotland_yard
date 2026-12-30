# Projet Logiciel Transversal

---

#### Meriem CHAOUCH - Eya MEZZI - Sarah MOSTAFAVI - Adam MANKAI

---

## 1 Objectif

### 1.1 Présentation générale

Le projet consiste à réaliser une version du jeu de société *Scotland Yard*. 
La partie se déroule sur un plateau représentant Londres, composé de stations reliées entre elles par différents moyens de transport (taxi, bus, train et bateau).

Le jeu doit être joué par 5 joueurs : un joueur incarne Mister X (pion blanc) qui tente d'échapper aux quatre détectives (pions bleu, rouge, jaune et vert) qui le poursuivent.
Les détectives doivent coopérer et déduire sa position à partir des tickets qu'il utilise et des positions révélées.
Les déplacements sont effectués à l'aide de tickets. 

<p align="center">
  <img src="./rapport/capture_morceau_plateau.png" alt="Partie du plateau avec 3 détectives" width="500">
  <br>
  <em>Figure 1 : Aperçu du plateau de jeu avec trois détectives (pions bleu, rouge et vert).</em>
</p>

Chaque détective possède un nombre limité de tickets de taxi, bus et train. 
Chaque détective doit en utiliser un par tour.

Mister X peut utiliser chaque tour un ticket de taxi, bus ou de train de manière illimitée.
Mister X dispose également d'un nombre limité de black tickets (pour remplacer n'importe quel ticket) et des tickets coup double (pour jouer deux déplacements consécutifs).
À chaque tour, Mister X indique le ticket qu'il a utilisé dans un historique. 
Cet historique est visible à tout moment par tous les détectives.

Les positions de départ sont tirées aléatoirement dans une pioche de 31 positions initiales.

Le jeu oppose donc deux objectifs complémentaires : Mister X doit dissimuler sa trajectoire et survivre jusqu'à la fin de la partie, tandis que les détectives doivent exploiter les informations visibles pour anticiper ses déplacements et le rejoindre. 

### 1.2 Règles du jeu

#### Mise en place du jeu

Avant de commencer le jeu, on définit quel joueur est Mister X. Les autres sont des détectives.
On tire la position initiale de chaque joueur parmi les 31 possibles.
On place le pion de chaque détective sur la station tirée. La position de Mister X reste secrète.

Chaque détective reçoit 11 tickets de taxi, 8 tickets de bus et 4 tickets de train.

Mister X reçoit 2 tickets coup double et 5 black tickets. 
Ces derniers lui permettent de prendre un bateau ou tout autre moyen de transport tout en cachant le moyen utilisé dans l'historique.
L'historique de Mister X est vide.

#### Déroulé du jeu

Une partie dure au maximum 24 tours. 
À chaque tour, Mister X joue en premier, puis les détectives se déplacent chacun leur tour. 
Le tour est terminé lorsque tous les détectives ont joué ou passé leur tour.

Mister X connaît à tout moment les tickets encore disponibles pour les détectives. 
Les détectives connaissent les tickets utilisés par Mister X et les positions révélées, mais ils ne connaissent pas sa position entre deux révélations.

La partie se poursuit jusqu'à ce que l'une des conditions de victoire soit remplie.

#### Déroulé d'un tour d'un joueur

Chaque tour correspond à un déplacement. 
Le joueur commence par choisir une station parmi les stations accessibles depuis sa position actuelle. 
Il dépense ensuite un ticket qui lui permet d'accéder à cette station et déplace son pion.

Un joueur ne peut utiliser un ticket que si sa réserve de ce type de ticket n'est pas vide.

Mister X indique le ticket utilisé à chaque tour dans son historique.

Mister X peut dépenser un ticket « coup double » pour effectuer deux déplacements consécutifs. 
Les détectives jouent ensuite après ces deux déplacements.
Un coup double compte pour deux tours et ne peut pas être utilisé au tour 24.
Chaque déplacement effectué avec un ticket « coup double » consomme également le ticket de transport correspondant.

Mister X révèle sa position à tous les joueurs aux tours 3, 8, 13, 18 et 24.
Les détectives utilisent alors cette information pour réduire les positions possibles de Mister X et organiser leur poursuite.

#### Déplacements et moyens de transport

Le plateau comporte 199 stations reliées par quatre moyens de transport :

- le taxi, représenté en jaune, qui permet de rejoindre une position voisine ;
- le bus, représenté en turquoise, qui permet de parcourir une distance moyenne entre deux arrêts reliés ;
- le train, représenté en rouge, qui permet de parcourir une grande distance entre certaines stations.
- le bateau, représenté en noir, qui permet de parcourir une grande distance par le fleuve.

Chaque station a un type : 

- une station jaune est une station de taxi et ne permet que d'utiliser un taxi ou parfois un bateau.
- une station verte est une station de bus et ne permet que d'utiliser un bus, un taxi ou parfois un bateau.
- une station rouge est une station de train et ne permet d'utiliser qu'un train, un bus ou un taxi.

Le bateau se prend uniquement avec un black ticket, donc seul Mister X peut l'utiliser.

Un pion ne peut pas se déplacer vers une position occupée par un autre détective. 
Chaque déplacement consomme le ticket utilisé. 
Si un détective ne possède plus le ticket correspondant ou ne dispose d'aucun déplacement possible, il passe son tour.

#### Fin du jeu

Mister X gagne s'il échappe aux détectives jusqu'à la fin du vingt-quatrième tour ou si aucun détective ne peut effectuer de déplacement. 
Les détectives gagnent dès que l'un d'eux arrive sur la position occupée par Mister X ou lorsque Mister X ne peut effectuer de déplacement.

### 1.3 Conception Logiciel

Notre projet a la structure suivante :

- Le package `state` qui représente l'état actuel du jeu. L'état complet du jeu est stocké dans GameState qui contient le plateau (`Board`), les joueurs (`Player`) qui possèdent des tickets (`Ticket`), le joueur actif et le tour actuel. Le `state` utilise le design pattern `Observer` pour notifier les autres classes de changements de l'état du jeu.
- Le package `engine` qui représente le moteur de jeu. C'est lui qui va faire les transitions entre les états de jeu. Il contient les classes représentant les actions possibles des joueurs (`MoveCommand`, `DoubleMoveCommand`, `PassCommand`, `StartCommand`). Ces actions utilisent les règles définies dans `Rules`.
- Le package `render` qui représente le rendu d'un état. Le rendu du jeu se décompose en superposition de différentes couches `Layer` : un menu `MainMenuLayer`, le plateau `BoardLayer`, les pions des joueurs `PlayersLayer`, les informations sur les joueurs `InfoLayer` et une fenêtre de résultat du jeu `GameOverlayLayer`. Les transitions entre les différentes couches, déclenchées par des clics de souris, sont réalisées par `Scene`.
- Le package `ai` qui permet de remplacer un joueur par une intelligence artificielle. Il contient trois niveaux d'IA qui héritent de la classe abstraite `AI` : une aléatoire (`RandomAI`), une heuristique (`HeuristicAI`) et une avancée (`AdvancedAI`). Les IA sont créées grâce à une classe génératrice `AIFactory`.

Le plateau qui utilise stations et connexions est modélisé par un graphe. Le package `state` dépend donc de `Boost`.

Le package `engine` manipule les états de jeu (`GameState`) et les tickets des joueurs (`Ticket`), donc `engine` dépend de `state`.

Le package `render` utilise le package `SFML` pour réaliser le rendu. 
Le package `render` affiche les états de jeu (`GameState`) et les tickets des joueurs (`Ticket`), et change l'affichage quand il est notifié par l'`Observer`.
Donc `render` dépend de `state`.
Les clics de souris gérés par `Scene` entraînent des modifications de l'état de la partie. Donc `render` dépend d'`engine`.

Les IA lisent l'état de jeu (`GameState`) pour choisir un coup et envoient des commandes à l'`engine`. Le package `ai` dépend donc de `state` et d'`engine`. 
On veut pouvoir jouer un grand nombre de parties IA contre IA pour pouvoir comparer les efficacités des IA. 
Pour cela, le package `ai` ne doit pas dépendre du package `render`.


## 2 Description et conception des états
L'objectif de cette section est une description très fine des états dans le projet. Plusieurs niveaux de descriptions sont attendus. Le premier doit être général, afin que le lecteur puisse comprendre les éléments et principes en jeux. 
Le niveau suivant est celui de la conception logicielle. 
Pour ce faire, on présente à la fois un diagramme des classes, ainsi qu'un commentaire détaillé de ce diagramme. 
Indiquer l'utilisation de patron de conception sera très apprécié. 
Notez bien que les règles de changement d'état ne sont pas attendues dans cette section, même s'il n'est pas interdit d'illustrer de temps à autre des états par leurs possibles changements.

### 2.1 Description des états

L'état du jeu est caractérisé par l'état des éléments suivants : 

- le plateau (quelle station est occupée par un détective).
- les cinq joueurs (rôle, position et le type et nombre de tickets disponibles).
- le joueur qui est en train de jouer.
- le numéro de tour du jeu.

#### Le plateau
Le plateau est identique dans toutes les parties. Il comporte 199 stations et des connexions entre ces stations.
Une station est caractérisée par :

- un identifiant de station qui est unique et compris entre 1 et 199.
- une position sur le plateau.
- un type de station (taxi, bus ou train). 

Le type correspond au transport le plus rapide qu'elle propose.

Une station peut être occupée par un seul détective.

Une connexion est caractérisée par un moyen de transport (taxi, bus, train ou bateau) qui relie deux stations.

#### Les joueurs

Une partie compte cinq joueurs. 
Un joueur est caractérisé par la couleur de son pion et par l'identifiant de la station sur laquelle il se trouve.
Il possède des tickets qui sont en nombre limité ou non. 
Il peut utiliser un ticket et faire un déplacement.

Les joueurs ont chacun un rôle : Mister X ou détective.
Dans une partie, un joueur est Mister X et les quatre autres sont des détectives.

##### Mister X

Mister X possède :

- un nombre illimité de tickets de taxi, bus et train.
- un nombre limité de black tickets (initialement 5).
- un nombre limité de tickets coup double (initialement 2).
- l'historique de ses déplacements contenant la station d'arrivée et le ticket utilisé pour chaque déplacement.


Les détectives ont accès à : 

- la dernière position à laquelle Mister X est apparu.
- les tickets renseignés dans l'historique de Mister X.

Les détectives ne voient que les tickets de cet historique, la station n'étant connue qu'aux tours de révélation.

##### Détective

Un détective possède un nombre limité de tickets de taxi, bus et train (respectivement 11, 8 et 4 au début de la partie). 
Il ne possède aucun black ticket ni ticket coup double.

### 2.2 Conception logicielle

Le diagramme des classes pour les états est présenté en Figure 2.
L'état de jeu se décompose en 4 parties principales :

- l'état complet du jeu à un instant donné `GameState`.
- le plateau de jeu `Board`.
- les tickets `Ticket` et moyens de transport `Transport`.
- les joueurs `Player`.


#### État complet du jeu : GameState

Il contient le plateau de jeu de type `Board`, les joueurs `players` avec un vecteur qui contient des pointeurs vers des `Player`, le pointeur vers le joueur actuel `currentPlayer` et l'indice du tour actuel `turn`.
Pour accéder aux joueurs, on utilise des pointeurs ce qui va faciliter la modification des états des joueurs sans faire de copie.
`GameState` est le propriétaire de tous les éléments de jeu et possède les `Player` (créés et détruits par lui).
`GameState` initialise le premier joueur en Mister X (`MrX`) et les quatre autres en `Detective`.
Le premier joueur à jouer étant Mister X, le joueur actuel `currentPlayer` est initialisé avec le premier joueur.

#### Plateau du jeu : Board, Station et Connection

Le plateau (`Board`) est un graphe dont les nœuds sont des stations `Station` et dont les arêtes sont des connexions `Connection` associées à un moyen de transport.
Le graphe est non orienté.
Pour réaliser le graphe, on utilise la bibliothèque `Boost`.
On crée un objet de type `TransportMap` qui permet de créer le graphe de connexions et stations.

On souhaite que la carte soit identique à chaque partie. 
Pour cela, on utilise deux fichiers textes enregistrés dans le dossier `resources` :

- `graph.txt` qui contient de manière unique les connexions entre chaque station sous le format `id_station_1 id_station_2 type_transport`.
- `pos.txt` qui contient les coordonnées des stations sur le plateau sous le format `id_station position_x position_y`.
f
Les positions sont normalisées pour pouvoir s'adapter à la taille de l'écran.
L'image représentant le plateau `map.png` est également enregistrée dans les ressources.

On ajoute des méthodes qui utilisent `Boost` pour : 

- savoir si deux stations sont connectées : `areConnected(int station1Id, int station2Id)`.
- récupérer la liste des voisins d'une station : `getNeighbours(int stationId)`.
- récupérer la liste des moyens de transport qui relient deux stations : `getTransportBetween(int station1Id, int station2Id)`.

#### Tickets et moyens de transport : Ticket et Transport

Pour les tickets et moyens de transport, nous les avons représentés par des énumérations.

Les tickets correspondent aux tickets permettant d'utiliser un moyen de transport, à savoir les tickets de taxi, bus, train et black ticket.
Nous n'avons pas inclus le ticket coup double dans `Ticket` car il ne correspond pas à un ticket de déplacement mais à une action spéciale. 
Son utilisation n'a pas le même comportement que les autres tickets.

De même, nous avons créé une énumération `Transport` pour les moyens transports car il n'existe pas de ticket spécial pour les bateaux.
En effet, les black tickets permettent de prendre les bateaux mais aussi de remplacer n'importe quel autre ticket de transport, d'où la nécessité de deux énumérations.

#### Joueurs : Player

Comme il existe deux types de joueurs, on utilise un polymorphisme : on crée deux classes `MrX` et `Detective` qui héritent de la classe abstraite `Player`.

`Player` définit les caractéristiques communes à tous les joueurs, à savoir que : 

- ils sont tous identifiés par une couleur `color` et sont sur une station `currentStationId`.
- ils peuvent faire un déplacement (réalise le déplacement et consomme le ticket) : `makeMove(int destinationId, Ticket ticket)`.
- il est possible de récupérer le nombre de ticket d'un type de ticket : `getNbOfTickets(Ticket ticket)`.
- ils peuvent utiliser un ticket (mise à jour des tickets) : `useTransportTicket(Ticket ticket)`.

`MrX` ajoute à `Player` : l'historique de ses déplacements `history`, la dernière position révélée `lastKnownStationId`, et les méthodes liées aux tickets coup double (`hasDoubleTicket`, `getNbDoubleTicket`).
L'historique de ses mouvements est un vecteur contenant des couples d'identifiant de stations et de tickets utilisés.

`Detective` ajoute à `Player` les stocks de tickets de taxi, bus et train, décrémentés par `useTransportTicket`.

Comme Mister X et les détectives ne possèdent pas les mêmes tickets, ils n'ont pas la même manière d'utiliser un ticket. 
Par exemple, un détective qui utilise un taxi doit décrémenter son nombre de tickets de taxi, contrairement à Mister X.
Les méthodes `useTransportTicket(Ticket ticket)` et `getNbOfTickets(Ticket ticket)` doivent donc avoir un comportement différent pour Mister X et pour les détectives en utilisant le polymorphisme.

Pour Mister X, `useTransportTicket(Ticket ticket)` ajoute le mouvement de Mister X dans son historique et décrémente le nombre de black tickets si un est utilisé.
Pour un détective, `useTransportTicket(Ticket ticket)` décrémente le nombre de tickets de taxi, bus ou train si un est utilisé.

De même, Mister X possède un nombre illimité de tickets de taxi, bus et train, mais pas les détectives.
Nous avons donc décidé que la méthode `getNbOfTickets(Ticket ticket)` renvoie 1 dans le cas d'un nombre illimité de tickets.

### 2.3 Conception logicielle: extension pour le rendu

Le rendu affiche l'état actuel du jeu. Ce qu'il affiche doit donc être modifié quand l'état de jeu est modifié.
Pour cela, on met en place le design pattern **Observer** utilisant des objets de type `Observable` dont toute modification est notifiée à ses `Observer`. 
`GameState` hérite donc de la classe `Observable`. Ses observateurs sont notifiés pour tout changement de tour, de joueur actuel et de stations occupées par un détective.

Les observateurs de `GameState` qui héritent de `Observer` sont : 

- `InfoLayer` qui est la couche du rendu qui affiche les nombres de tickets pour chaque joueur et l'historique de Mister X.
- `PlayersLayer` qui est la couche du rendu qui affiche les pions des joueurs sur le plateau.
- `AI` qui est la classe abstraite qui définit un joueur IA et qui doit donc utiliser l'état actuel du jeu pour choisir les coups à faire.

### 2.4 Conception logicielle: extension pour le moteur de jeu

Le moteur de jeu va s'occuper de changer l'état du jeu.
Avant de réaliser un déplacement, on a besoin de vérifier que le mouvement est valide et notamment qu'aucun détective ne se trouve sur la station d'arrivée.
Pour cela, on introduit un attribut `taken` dans `Station` qui indique si la station est occupée par un détective. 
Comme un détective peut aller sur la station sur laquelle se trouve Mister X, la station de Mister X n'est pas notée `taken`.
On met à jour cet attribut grâce à la méthode `setStationTaken` dans `GameState`.

Une fois une partie terminée, il est possible de rejouer une autre partie. On introduit donc des fonctions de `reset` :

- dans `Player` pour réinitialiser l'état du joueur.
- dans `GameState` pour réinitialiser l'état de tous les joueurs et mettre toutes les stations comme non occupées par des détectives.

### 2.5 Ressources

<p align="center">
  <img src="./rapport/dia_state_rot.png" alt="Diagramme des classes d'état" width="600">
  <br>
  <em>Figure 2 : Diagramme des classes d'état.</em>
</p>
Illustration 1: Diagramme des classes d'état


## 3 Rendu: Stratégie et Conception
Présentez ici la stratégie générale que vous comptez suivre pour rendre un état. Cela doit tenir compte des problématiques de synchronisation entre les changements d'états et la vitesse d'affichage à l'écran. Puis, lorsque vous serez rendu à la partie client/serveur, expliquez comment vous aller gérer les problèmes liés à la latence. Après cette description, présentez la conception logicielle. Pour celle-ci, il est fortement recommandé de former une première partie indépendante de toute librairie graphique, puis de présenter d'autres parties qui l'implémente pour une librairie particulière. Enfin, toutes les classes de la première partie doivent avoir pour unique dépendance les classes d'état de la section précédente.

### 3.1 Stratégie de rendu d'un état

### 3.2 Conception logicielle

### 3.3 Conception logicielle: extension pour les animations

### 3.4 Ressources

### 3.5 Exemple de rendu

Illustration 2: Diagramme de classes pour le rendu

## 4 Règles de changement d'états et moteur de jeu
Dans cette section, il faut présenter les événements qui peuvent faire passer d'un état à un autre. Il faut également décrire les aspects liés au temps, comme la chronologie des événements et les aspects de synchronisation. Une fois ceci présenté, on propose une conception logicielle pour pouvoir mettre en œuvre ces règles, autrement dit le moteur de jeu.

### 4.1 Horloge globale

### 4.2 Changements extérieurs

### 4.3 Changements autonomes

### 4.4 Conception logicielle

### 4.5 Conception logicielle: extension pour l'IA

### 4.6 Conception logicielle: extension pour la parallélisation

Illustration 3: Diagrammes des classes pour le moteur de jeu


## 5 Intelligence Artificielle
Cette section est dédiée aux stratégies et outils développés pour créer un joueur artificiel. Ce robot doit utiliser les mêmes commandes qu'un joueur humain, ie utiliser les mêmes actions/ordres que ceux produit par le clavier ou la souris. Le robot ne doit pas avoir accès à plus information qu'un joueur humain. Comme pour les autres sections, commencez par présenter la stratégie, puis la conception logicielle.
### 5.1 Stratégies

#### 5.1.1 Intelligence minimale

#### 5.1.2 Intelligence basée sur des heuristiques

#### 5.1.3 Intelligence basée sur les arbres de recherche

### 5.2 Conception logicielle

### 5.3 Conception logicielle: extension pour l'IA composée

### 5.4 Conception logicielle: extension pour IA avancée

### 5.5 Conception logicielle: extension pour la parallélisation


## 6 Modularisation
Cette section se concentre sur la répartition des différents modules du jeu dans différents processus. Deux niveaux doivent être considérés. Le premier est la répartition des modules sur différents threads. Notons bien que ce qui est attendu est un parallélisation maximale des traitements: il faut bien démontrer que l'intersection des processus communs ou bloquant est minimale. Le deuxième niveau est la répartition des modules sur différentes machines, via une interface réseau. Dans tous les cas, motivez vos choix, et indiquez également les latences qui en résulte.

### 6.1 Organisation des modules

#### 6.1.1 Répartition sur différents threads

#### 6.1.2 Répartition sur différentes machines

### 6.2 Conception logiciel

### 6.3 Conception logiciel: extension réseau

### 6.4 Conception logiciel: client Android

Illustration 4: Diagramme de classes pour la modularisation
