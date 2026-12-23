[English](README.md) | [日本語](README.ja.md) | [中文](README.zh.md) | [한국어](README.ko.md) | [Español](README.es.md) | **Français** | [Deutsch](README.de.md)

*Ceci est une traduction du README en anglais ; en cas de différence, c’est la version anglaise qui fait foi.*

# DEsk

**v0.3 (BETA)** -- le bureau fait à votre façon, et un endroit pour jouer : un espace de jeu à côté de la bibliothèque, où vos jeux se tiennent debout comme des jeux en boîte sous une télé ; plus d’un bureau ; un plan pour réarranger ce qui se tient au fond et assembler à votre façon le Panneau de commandes, l’horloge et la bibliothèque, avec le choix de la lampe, du bureau et de la porte d’entrée ; davantage dans le coin d’une fenêtre ; les Réglages du shell (Shell Settings), qui commencent par une page de sommaire ; et une lettre dans la boîte aux lettres quand il existe un DEsk plus récent. La v0.2 a apporté une calculatrice, un carnet, Print en appareil photo, l’image dans l’image en vieux téléphone, le tactile et un stylet, et le Panneau de commandes en quatre. Voir [RELEASE-NOTES.md](RELEASE-NOTES.md).

Page d’accueil : https://fyzugx.github.io/DEsk/ -- l’essentiel, un bureau à essayer dans votre navigateur, les étapes d’installation et une FAQ.

J’ai créé un serveur Discord !
Vous pouvez aussi y signaler des bogues et proposer des idées de nouvelles fonctions !
lien : https://discord.gg/bscPSCsram

> **DEsk**, c’est **D**esktop **E**nvironment et **desk** (bureau) en un seul mot -- un
> nom venu de la communauté Reddit. Il s’appelait autrefois DeskWM :
> les commandes sont désormais `desk`, `desk-session`, `desk-settings`, etc., et
> ce qui était réglé pour DeskWM (ses réglages, ses données, les variables `DESKWM_*`)
> est repris tout seul.

Un bureau Wayland pour Linux en skeuomorphisme réaliste -- celui qu’avait iOS 6,
où tout ce qui est à l’écran est dessiné pour ressembler à la vraie chose.
Ici, le bureau de l’ordinateur est un vrai bureau.

Les fenêtres sont des feuilles de papier sur un bureau en noyer. Le dock est un tiroir, vos
applications sont rangées dans des classeurs sur une bibliothèque derrière le bureau, les notifications
arrivent dans une boîte aux lettres, et les commandes du système sont un panneau intégré au
fond du bureau. La pièce est rendue en lancer de rayons, et une seule lampe de bureau l’éclaire tout entière.

![Le bureau : deux programmes sur papier, l’horloge, le Panneau de commandes au fond à gauche et la boîte aux lettres au fond à droite](docs/screenshots/desk.jpg)

> **État : bêta.** DEsk sert au quotidien sur les machines de son auteur et a
> été vérifié avec soin (voir [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md),
> section 9), mais ce n’est encore que le début : attendez-vous à des aspérités, et à ce que
> les choses changent. Vos réglages et vos données seront conservés d’une version à l’autre.

<a id="install"></a>
## Installation

Téléchargez la dernière version depuis la
[page Releases](https://github.com/fyzugx/DEsk/releases) et décompressez-la (ou
clonez ce dépôt). Puis, dans son dossier, lancez la ligne qui correspond à votre système :

**Debian 13**

```sh
sudo sh scripts/install_debian.sh
```

**Ubuntu 24.04 / 26.04** (ainsi que Linux Mint, Pop!_OS)

```sh
sudo sh scripts/install_ubuntu.sh
```

**Arch Linux** (ainsi que EndeavourOS, Manjaro, CachyOS)

```sh
sudo sh scripts/install_arch.sh
```

**Fedora 43 / 44** (ainsi que Nobara)

```sh
sudo sh scripts/install_fedora.sh
```

**openSUSE Tumbleweed** (ainsi que Slowroll)

```sh
sudo sh scripts/install_opensuse.sh
```

Ensuite, déconnectez-vous et choisissez **DEsk** sur l’écran de connexion.

**NixOS** : un flake maintenu par la communauté se trouve dans `packaging/nix` ; son README
explique comment l’ajouter à votre système.

- Il montre ce qu’il va installer et vous demande d’abord. `--yes` prend les réponses
  proposées ; `--no-apps` installe DEsk sans les programmes recommandés.
- La première connexion dessine la pièce une fois : quelques secondes avec un GPU, plus longtemps
  sans. Ensuite, il démarre tout de suite.
- Pour mettre à jour, récupérez la nouvelle version et relancez la même ligne. Vos réglages
  sont conservés.
  Un DEsk installé par son installateur reçoit aussi une lettre dans la boîte aux lettres quand une
  version plus récente est sortie : **Update**, au dos de son coin, ouvre un terminal
  qui la télécharge depuis les versions de DEsk sur GitHub, vérifie son SHA-256 (qu’elle
  est arrivée entière) et lance son installateur avec les options que vous aviez utilisées (le mot de passe
  y est demandé). Les Réglages du shell ont aussi **Chercher maintenant un DEsk plus récent** et
  **Update**, et leur « Me prévenir quand il y a un DEsk plus récent » désactive la vérification
  quotidienne ; seule la liste des versions est lue sur github.com.
- Un problème ? Voir [Signaler un problème](#reporting-a-problem).

### Désinstallation

Déconnectez-vous de DEsk puis, depuis un autre bureau (ou une console texte), dans le
dossier depuis lequel vous l’avez installé :

```sh
sudo sh scripts/uninstall.sh
```

Il montre ce qu’il va supprimer et vous demande d’abord : les programmes et fichiers de DEsk,
« DEsk » sur l’écran de connexion, ses réglages pour toute la machine
(`/etc/xdg/desk`), et le wlroots que l’installateur a compilé pour lui
(`/opt/desk-wlroots`, sur Ubuntu, Arch et certaines Fedora ; `--keep-wlroots`
le laisse). Les paquets que l’installateur a pris dans votre distribution restent,
car d’autres programmes peuvent s’en servir, de même que tout ce qui est à vous : pour
le supprimer aussi, `rm -rf ~/.config/desk ~/.local/share/desk
~/.local/state/desk ~/.cache/desk`.

D’autres options, la compilation à la main et le lancement de DEsk dans une fenêtre se trouvent sous
[Compilation](#build) et [Lancement](#run).

## Ce qu’il y a sur le bureau

Rien ici n’est le symbole d’un objet de bureau. Comme dans le skeuomorphisme réaliste
d’iOS 6, chaque chose est dessinée pour ressembler au vrai objet posé
là -- sa matière, la lumière sur elle, son ombre et l’usure de l’usage.

- **Les fenêtres sont du papier.** Chaque fenêtre repose sur une feuille crème aux vraies fibres,
  avec une épaisseur et un coin corné. Laissez le pointeur sur le coin et il
  se soulève pour montrer ce qui est imprimé au dos : **Plier** (réduire : pliée
  comme une lettre et laissée sur le bureau, sous les fenêtres, comme un papier qu’on pose),
  **Déplier / Replier** (agrandir et restaurer), et **Jeter** (fermer :
  froissée en boule et lancée).
  Tirer un bord fait sortir davantage de papier de derrière la feuille.
  Sous ceux-ci, au dos du coin : **Presse-papier** (la feuille reste
  au-dessus des autres), **Papier calque** (on voit à travers), **Favori** (dans
  les favoris de la bibliothèque) et **Photocopier** (ce qu’il y a dessus, enregistré et dans
  le presse-papiers). Coins des fenêtres, dans les Réglages du shell, choisit comment le coin
  se comporte : Roulé, par-dessus la feuille, tel que conçu ; Simple, les marques sur
  l’en-tête de la feuille ; ou Classique, comme dans la v0.1. La première fenêtre d’un programme apparaît
  là où sa dernière a été fermée.
- **Le tiroir est le dock.** Tirez la poignée en laiton (ou appuyez sur `Super+D`).
  Une fenêtre descendue sur la poignée ? Cliquez sur son bord inférieur et elle se soulève de
  la poignée ; cliquez encore pour la reposer.
  Il contient ce que vous y mettez : n’importe quelle application, ou une fenêtre pliée. D’origine,
  il contient les programmes standard de DEsk (ci-dessous) et un tournevis qui
  ouvre les Réglages du shell.
- **La bibliothèque contient vos applications** (`Super+A`, ou la plaque TOUTES LES APPS).
  Chaque catégorie est un classeur à anneaux dont les feuilles s’ouvrent en éventail depuis un seul anneau.
  Prenez une feuille et elle est portée jusqu’au bureau, où la fenêtre de l’application
  s’ouvre dessus. Au bout de la rangée se tient un **livre-index TOUTES LES APPS** :
  tous les programmes de A à Z, avec des onglets à encoches et, en haut de la
  page, une ligne où taper (les méthodes de saisie via IBus fonctionnent).
- **L’espace de jeu** est sur le mur à droite de la bibliothèque (la plaque JEUX
  sous l’horloge, ou `Super+G`) : une télé et, dessous, une étagère basse où
  vos jeux se tiennent debout comme des jeux en boîte -- ceux des lanceurs de jeux que vous avez,
  et tout programme que vous y mettez. Sortez une boîte et elle s’ouvre comme un livre
  (combien de temps vous avez joué, une note à vous) ; portez son disque à la
  console et vous entrez dans la télé, le jeu sur tout l’écran, pendant que le
  bureau derrière se repose. La touche Super seule vous en fait ressortir, et un clic sur
  la télé vous y fait revenir. JEUX, dans les Réglages du shell, règle la télé, les autres écrans,
  le déchirement d’image (tearing) et la fréquence variable, et une touche « appuyer pour parler ».
- **La boîte aux lettres est le centre de notifications** (`Super+N`). Les lettres montrent
  l’expéditeur et l’objet, et une lettre sortie se pose sur le bureau, où vous
  pouvez la porter n’importe où, ou cliquer dessus pour la ranger.
  Dans le coin d’une lettre, Lire l’ouvre devant la boîte et, s’il y en a deux
  ou plus, Tout jeter les jette toutes ; accrochez la carte NE PAS DÉRANGER à
  la boîte et les lettres arrivent sans un bruit. Quand il existe un DEsk plus récent, une
  lettre le dit, et son Update lance l’installateur pour vous (une fois par jour, DEsk
  lit la liste de ses versions sur github.com et n’envoie rien ; les Réglages du
  shell permettent de le désactiver).
- **Le Panneau de commandes** (`Super+C`) est une machine de l’époque des lampes intégrée au
  fond du bureau : de vrais cadrans, un bouton de volume, des leviers réseau et Bluetooth,
  un curseur pour la lampe de la pièce et un pour le rétroéclairage
  de l’écran lui-même (sur un portable, via logind ; les touches de luminosité fonctionnent aussi),
  une clé pour déverrouiller les boutons d’alimentation, et la barre système en bandes de papier
  dessous (s’il y en a plus que de place, la molette fait glisser la rangée).
- **Un calendrier de bureau, un bloc-notes et une horloge** se tiennent sur l’étagère. Le
  calendrier a un carnet de projets et de choses à faire, et les notes se décollent pour
  se coller sur le jour. Le bloc-notes se descend de la même façon et on écrit
  dessus (IBus fonctionne là aussi) ; ses feuilles se tournent sur la spirale. L’horloge
  montre les secondes en petit à côté des minutes, sous deux voyants qui ne s’allument
  que pendant qu’une caméra ou un micro est utilisé.
  Parmi les pages que peuvent montrer les touches de l’horloge, il y a un RÉVEIL, et un jour du
  carnet du calendrier peut contenir plus de cinq choses à faire.
- **La porte d’entrée est dehors, dans le vrai monde.** La porte de l’écran de verrouillage a
  la lumière de l’heure -- le soleil calculé d’après la ville de votre fuseau horaire, la
  lampe du porche qui s’allume au crépuscule -- et, si vous la laissez demander à open-meteo.com
  la météo de cette ville (seules sa latitude et sa longitude sont envoyées), la
  météo : la pluie qui assombrit la brique et file devant la lampe, la neige qui
  se dépose sur ce qui est tourné vers le haut, le brouillard, les éclairs. Et certains jours de
  l’année, la porte et l’horloge ont quelque chose de plus pour vous -- il n’y a pas de
  réglage pour cela ; ce que c’est, vous le verrez le jour venu (donnez aux Réglages du shell
  votre anniversaire, et c’en est un). Esc l’arrête.
- **La lumière.** La pièce (bureau, étagère, console, boîte aux lettres) est rendue en lancer de rayons sur le
  GPU (GLES 3), avec un traceur sur le CPU en secours, et mise en cache pour chaque taille
  d’écran. Tout ce qui est dessiné par-dessus est éclairé par la même lampe. À la connexion, la pièce
  commence dans le noir et la lampe s’allume à mesure que la pièce se fait, pendant que l’horloge
  compte en rouge lumineux où on en est.
- **Les tailles sont en points.** Un écran plus grand, c’est un bureau plus grand, pas des
  objets plus grands.
- **Plus d’un écran.** Le bureau est sur un écran ; chacun des autres montre
  davantage de planches du bureau, dans son prolongement, où poser des fenêtres. Une
  nouvelle fenêtre arrive sur l’écran où se trouve le pointeur, Déplier et le plein
  écran remplissent l’écran où est la fenêtre, une fenêtre pliée là s’y pose
  pliée, à l’avant de cet écran, et rien de ce que fait l’écran du bureau
  lui-même -- le tiroir, se tourner vers la bibliothèque -- ne déplace ce qui est posé sur
  les autres ni ne le met hors de portée. Un écran retiré pose ses
  fenêtres sur l’un de ceux qui restent.
- **Plus d’un bureau**, si vous le voulez (Bureaux, dans les Réglages du shell) : jusqu’à
  quatre, côte à côte, avec un onglet de cuir pour chacun sur le bord gauche de l’écran.
  Un onglet, `Super+1` à `4`, ou trois doigts sur le bureau nu font glisser la
  rangée avec tout son papier, tandis que ce qui se tient au fond reste où il
  est.
- **Le pavé tactile est une main.** Trois doigts font à la fenêtre sous le
  pointeur ce que fait une main sur un écran tactile -- lancée sur un côté, elle se pose sur
  cette moitié, vers le bas elle se plie, vers le haut les fenêtres s’étalent, doigts refermés elle est
  jetée -- et quatre se tournent vers le tiroir, la bibliothèque, le Panneau de
  commandes et la boîte aux lettres. Les pincements vont aux programmes, pour zoomer.
- **Faites-le vôtre.** DISPOSITION, dans les Réglages du shell, ouvre le plan : le bureau
  dessiné sur des feuilles de papier à plan posées par-dessus. Portez le Panneau de commandes,
  l’horloge ou la boîte aux lettres à la place d’un autre ; assemblez le Panneau de commandes
  (son couvercle, ses interrupteurs, ses pièces et leurs tailles, et des boutons à vous),
  et l’horloge (son boîtier, son affichage et ses touches) ; ordonnez et colorez les classeurs,
  et choisissez ce qui se tient sur l’étagère du bas de la bibliothèque, dont des cadres photo avec
  vos propres photos ; rendez le tiroir plus long ou plus profond. Signez le
  cartouche et le bureau est construit ainsi. Les Réglages du shell déplacent aussi la
  lampe (devant à droite, devant à gauche ou au milieu), font le bureau en bois, métal,
  plastique ou pierre, et choisissent la porte d’entrée.
- **Les applications X11** passent par Xwayland, et les fenêtres qui dessinent leur propre cadre
  reposent elles aussi sur du papier.
- **Le verrouillage de l’écran est la porte d’entrée** (`Super+L`, ou logind) : vous marchez
  jusqu’à elle, la nuit, assez près pour la toucher, tracée en 3D avec ses propres
  lampes et ses ombres douces. Votre photo et votre nom sont sur la plaque accrochée
  dessus, le mot de passe se tape sur la plaque de laiton, la clé est à côté ; sur
  Return (ou un clic sur la clé), vous vous penchez et tournez la clé. Admis, elle
  tourne, la porte s’ouvre, vous entrez dans la pièce et vous vous asseyez
  au bureau ; refusé, elle ne tourne pas. Verrouiller, c’est la même scène
  à l’envers -- hors de la pièce, la porte fermée, la clé tournée -- depuis
  `Super+L` ou le bouton bleu VERROUILLER du Panneau de commandes. Vérifié avec
  PAM, comme à la connexion.
- **Sept langues.** Tout ce que DEsk imprime lui-même, ainsi que les noms des
  programmes, est en anglais, japonais, chinois (simplifié), coréen,
  espagnol, français ou allemand : la langue de la locale, ou `language = en | ja | zh |
  ko | es | fr | de` dans `~/.config/desk/shell.conf` (ou l’application Réglages du shell),
  et change en direct. Le calendrier est imprimé comme ceux qu’on vend là-bas,
  et le chinois et le coréen sont composés dans leur propre version des polices CJK.

## Programmes standard

DEsk est fait pour être installé comme un bureau complet, comme GNOME ou KDE ; il
choisit donc un programme standard pour chaque tâche du bureau : un terminal, un navigateur
web, un gestionnaire de fichiers et un éditeur de texte. Les objets du tiroir et
`Super+Enter` les ouvrent. Pour chaque tâche, le premier de ceux-ci qui est présent :

1. `app.terminal`, `app.browser`, `app.files`, `app.editor` dans `shell.conf`
   (un id `.desktop`),
2. les listes d’applications par défaut, dans l’ordre de freedesktop.org :
   `~/.config/desk-mimeapps.list` (DEsk seulement), `~/.config/mimeapps.list`
   (ce qu’écrit Programmes par défaut des Réglages du shell, xfce4-mime-settings), et
   les deux mêmes dans les dossiers du système, en finissant par le
   `desk-mimeapps.list` installé avec DEsk -- les mêmes réponses que donnent xdg-open
   et GIO,
3. l’ensemble standard, les programmes GTK classiques d’abord : Xfce Terminal, Firefox
   ESR, Thunar, le Carnet de DEsk (puis MATE Terminal, Caja, Mousepad, etc.),
4. tout programme rangé dans la bonne catégorie.

## Une visite

| | |
| --- | --- |
| ![Le coin corné d’une fenêtre, avec Plier, Déplier et Jeter au dos](docs/screenshots/corner.jpg) | ![Le tiroir tiré sous le bureau, avec ses cinq objets sur un feutre vert](docs/screenshots/drawer.jpg) |
| Le coin de chaque fenêtre : Plier, Déplier, Jeter. | Le tiroir : le dock. |
| ![Une fenêtre pliée en paquet et laissée sur le bureau](docs/screenshots/folded.jpg) | ![La bibliothèque : huit classeurs, le livre TOUTES LES APPS, le calendrier, le bloc-notes, l’horloge et la boîte aux lettres](docs/screenshots/bookcase.jpg) |
| Une fenêtre pliée, posée sur le bureau sous les autres. | La bibliothèque derrière le bureau. |
| ![Le livre TOUTES LES APPS ouvert de A à D](docs/screenshots/book.jpg) | ![Le livre TOUTES LES APPS qui cherche « term »](docs/screenshots/book-search.jpg) |
| TOUTES LES APPS, tous les programmes de A à Z ... | ... et une ligne où taper. |
| ![Le Panneau de commandes : cadrans, leviers, le bouton de volume et les touches d’alimentation](docs/screenshots/control-panel.jpg) | ![La boîte aux lettres, ouverte, avec des lettres dedans](docs/screenshots/post-box.jpg) |
| Le Panneau de commandes. | La boîte aux lettres : les notifications. |
| ![Le calendrier de bureau à octobre, à côté de son classeur de notes adhésives](docs/screenshots/calendar.jpg) | ![Les Réglages du shell, onglet Système : chaque ligne nomme le programme qu’elle ouvre](docs/screenshots/shell-settings.jpg) |
| Le calendrier de bureau et ses notes. | Les Réglages du shell. |

## Documentation

- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) -- comment DEsk est construit : les
  programmes, le compositeur, la pièce en lancer de rayons, les threads, les fichiers.
- [docs/MODDING.md](docs/MODDING.md) -- modifier DEsk : mots et langues,
  réglages, programmes empruntés, sons, la pièce, les objets sur le bureau.
- [docs/CONFIGURATION.md](docs/CONFIGURATION.md) -- chaque réglage, fichier et
  variable d’environnement.
- [RELEASE-NOTES.md](RELEASE-NOTES.md) -- ce que contiennent la v0.3 et les versions précédentes,
  et ce qu’on sait ne pas fonctionner encore.

## Comme environnement de bureau

DEsk dessine le bureau ; le travail qu’on y fait se fait avec des logiciels libres qui
existent déjà. Il atteint la complétude en empruntant, et trace une ligne ferme
entre ce qu’il fait lui-même et ce qu’il emprunte :

| | DEsk le fait | les deux : DEsk le dessine, autre chose fait le travail | emprunté |
| --- | --- | --- | --- |
| quoi | ce qui est dessiné comme la pièce et manipulé comme ses objets ; ce que seul le compositeur peut faire | | programmes, panneaux de réglages du système, assistants en arrière-plan |
| exemples | les fenêtres en papier, le tiroir, la bibliothèque, l’horloge, le Panneau de commandes, la boîte aux lettres, la porte d’entrée, le calendrier et le bloc-notes, la calculatrice, le carnet (un éditeur de texte) ; le clavier, le pointeur et leurs touches (les touches de volume et multimédia aussi), les écrans et leur alimentation, la mémoire de leur disposition, l’inactivité, le verrouillage ; les Réglages du shell | bouton de volume et sourdine (PipeWire/PulseAudio), luminosité (logind), leviers Wi-Fi et Bluetooth, la boîte aux lettres (le bureau est le démon de notifications), les bandes de la barre système (les éléments des applets eux-mêmes), la page MUSIQUE de l’horloge (MPRIS), les captures d’écran (grim pour tout l’écran et la fenêtre de devant ; l’appareil photo de Print découpe les siennes dans les écrans figés), les films (le bureau fournit les images de l’écran ; ffmpeg fait le film), la méthode de saisie (une passerelle vers IBus) | connexions réseau, appareils Bluetooth, périphériques audio, disposition des écrans, imprimantes, apparence des autres programmes, programmes par défaut, disques, agent polkit, trousseau, portails -- et les programmes eux-mêmes |

La règle pour les nouveaux cas : faire ce qui est dessiné comme partie de la pièce, ce qui ne peut
se faire qu’à l’intérieur du compositeur, et un outil pour le bureau là où il a sa place dans ce
monde (la calculatrice, le carnet), en laissant le choix parmi les outils empruntés ;
sinon, trouver un programme existant qui
fonctionne tel quel sous un compositeur wlroots, et ne faire quelque chose qu’en
dernier recours. Les System Settings de KDE et kcmshell (qui ne fonctionnent pas hors de
Plasma), les dialogues X11 seulement de Xfce et de MATE, et les dialogues d’affichage et
d’apparence de Xfce (qui ont besoin de xfsettingsd, et xfsettingsd écrase
GSettings avec les valeurs par défaut de Xfce à son démarrage) ne sont pas utilisés.

```sh
sudo sh scripts/install_debian.sh     # DEsk and the whole set (install_ubuntu.sh, install_arch.sh, install_fedora.sh, install_opensuse.sh)
sh scripts/install-desktop.sh         # only the programs (shows them, then asks for sudo)
sh scripts/install-desktop.sh --extras   # and the office suite, mail...
```

`install-desktop.sh` fonctionne avec apt, dnf, pacman et zypper. Sur Debian et
Ubuntu, le même ensemble existe aussi en un seul paquet :
`equivs-build packaging/debian/desk-desktop.equivs`.

| Pour | Ce qui est installé |
| --- | --- |
| terminal, fichiers, texte | Xfce Terminal, Thunar (avec tumbler et thunar-volman), le Carnet de DEsk (Mousepad est installé aussi) |
| le web | Firefox (Firefox ESR sur Debian, le snap sur Ubuntu) |
| images, documents, musique et vidéo | Ristretto, Atril, Parole |
| outils | Engrampa, GNOME Disks |
| réseaux, Bluetooth, son | NetworkManager avec son applet et son éditeur, Blueman, PipeWire, pavucontrol |
| écrans, apparence, programmes par défaut | les Display settings de Xfce (xfce4-display-settings, ouvert via `desk-display-settings` de DEsk ; sinon wdisplays), nwg-look (GNOME Tweaks sur Ubuntu 24.04 et Fedora), les MIME settings de Xfce |
| impression | system-config-printer, CUPS |
| avis | udiskie (clés USB montées, avec une lettre), poweralertd (batterie faible ; batsignal sur Arch ; rien sur Fedora ni openSUSE), package-update-indicator (mises à jour ; Debian et Ubuntu) |
| entretien de la machine | le Disk Usage Analyzer (baobab), la date et l’heure et les utilisateurs de LXQt (avec leurs traductions, lxqt-admin-l10n, sur Debian et Ubuntu ; pas sur openSUSE), Mugshot (votre nom et votre photo), Seahorse (mots de passe et clés ; là où KWallet est installé, c’est lui qui garde les mots de passe, gnome-keyring n’est pas ajouté, et Debian et Ubuntu reçoivent KWallet Manager à la place de Seahorse), GNOME Software (ajouter et supprimer des programmes), Déjà Dup (sauvegardes), Xfce Task Manager, CPU-X (à propos de cet ordinateur) -- chacun dans les sept langues ; là où l’un n’est pas installé, celui utilisé auparavant (QDirStat, gnome-packagekit, Back In Time, hardinfo2) s’ouvre à la place ; pas de Mugshot sur Fedora |
| mots de passe | l’agent polkit de MATE, GNOME Keyring |
| plomberie | xdg-desktop-portal (wlr, gtk), Xwayland, xdg-user-dirs, xdg-utils, wl-clipboard, grim, ffmpeg, curl |
| apparence | le thème de plateforme GTK de Qt, pour que les programmes Qt s’accordent aux programmes GTK |
| saisie et polices | IBus (et Mozc pour le japonais), Noto (CJK, emoji), les URW base 35, Klee One (pas sur Arch, Fedora ni openSUSE) |
| `--extras` | LibreOffice (dessiné avec GTK), Thunderbird, Galculator, Xfce Task Manager, Simple Scan |

Les programmes GTK classiques de Xfce et de MATE passent en premier parce qu’ils sont le
genre de fenêtre pour lequel le papier du bureau est taillé -- une barre de menus, des outils simples et
le document -- et qu’ils sont légers, démarrent vite et fonctionnent sous Wayland tels
quels. GTK 3 demande son cadre au compositeur via le protocole
server-decoration de KDE, si bien qu’ils reposent sur le papier de DEsk avec son en-tête
imprimé et sans barre de titre GTK. Les fenêtres à barre d’en-tête (les programmes de GNOME,
Firefox) gardent leur propre cadre, à l’intérieur d’une marge de papier.

Les Réglages du shell (`desk-settings`) contiennent les réglages propres à DEsk -- les fenêtres, la
taille des objets, ce qui est dessiné, la langue, l’horloge, votre anniversaire et la
météo, quand l’écran
s’éteint et si le bureau se verrouille alors -- dans leur onglet Shell, et dans leur onglet Système
des lignes qui ouvrent les programmes empruntés (réseau, Bluetooth, son, écrans, imprimantes, apparence
des autres programmes, programmes par défaut, disques, utilisation du disque, profils de couleur, la
méthode de saisie, date et heure, votre nom et votre photo, utilisateurs, mots de passe et clés,
ajout et suppression de programmes, sauvegardes, ce que fait l’ordinateur, et
l’Indice d’expérience DEsk), les programmes d’allure classique d’abord, chacun avec sa propre
icône et son nom -- « Écrans (wdisplays) » -- pour que vous voyiez ce qui fait
le réglage. Une ligne dont le programme n’est pas installé est imprimée en pâle, avec le
paquet à installer, sous le nom que lui donne cette distribution. Les deux onglets se posent sur la
feuille comme les onglets d’une chemise, et dans chaque poche se trouve un bloc à spirale
avec une feuille pour chaque partie du formulaire et une note adhésive sur le bord de chaque
feuille ; saisir une note fait tourner les feuilles sur la spirale jusqu’à elle, comme sur le
calendrier de bureau (Page Up et Page Down aussi). Changer d’onglet (un clic, Ctrl+Tab ou
Ctrl+Page Up/Down) fait monter l’autre bloc hors de la chemise par le bas, et
le bloc monte de la même façon quand la fenêtre s’ouvre. Vos réglages sont gardés
dans `~/.config/desk/shell.conf`, que les Réglages du shell écrivent la première fois que vous
en changez un (vous pouvez aussi l’écrire vous-même) ; jusque-là, ce sont les valeurs par défaut de la machine
(`/etc/xdg/desk/shell.conf`, venant de l’installateur) et celles de DEsk qui s’appliquent. Chaque
réglage est décrit dans [docs/CONFIGURATION.md](docs/CONFIGURATION.md).

Lancé comme session (`desk-session`, depuis un écran de connexion), DEsk indique à
D-Bus et à systemd où est son affichage, lance les entrées de démarrage automatique XDG
(en laissant de côté celles qui le combattraient, comme un autre démon de
notifications ou un verrouilleur d’écran X), et démarre un agent d’authentification, le
trousseau, la méthode de saisie et l’applet réseau avec le programme libre
installé pour chacun. Les candidats de la méthode de saisie apparaissent sous
le texte en cours d’écriture -- dans la fenêtre d’un programme comme sur les pages du bureau lui-même --
et laissent les touches où elles sont. Il éteint l’écran quand personne n’est au
bureau (en verrouillant d’abord, par défaut), laisse les lecteurs vidéo le garder allumé, et
parle wlr-output-management (wdisplays, wlr-randr, kanshi), en retenant la disposition
choisie dans un outil d’affichage pour chaque ensemble d’écrans ; un écran éteint là
peut y être rallumé. Se déconnecter, redémarrer
et éteindre demandent d’abord à chaque fenêtre de se fermer, pour qu’un programme avec du travail
non enregistré puisse poser la question ; une fenêtre qui ne se ferme pas bloque tout et est mise
au premier plan.

Les Réglages du shell règlent aussi ce que seul un compositeur Wayland peut régler : toucher pour cliquer,
défilement naturel, vitesse du pointeur et boutons pour gaucher (via libinput),
la disposition du clavier, une deuxième disposition et les touches pour y passer, et la répétition
des touches -- appliqués aussitôt à ce qui est branché.

Ce que le bureau dessine est aussi un réglage, Graphismes : Ultra (la pièce tracée
plus finement, et plus large là où un GPU le peut, et rien de dessiné plus grossièrement pendant le mouvement),
Élevé (tel que conçu, par défaut), Moyen, Bas,
et 2D de secours -- pour une machine sans GPU ou une machine virtuelle qui dessine
sur son CPU : pas d’ombres, rien qui s’estompe, se floute ou bouge, rien en lancer de rayons
pendant le mouvement, et la pièce tracée une fois, petite et simple. Sur deux cœurs de CPU
sans GPU, le premier démarrage passe de près de dix minutes à environ un quart
de minute, et une image de 2 ms à 0,5 ms. L’installateur jette un coup d’œil rapide
à la machine (`desk-index --suggest` : le graphisme, ou le processeur, pendant une
ou deux secondes, les threads et la mémoire, et le temps que met le processeur
à dessiner une feuille de papier qui se plie) et choisit le niveau qui lui convient, comme valeur par
défaut de la machine (`/etc/xdg/desk/shell.conf`) ; le choix propre de chaque utilisateur l’emporte.

Là où l’écran est dessiné par le processeur -- pas de GPU, une machine virtuelle sans
3D, un GPU sans son pilote -- le bureau tourne en 2D de secours à moins que vous ne choisissiez
un niveau vous-même, et il le dit : une lettre dans la boîte aux lettres (vérifiez les pilotes
graphiques, ou les réglages de la machine virtuelle) et une ligne en rouge à côté de Graphismes
dans les Réglages du shell. Le 2D de secours est le même bureau avec ses effets désactivés, pas un
second, sa pièce tracée à un échantillon par pixel puis adoucie ; ce qu’on y lit
-- texte, chiffres, boutons, aiguilles -- est dessiné à la résolution propre de l’écran
à tous les niveaux, seule la pièce étant aussi petite que le niveau. Et un premier
démarrage, qui trace la pièce à partir de rien, laisse une lettre au milieu du
bureau disant que cela peut prendre une minute ou deux, davantage sur certaines machines, et que
le bureau est utilisable pendant ce temps.

Il est fait pour rester léger sur les vieilles machines. Mesuré sur une machine bridée à
environ l’allure d’un portable de 2010 (un quart de cœur sur chacun de deux cœurs, 2 Go, pas de
GPU pour la pièce) : une connexion ultérieure montre le bureau en moins d’une demi-seconde et
a la lumière allumée en 1,4 s ; la toute première, qui doit tracer la pièce
sur le processeur, montre un premier aspect adouci et la lumière en sept
secondes au lieu d’une minute et demie dans le noir ; plier une feuille coûte
5 ms par image en Bas. La pièce tracée est conservée d’une mise à jour à l’autre, et le papier en
mouvement est dessiné plus finement ou plus grossièrement selon le niveau (entier en Élevé, moitié en Bas).

Les programmes sur le bureau sont habillés pour lui aussi : les icônes propres de DEsk, dessinées pour ressembler
aux vrais objets posés sur le bureau, comme iOS 6 les dessinait -- des chemises
cartonnées avec des papiers dedans, une page tapée au coin corné, une
lettre signée à l’encre bleue, un registre, des diapositives dans leurs cadres, des photos instantanées,
un disque qui glisse hors de sa pochette, un clap de cinéma, un carton scotché pour une
archive, un paquet de cartes perforées pour un programme, un bloc de caractères en bois pour une
police, une corbeille en grillage à travers laquelle on voit, un globe en laiton pour le réseau, un
disque dans son boîtier en aluminium -- avec le grain du papier, du carton, du bois et du
métal brossé et les ombres qu’ils projettent ; et un thème GTK de papier, d’encre et de
laiton, pour GTK 3 et GTK 4 (celui de GTK 4 par VKOWinHecker201). Ils sont réglés
dans une couche dconf propre à DEsk par-dessus celle de l’utilisateur, si bien qu’un autre bureau sur la
même machine garde son apparence.

Les programmes faits avec libadwaita (la plupart de ceux de GNOME, comme Files et
Calculator) ne suivent pas les thèmes GTK. Pour les mettre eux aussi sur du papier, ajoutez cette
ligne à `~/.config/gtk-4.0/gtk.css` (elle s’applique alors dans tous les bureaux que vous
utilisez ; supprimez la ligne pour revenir en arrière, et si DEsk a été installé avec un autre
`--prefix`, le chemin se trouve sous celui-ci) :

    @import url("file:///usr/local/share/themes/DEsk/gtk-4.0/paper.css");

Quand quelque chose se bloque sur le bureau : Ctrl+Alt+Del deux fois range tout ce qui
appartient au bureau lui-même et redessine tout (les fenêtres restent comme elles sont) ;
trois fois, cela déconnecte. `desk-ctl reset` et `desk-ctl logout` font de même depuis
un terminal ou un autre VT.

### L’Indice d’expérience DEsk

`desk-index` note la machine sur ce que le bureau lui demande, comme le faisait
l’indice de performance Windows : processeur, mémoire, graphisme 2D (le dessin
propre du bureau), graphisme 3D (le shader de la pièce, comparé au CPU) et
disque, chacun de 1,0 à 9,9, sur des cadrans cerclés de laiton ; la note de base est la plus basse.
`desk-index --text` affiche la même chose dans un terminal.

## Configuration requise

Le plus simple est l’installateur de votre distribution (ci-dessous), qui
apporte tout. Pour compiler vous-même :

- wlroots 0.18 (Debian 13 l’a, Fedora 43 et suivantes sous le nom `wlroots0.18`, openSUSE
  Tumbleweed sous le nom `wlroots-0_18` ;
  Ubuntu 24.04 a la 0.17, Ubuntu 26.04 seulement la 0.19 et Arch seulement la 0.20, donc les
  installateurs compilent la 0.18.3 depuis sa version publiée dans `/opt/desk-wlroots`, utilisée par
  DEsk seul via son chemin d’exécution)
- wayland, wayland-protocols, xkbcommon, cairo, pixman, fontconfig, libdrm, PAM
- libsystemd (facultatif) : le démon de notifications et la barre système.
  Compilez avec `-Dpost=disabled` pour les laisser de côté.
- libpulse (facultatif) : les sons du bureau (`-Dsound=disabled`)
- libinput (facultatif) : les réglages du pavé tactile et de la souris
- EGL, GLES, gbm (facultatif) : le lancer de rayons de la pièce sur le GPU. Sans eux,
  c’est le CPU qui s’en charge.
- Xwayland et xcb (facultatif) : les applications X11 seulement.
- Polices : les URW base 35 (`fonts-urw-base35`) et Noto CJK
  (`fonts-noto-cjk`) ; `fonts-klee` pour le bloc-notes.
- À l’exécution : `grim` pour les captures d’écran, `ffmpeg` pour les films, `curl` pour la météo à la porte.

### Minimum et recommandé

Mesuré avec le CPU, le GPU et la mémoire réduits (`systemd-run` avec CPUQuota et
MemoryMax, `taskset` ; imbriqué, 1440x900, les mêmes gestes de la main à chaque essai).
Une fois la pièce tracée, même un seul cœur sans GPU n’a perdu aucune image ; une
image coûte environ 2 ms. Seule la première connexion trace la pièce : 6-9 s avec un
GPU, quelques minutes sans, car la pièce est assemblée à partir d’images faites à
l’avance (ensuite, elle est en cache).

| | minimum | recommandé |
| --- | --- | --- |
| CPU | 2 cœurs x86-64 (1 fonctionne) | 4 cœurs ou plus |
| mémoire | 4 Go (DEsk lui-même environ 370 Mo sans GPU, 530-700 Mo avec, jusqu’à environ 900 Mo en Ultra en 1920x1080) | 8 Go ou plus |
| GPU | aucun n’est nécessaire (une longue première connexion) | OpenGL ES 3.0 avec GBM (Mesa Intel, AMD, Nouveau ; le SVGA3D de VMware) |
| écran | 800x600 (toute la pièce rétrécit ; les petites étiquettes deviennent très petites) | 1366x768 ou plus (1440x900 est la taille pour laquelle il a été conçu) |
| disque | environ 1,5 Go (`--bare` ; `--no-apps` ajoute ce qu’ouvrent les Réglages du shell) | 2,5-3 Go avec l’ensemble complet |
| système | Debian 13, Ubuntu 24.04 / 26.04 LTS, Arch Linux, Fedora 43 / 44, openSUSE Tumbleweed | les mêmes |

La mémoire est ce que DEsk lui-même occupait après 10-40 minutes d’utilisation (imbriqué,
l’écran composé sur le CPU ; 2026-12-02). Elle se stabilise en quelques
minutes et y reste.

<a id="build"></a>
## Compilation

```sh
meson setup build
meson compile -C build
```

<a id="run"></a>
## Lancement

Dans votre session actuelle, en tant que fenêtre :

```sh
./build/desk -s foot
```

Comme session à part entière, choisie depuis l’écran de connexion (GDM, SDDM, LightDM,
Plasma Login Manager), utilisez l’installateur de votre système
([Installation](#install)). Les cinq acceptent les mêmes options :

```sh
sudo sh scripts/install_debian.sh              # or install_ubuntu.sh, install_arch.sh, install_fedora.sh, install_opensuse.sh
sudo sh scripts/install_debian.sh --no-apps    # DEsk, what it needs and what Shell Settings opens
sudo sh scripts/install_debian.sh --bare       # DEsk and what it needs, no programs (containers)
sudo sh scripts/install_debian.sh --prefix /opt/desk
sudo sh scripts/install_debian.sh --no-boot-screen   # leave the computer's start as it is
```

`sh scripts/install_session.sh` choisit tout seul le bon et garde ce
qu’il dit dans `~/.local/state/desk/install.log`. Chaque installateur fait la même chose
(les dérivées comme Mint, Pop!_OS, EndeavourOS, Manjaro, CachyOS et Nobara sont reconnues) :
paquets, une compilation release dans `build-install`, le fichier PAM, l’entrée de connexion,
l’écran de démarrage de DEsk, et la suppression de ce que l’ancien nom, DeskWM, a laissé
(après avoir demandé). L’écran de démarrage est un thème Plymouth, `desk-clock` : l’horloge
du bureau qui compte dans le noir pendant que l’ordinateur démarre. Là où Plymouth montre déjà
le démarrage, il bascule dessus la première fois (`--no-boot-screen` ne fait que le déposer
là).
Chaque programme qu’ouvre l’onglet Système des Réglages du shell est installé, avec `--no-apps` ou
non, et à la fin `desk-settings --check` liste ce qu’ouvre chaque ligne (ou
quel paquet l’apporterait).
Sur les autres distributions, installez la configuration requise et lancez `scripts/install.sh`.
Ou, depuis un TTY : `desk-session`.

Pour mettre à jour, récupérez la nouvelle copie et relancez l’installateur de la même
façon (« this updates it », dit-il) : ce qui est installé est remplacé, la dernière compilation
est réutilisée (ou refaite quand elle ne peut pas l’être), et vos réglages et la pièce
tracée restent. Tout ce que dit l’installateur est aussi gardé dans
`~/.local/state/desk/install.log` (celui de la dernière exécution) -- la chose à regarder, ou à
envoyer, s’il s’arrête en cours de route. Une copie faite pour être transmise contient SHA256SUMS,
et l’installateur vérifie chaque fichier d’après lui avant de compiler : une copie abîmée
en chemin dit quels fichiers sont faux et s’arrête (copiez-la de nouveau ; si une copie neuve
est abîmée aussi, soupçonnez la mémoire ou le disque de la machine -- memtest86+). Une locale
japonaise reçoit le convertisseur Mozc parmi les programmes proposés ; IBus lui-même est
installé pour tout le monde, mais ne tourne que pour les langues tapées via une méthode
de saisie, ou quand une méthode est configurée.

Le premier démarrage à une nouvelle taille d’écran passe un petit moment à tracer la
pièce en lancer de rayons, sur le GPU qui dessine l’écran : le bureau d’abord, puis la bibliothèque,
le Panneau de commandes et la boîte aux lettres, chacun accessible dès que son
image est prête, et enfin les films des mouvements de caméra vers eux (tant qu’un film n’est pas
prêt, le passage à sa vue est une coupe). Chaque partie est mise en cache dès qu’elle est faite, si bien qu’un
premier démarrage interrompu reprend là où il s’est arrêté. Ce que DEsk dit pendant qu’il tourne est
gardé dans `~/.local/state/desk/session.log` (la session précédente dans
`session.log.old`) ; ses lignes `desk: room:` disent sur quoi la pièce a été tracée
et combien de temps chaque partie a pris -- la chose à envoyer si un démarrage est lent. Un GPU
est essayé une fois, dans un processus enfant, avant que la pièce y soit tracée ; un GPU qui
échoue dit pourquoi (`failed its trial: ...`), et le processeur trace la pièce
à la place -- en qualité Élevé même si Ultra est choisi, Ultra étant
réservé à un GPU.

## Touches

| Touche | |
| --- | --- |
| `Super+Enter` | terminal |
| `Super+Q` / `Alt+F4` | fermer la fenêtre active |
| `Super+M` | plier / déplier la feuille active |
| `Super+D` | ouvrir / fermer le tiroir |
| `Super+A` | lever les yeux vers la bibliothèque |
| `Super` (seule) | la même chose que `Super+A`, quand elle est enfoncée puis relâchée sans autre touche, clic ou molette entre-temps (pas tenue plus d’une seconde et demie, ni pendant qu’une fenêtre a demandé toutes les touches, ni à la porte d’entrée, ni pendant qu’on tape dans quelque chose sur le bureau). CLAVIER ET POINTEUR, dans les Réglages du shell, la désactive |
| `Super` tenue un instant | la carte des touches : les touches du bureau telles que shell.conf les définit, les vôtres aussi, imprimées sur une carte ; relâchez et elle redescend |
| `Super+C` | le Panneau de commandes |
| `Super+N` | la boîte aux lettres |
| `Super+G` | l’espace de jeu ; en jeu, retour au mur, et la même touche pour y revenir (le bouton d’accueil d’une manette aussi) |
| `Super+F` | la fenêtre active sur tout l’écran, et retour (jeux) |
| `Super+Left` / `Super+Right` | la fenêtre active sur la moitié gauche / droite de son écran ; la même touche à nouveau la remet en place (ou lâchez une fenêtre au bord gauche ou droit de l’écran) |
| `Alt+Tab` (Alt tenue) | toutes les fenêtres étalées sur le bureau, les pliées aussi, chacune étiquetée avec l’icône et le nom de son programme ; `Tab` et `Shift+Tab` en font le tour, de la plus récemment utilisée à la plus ancienne, les flèches vont à la suivante dans ce sens, ou pointez-en une. Relâchez Alt (ou `Enter`, ou cliquez) pour y aller, `Esc` (ou cliquez sur le bureau) pour les remettre en place. Un `Alt+Tab` rapide revient à la fenêtre précédente, sans les étaler |
| `Super+Tab` / `Alt+F1` | passer d’une fenêtre à l’autre (une fenêtre en plein écran revient d’abord à sa feuille) ; les pliées, sur le bureau ou dans le tiroir, sont dépliées quand vient leur tour |
| `Esc` | retour au bureau |
| touches de luminosité | le rétroéclairage de l’écran (ou, s’il n’y en a pas, la lampe) |
| touches de volume, de sourdine et multimédia | le mélangeur et le lecteur en cours de lecture (comme la page MUSIQUE de l’horloge) |
| `Print` | un appareil photo porté à l’œil, l’écran figé tel qu’il était et vu à travers son viseur -- l’écran un peu plus petit dans le noir, son bord en verre, l’affichage vert du viseur dessous : tirez une zone et la lumière tombe dessus, relâchez pour l’obturateur. L’appareil au pied de l’écran a une molette de mode (une zone, une fenêtre, un écran : pointez-en un et cliquez), un retardateur (2 ou 10 secondes, l’écran est à vous pendant ce temps) et un levier d’alimentation pour le poser. `Enter` ou la barre d’espace est son déclencheur ; `Esc` ou le bouton droit abandonne |
| `Shift+Print` | un film : l’appareil porté à l’œil avec une cassette dedans (cliquez sur la fente au dos pour en mettre une ou la retirer). Son déclencheur lance l’enregistrement de la zone, de la fenêtre ou de l’écran, son compris, l’horloge montrant depuis combien de temps il tourne ; Print à nouveau, ou un clic sur le cadran de l’horloge, l’arrête. Un .mp4 dans Videos/Screencasts |
| `Ctrl+Print` / `Alt+Print` | capture de tout l’écran / de la fenêtre de devant. Pendant qu’un film se fait, n’importe quel Print l’arrête |
| `Super+Shift+S` | la même chose que `Print` : l’appareil photo porté à l’œil (la touche qu’utilisent d’autres bureaux pour une partie de l’écran) |
| `Super+L` | verrouiller l’écran : la porte d’entrée ; tapez le mot de passe, Enter (ou cliquez sur la clé) |
| `Super+1` ... `Super+4`, `Super+Ctrl+Left` / `Right` | un autre bureau : la rangée de bureaux glisse avec tout leur papier, tandis que le Panneau de commandes, l’horloge, la boîte aux lettres et la plaque TOUTES LES APPS restent où ils sont (ou cliquez sur son onglet de cuir au bord gauche de l’écran, ou balayez trois doigts sur le bureau nu) |
| `Super+Shift+Ctrl+Left` / `Right` | la fenêtre de devant portée au bureau précédent ou suivant, et vous avec : elle reste où elle est pendant que les bureaux défilent dessous (ou lâchez une fenêtre sur un onglet : elle y va, et vous restez) |
| `Super+Esc` / `Alt+Esc` | se déconnecter (en demandant d’abord aux fenêtres de se fermer) |

Les touches du bureau peuvent être changées dans `shell.conf` : `shortcut.<action> = <keys>`,
comme `shortcut.terminal = Ctrl+Alt+t` (`none` pour aucune touche). Les actions et la façon d’écrire
les touches sont dans docs/CONFIGURATION.md, sous « The desk's keys ». La
touche d’un raccourci n’atteint aucune fenêtre, ni à l’appui ni au relâchement (ses modificateurs, si).

Des touches à vous lancent des programmes : `launch.<keys> = <program>` dans `shell.conf`,
un id de fichier desktop ou une ligne de commande (docs/CONFIGURATION.md, « Your own keys
for programs »).

### Ce que fait Ctrl

| Où | Touches | |
| --- | --- | --- |
| la calculatrice sur le bureau | `Ctrl` + molette | plus grande / plus petite, d’un dixième par cran (ou tirez son coin) |
| en tapant sur la calculatrice | `Ctrl+C` / `Ctrl+V` | copier le nombre affiché / coller un nombre |
| un tirage sous le sous-main transparent (son coin relevé d’abord) | `Ctrl` + molette | plus grand / plus petit, de 6 % par cran ; la molette seule le tourne de 3 degrés par cran |
| la même chose, sur un écran tactile | un deuxième doigt près de celui qui tient le tirage | écartés ou rapprochés, plus grand ou plus petit ; tournés, le tirage tourne |
| partout | `Ctrl+Print` | une capture de tout l’écran (`Alt+Print` : la fenêtre de devant) |
| le bloc-notes | `Ctrl+N` / `Ctrl+Home`, `Ctrl+End` | une feuille vierge / la première, la dernière |
| le carnet | `Ctrl+N` / `Ctrl+PageUp`, `Ctrl+PageDown` | une nouvelle page / tourner les pages |
| le carnet | `Ctrl+S` / `Ctrl+Shift+S` / `Ctrl+O` / `Ctrl+E` | enregistrer / enregistrer sous / ouvrir / un PDF |
| le carnet | `Ctrl+Z` / `Ctrl+Y` (`Ctrl+Shift+Z`) | annuler / rétablir (ce qui a été tapé et ce qui a été écrit, dans un seul ordre) |
| le carnet | `Ctrl+F` / `Ctrl+H` / `Ctrl+G` (`Ctrl+Shift+G`) | rechercher / remplacer / rechercher le suivant (le précédent) |
| le carnet | `Ctrl+T` / `Ctrl++`, `Ctrl+-`, `Ctrl+0` | lettres de machine à écrire ou écriture manuscrite / lettres plus grandes, plus petites, comme avant |
| le carnet | `Ctrl+W` / `Ctrl+Q` | fermer / tout fermer |
| la porte d’entrée | `Ctrl+U` | effacer le mot de passe tapé |
| partout | `Ctrl+Alt+Del` deux fois / trois fois | le bureau remis en ordre / se déconnecter |
| une session de connexion | `Ctrl+Alt+F1`..`F12` | changer de VT |

<a id="reporting-a-problem"></a>
## Signaler un problème

Le plus rapide : lancez ceci dans un terminal (n’importe quel bureau, ou une console -- DEsk
n’a pas besoin de démarrer), et joignez le fichier qu’il écrit, `~/desk-report.txt` :

```sh
desk-report
```

Il rassemble la version de DEsk, votre Linux, vos cartes graphiques avec leurs
pilotes et les écrans qui y sont branchés, le journal de la dernière session et
si DEsk a planté, en retirant votre nom d’utilisateur, votre dossier personnel, le nom de la machine et
les adresses réseau. Relisez-le avant de l’envoyer. Dites aussi
ce que vous avez fait et ce qui s’est passé.

Sans lui (un DEsk plus ancien, ou non installé), joignez à la main :

- `~/.local/state/desk/session.log` (et `session.log.old` si le problème a eu lieu
  dans la session précédente) -- ce que DEsk a dit pendant qu’il tournait ;
- si l’installateur s’est arrêté, ses dernières lignes dans le terminal (ou
  `~/.local/state/desk/install.log` quand il a été lancé via
  `install_session.sh`).

Les deux sont du texte brut ; parcourez-les avant de les envoyer. Si le bureau est bloqué,
`desk-ctl reset` depuis un terminal (ou un autre VT) redessine tout
sans fermer vos fenêtres.

## Comment il a été fait

DEsk a été construit avec l’aide de l’IA. Une grande partie du code et de la documentation
a été écrite par Claude (le modèle d’IA d’Anthropic) sous la direction de l’auteur :
l’auteur a décidé ce que DEsk devait être et à quoi il devait ressembler, l’a testé sur
de vraies machines, et a relu ce qui y est entré. Les rapports et les correctifs sont
tout de même les bienvenus.

## Licence

[MIT](LICENSE)
