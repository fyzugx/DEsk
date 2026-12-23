[English](README.md) | [日本語](README.ja.md) | [中文](README.zh.md) | [한국어](README.ko.md) | [Español](README.es.md) | [Français](README.fr.md) | **Deutsch**

*Dies ist eine Übersetzung der englischen README; wo die beiden voneinander abweichen, gilt die englische.*

# DEsk

**v0.3 (BETA)** -- der Schreibtisch nach deinem Geschmack und ein Ort zum Spielen: ein Spielbereich neben dem Bücherregal, in dem deine Spiele wie Spiele in ihrer Schachtel unter einem Fernseher stehen; mehr als ein Schreibtisch; ein Bauplan, um umzustellen, was hinten steht, und um das Bedienfeld, die Uhr und das Bücherregal auf deine Art zusammenzusetzen, mit einer Auswahl an Lampe, Schreibtisch und Haustür; mehr an der Ecke eines Fensters; Shell-Einstellungen, die mit einer Übersichtsseite beginnen; und ein Brief im Briefkasten, wenn es ein neueres DEsk gibt. v0.2 brachte einen Taschenrechner, ein Notizbuch, Print als Kamera, Bild-im-Bild als altes Handy, Touch und einen Stift sowie das Bedienfeld in vier Teilen. Siehe [RELEASE-NOTES.md](RELEASE-NOTES.md).

Homepage: https://fyzugx.github.io/DEsk/ -- die Höhepunkte, ein Schreibtisch, den du im Browser ausprobieren kannst, die Installationsschritte und eine FAQ.

Ich habe einen Discord-Server eingerichtet!
Dort kannst du auch Fehler melden und Ideen für neue Funktionen einreichen!
Link: https://discord.gg/bscPSCsram

> **DEsk** ist **D**esktop **E**nvironment und **desk** (Schreibtisch) in einem Wort -- ein
> Name, der aus der Reddit-Community kam. Früher hieß es DeskWM:
> Die Befehle heißen jetzt `desk`, `desk-session`, `desk-settings` und so weiter, und
> was für DeskWM eingerichtet war (seine Einstellungen, seine Daten, `DESKWM_*`-Variablen),
> wird von selbst übernommen.

Ein Wayland-Desktop für Linux in realistischem Skeuomorphismus -- der Art, die iOS 6
hatte, bei der alles auf dem Bildschirm so gezeichnet ist, dass es wie das echte Ding aussieht.
Hier ist der Desktop ein Schreibtisch.

Fenster sind Papierbögen auf einem Schreibtisch aus Nussbaum. Das Dock ist eine Schublade, deine
Apps sind in Ringordnern in einem Bücherregal hinter dem Schreibtisch abgelegt, Benachrichtigungen
kommen in einem Briefkasten an, und die Bedienelemente des Systems sind ein Pult, das hinten
in den Schreibtisch eingebaut ist. Der Raum wird per Raytracing berechnet, und eine einzige Schreibtischlampe beleuchtet ihn ganz.

![Der Schreibtisch: zwei Programme auf Papier, die Uhr, das Bedienfeld hinten links und der Briefkasten hinten rechts](docs/screenshots/desk.jpg)

> **Stand: Beta.** DEsk wird auf den Rechnern seines Autors täglich benutzt und wurde
> sorgfältig geprüft (siehe [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md),
> Abschnitt 9), aber es ist noch früh: Rechne mit Ecken und Kanten und damit,
> dass sich Dinge ändern. Deine Einstellungen und Daten werden mitgenommen.

<a id="install"></a>
## Installation

Lade die neueste Version von der
[Releases-Seite](https://github.com/fyzugx/DEsk/releases) herunter und entpacke sie (oder
klone dieses Repository). Führe dann in ihrem Ordner die Zeile für dein System aus:

**Debian 13**

```sh
sudo sh scripts/install_debian.sh
```

**Ubuntu 24.04 / 26.04** (und Linux Mint, Pop!_OS)

```sh
sudo sh scripts/install_ubuntu.sh
```

**Arch Linux** (und EndeavourOS, Manjaro, CachyOS)

```sh
sudo sh scripts/install_arch.sh
```

**Fedora 43 / 44** (und Nobara)

```sh
sudo sh scripts/install_fedora.sh
```

**openSUSE Tumbleweed** (und Slowroll)

```sh
sudo sh scripts/install_opensuse.sh
```

Melde dich dann ab und wähle **DEsk** auf dem Anmeldebildschirm.

**NixOS**: Ein von der Community gepflegter Flake liegt in `packaging/nix`; seine README
erklärt, wie du ihn deinem System hinzufügst.

- Es zeigt, was es installieren wird, und fragt vorher. `--yes` nimmt die vorgeschlagenen
  Antworten; `--no-apps` installiert DEsk ohne die empfohlenen Programme.
- Die erste Anmeldung zeichnet den Raum einmal: ein paar Sekunden mit einer GPU, länger
  ohne. Danach startet es sofort.
- Zum Aktualisieren holst du die neue Version und führst dieselbe Zeile noch einmal aus. Deine Einstellungen
  bleiben erhalten.
  Ein DEsk, das mit seinem Installer eingerichtet wurde, bekommt außerdem einen Brief in den Briefkasten, wenn eine
  neuere Version erschienen ist: **Update** auf der Rückseite seiner Ecke öffnet ein Terminal,
  das sie aus DEsks Releases auf GitHub holt, ihre SHA-256 prüft (dass sie
  vollständig angekommen ist) und ihren Installer mit den Optionen ausführt, die du verwendet hast (nach dem Passwort
  wird dort gefragt). Die Shell-Einstellungen (Shell Settings) haben auch **Jetzt nach einem neueren DEsk suchen** und
  **Update**, und ihr „Mir sagen, wenn es ein neueres DEsk gibt“ schaltet die tägliche
  Nachschau aus; nur die Liste der Versionen wird von github.com gelesen.
- Etwas ist schiefgegangen? Siehe [Ein Problem melden](#reporting-a-problem).

### Deinstallieren

Melde dich von DEsk ab und führe von einem anderen Desktop (oder einer Textkonsole) aus, im
Ordner, aus dem du es installiert hast, Folgendes aus:

```sh
sudo sh scripts/uninstall.sh
```

Es zeigt, was es entfernen wird, und fragt vorher: DEsks Programme und Dateien,
„DEsk“ auf dem Anmeldebildschirm, seine Einstellungen für den ganzen Rechner
(`/etc/xdg/desk`) und das wlroots, das der Installer dafür gebaut hat
(`/opt/desk-wlroots`, unter Ubuntu, Arch und manchen Fedoras; `--keep-wlroots`
lässt es stehen). Die Pakete, die der Installer aus deiner Distribution geholt hat, bleiben,
da andere Programme sie nutzen können, und ebenso alles, was dir gehört: Um
auch das zu entfernen: `rm -rf ~/.config/desk ~/.local/share/desk
~/.local/state/desk ~/.cache/desk`.

Weitere Optionen, das Bauen von Hand und DEsk in einem Fenster laufen zu lassen, stehen unter
[Bauen](#build) und [Ausführen](#run).

## Was auf dem Schreibtisch liegt

Nichts hier ist ein Symbol für ein Ding auf einem Schreibtisch. Wie im realistischen
Skeuomorphismus von iOS 6 ist jedes so gezeichnet, dass es wie das echte Ding aussieht, das dort
abgelegt ist -- sein Material, das Licht darauf, sein Schatten und die Spuren des Gebrauchs.

- **Fenster sind Papier.** Jedes Fenster liegt auf einem cremefarbenen Bogen mit echter Faser,
  Dicke und einem Eselsohr an der Ecke. Halte den Zeiger auf die Ecke, und sie
  hebt sich und zeigt, was auf der Rückseite gedruckt ist: **Falten** (minimieren: gefaltet
  wie ein Brief und auf dem Schreibtisch gelassen, unter den Fenstern, so wie hingelegtes Papier
  liegt), **Entfalten / Zurückfalten** (maximieren und wiederherstellen) und **Wegwerfen** (schließen:
  zu einer Kugel zerknüllt und weggeworfen).
  Ziehst du an einem Rand, kommt mehr Papier hinter dem Bogen hervor.
  Darunter auf der Rückseite der Ecke: **Briefbeschwerer** (der Bogen bleibt
  über den anderen), **Transparentpapier** (man sieht hindurch), **Favorit** (in
  die Favoriten des Bücherregals) und **Fotokopieren** (was darauf ist, gespeichert und in
  der Zwischenablage). „Fensterecken“ in den Shell-Einstellungen wählt, wie die Ecke
  aussieht: Eingerollt, über den Bogen zurückgerollt, wie ab Werk; Einfach, die Zeichen im
  Kopf des Bogens; oder Klassisch, wie in v0.1. Das erste Fenster eines Programms erscheint dort,
  wo sein letztes geschlossen wurde.
- **Die Schublade ist das Dock.** Zieh am Messinggriff (oder drück `Super+D`).
  Liegt ein Fenster über dem Griff? Klick auf seinen unteren Rand, und es hebt sich vom
  Griff; klick noch einmal, um es wieder hinzulegen.
  Sie enthält die Dinge, die du hineinlegst: jede App oder ein gefaltetes Fenster. Ab
  Werk enthält sie DEsks Standardprogramme (siehe unten) und einen Schraubendreher, der
  die Shell-Einstellungen öffnet.
- **Das Bücherregal enthält deine Apps** (`Super+A` oder das Schild ALLE APPS).
  Jede Kategorie ist ein Ringordner, dessen Blätter sich von einem einzigen Ring aus auffächern.
  Nimm ein Blatt, und es wird zum Schreibtisch hinuntergetragen, wo sich das Fenster der App
  darauf öffnet. Am Ende der Reihe steht ein **Registerbuch ALLE APPS**:
  jedes Programm von A bis Z, mit Daumenregister und einer Zeile oben auf der
  Seite zum Hineintippen (Eingabemethoden über IBus funktionieren).
- **Der Spielbereich** ist an der Wand rechts vom Bücherregal (das Schild SPIELE
  unter der Uhr oder `Super+G`): ein Fernseher und darunter ein niedriges Regal, in dem
  deine Spiele wie Spiele in ihrer Schachtel stehen -- die der Spiele-Launcher, die du hast,
  und jedes Programm, das du dort hinstellst. Nimm eine Hülle heraus, und sie öffnet sich wie ein Buch
  (wie lange du gespielt hast, eine eigene Notiz); bring ihre Disc zur
  Konsole, und du gehst in den Fernseher hinein, das Spiel auf dem ganzen Bildschirm, während der
  Schreibtisch dahinter ruht. Die Super-Taste allein bringt dich wieder heraus, und ein Klick auf
  den Fernseher bringt dich wieder hinein. SPIELE in den Shell-Einstellungen stellt den Fernseher, die anderen Bildschirme,
  Tearing und variable Bildwiederholrate sowie eine Push-to-Talk-Taste ein.
- **Der Briefkasten ist die Benachrichtigungszentrale** (`Super+N`). Briefe zeigen den
  Absender und den Betreff, und ein herausgenommener Brief liegt auf dem Schreibtisch, wo du
  ihn überallhin tragen oder anklicken kannst, um ihn wegzulegen.
  An der Ecke eines Briefes öffnet „Lesen“ ihn vor dem Kasten, und bei zwei
  oder mehr wirft „Alle wegwerfen“ sie alle weg; häng die Karte BITTE NICHT STÖREN an
  den Kasten, und Briefe kommen ohne einen Laut an. Wenn es ein neueres DEsk gibt, sagt
  es ein Brief, und sein Update führt den Installer für dich aus (einmal am Tag liest DEsk
  die Liste seiner Versionen von github.com und sendet nichts; die Shell-Einstellungen
  schalten es aus).
- **Das Bedienfeld** (`Super+C`) ist eine Maschine aus der Röhrenzeit, eingebaut in die
  Rückseite des Schreibtischs: echte Messinstrumente, ein Lautstärkeknopf, Hebel für Netzwerk und
  Bluetooth, ein Schieberegler für die Lampe des Raums und einer für die eigene
  Hintergrundbeleuchtung des Bildschirms (am Laptop über logind; die Helligkeitstasten funktionieren auch),
  ein Schlüssel, um die Netzschalter zu entsperren, und der Infobereich als Papierstreifen
  darunter (mehr als hineinpassen, und das Mausrad schiebt die Reihe weiter).
- **Ein Tischkalender, ein Notizblock und eine Uhr** stehen auf dem Regal. Der
  Kalender hat ein Notizbuch für Pläne und Aufgaben, und Notizen werden abgezogen und
  auf den Tag geklebt. Der Notizblock wird genauso heruntergenommen und beschrieben
  (auch dort funktioniert IBus); seine Blätter schlagen über die Drahtbindung um. Die Uhr
  zeigt die Sekunden klein neben den Minuten, unter zwei Lämpchen, die nur leuchten,
  solange eine Kamera oder ein Mikrofon benutzt wird.
  Unter den Seiten, die die Tasten der Uhr zeigen können, ist ein WECKER, und ein Tag im
  Notizbuch des Kalenders kann mehr als fünf Aufgaben aufnehmen.
- **Die Haustür steht draußen in der echten Welt.** Die Tür des Sperrbildschirms hat
  das Licht der Stunde -- die Sonne, berechnet aus der Stadt deiner Zeitzone, die
  Verandalampe, die in der Dämmerung angeht -- und, wenn du es open-meteo.com nach
  dem Wetter dieser Stadt fragen lässt (nur ihr Breiten- und Längengrad werden gesendet), das
  Wetter: Regen, der die Ziegel dunkler färbt und an der Lampe vorbeistreift, Schnee, der sich
  auf alles legt, was nach oben zeigt, Nebel, Blitze. Und an bestimmten Tagen des
  Jahres haben die Tür und die Uhr etwas mehr für dich -- dafür gibt es keine
  Einstellung; was es ist, siehst du an dem Tag (gib den Shell-Einstellungen
  deinen Geburtstag, und das ist einer davon). Esc beendet es.
- **Licht.** Der Raum (Schreibtisch, Regal, Bedienfeld, Briefkasten) wird per Raytracing auf der
  GPU (GLES 3) berechnet, mit einem CPU-Tracer als Rückfall, und je Bildschirmgröße
  zwischengespeichert. Alles, was darüber gezeichnet wird, wird von derselben Lampe beleuchtet. Bei der Anmeldung
  beginnt der Raum dunkel, und die Lampe geht an, während der Raum entsteht, und die Uhr
  zählt in glühendem Rot, wie weit es ist.
- **Größen sind in Punkt.** Ein größerer Bildschirm ist ein größerer Schreibtisch, nicht größere
  Dinge.
- **Mehr als ein Bildschirm.** Der Schreibtisch ist auf einem Bildschirm; jeder andere zeigt
  mehr von den Brettern des Schreibtischs, die von ihm aus weiterlaufen, damit Fenster darauf liegen können. Ein
  neues Fenster erscheint auf dem Bildschirm, auf dem der Zeiger ist, Entfalten und Vollbild
  füllen den Bildschirm, auf dem das Fenster ist, ein dort gefaltetes Fenster liegt
  gefaltet vorne auf diesem Bildschirm, und nichts, was der eigene Bildschirm des
  Schreibtischs tut -- die Schublade, das Umdrehen zum Bücherregal --, verschiebt, was auf
  den anderen liegt, oder rückt es außer Reichweite. Ein entfernter Bildschirm legt seine
  Fenster auf einen, der übrig bleibt.
- **Mehr als ein Schreibtisch**, wenn du welche willst („Schreibtische“ in den Shell-Einstellungen): bis zu
  vier, nebeneinander, mit einem Lederreiter für jeden am linken Bildschirmrand.
  Ein Reiter, `Super+1` bis `4` oder drei Finger über den leeren Schreibtisch schieben die
  Reihe mit all ihrem Papier weiter, während das, was hinten steht, bleibt, wo es
  ist.
- **Das Touchpad ist eine Hand.** Drei Finger tun mit dem Fenster unter dem
  Zeiger, was eine Hand auf einem Touchscreen tut -- zur Seite geworfen, liegt es auf
  dieser Hälfte, nach unten faltet es sich, nach oben breiten sich die Fenster aus, zusammengezogen wird es
  weggeworfen --, und vier wenden sich zur Schublade, zum Bücherregal, zum
  Bedienfeld und zum Briefkasten. Das Zusammenziehen zweier Finger geht an die Programme, zum Zoomen.
- **Mach ihn zu deinem eigenen.** ANORDNUNG in den Shell-Einstellungen öffnet den Bauplan: den Schreibtisch,
  gezeichnet auf Bögen Blaupausenpapier, die darübergelegt sind. Trag das Bedienfeld,
  die Uhr oder den Briefkasten an den Platz eines anderen; setz das Bedienfeld
  zusammen (seinen Deckel, Schalter, Teile und Größen und eigene Knöpfe)
  und die Uhr (ihr Gehäuse, ihre Anzeige und Tasten); ordne und färbe die Ringordner
  und wähle, was auf dem unteren Fach des Bücherregals steht, Bilderrahmen mit
  deinen eigenen Fotos darunter; mach die Schublade länger oder tiefer. Unterschreib im
  Schriftfeld, und der Schreibtisch wird so gebaut. Die Shell-Einstellungen versetzen außerdem die
  Lampe (vorne rechts, vorne links oder in der Mitte), machen den Schreibtisch aus Holz, Metall,
  Kunststoff oder Stein und wählen die Haustür.
- **X11-Apps** laufen über Xwayland, und Fenster, die ihre eigenen Rahmen zeichnen,
  liegen ebenfalls auf Papier.
- **Die Bildschirmsperre ist die Haustür** (`Super+L` oder logind): Du gehst nachts
  auf sie zu, nah genug, um sie zu berühren, in 3D getraced mit ihren eigenen
  Lampen und weichen Schatten. Dein Bild und dein Name stehen auf dem Schild, das an
  ihr hängt, das Passwort gibst du an der Messingplatte ein, der Schlüssel steckt daneben; bei
  Return (oder einem Klick auf den Schlüssel) beugst du dich vor und drehst den Schlüssel. Wirst du hereingelassen,
  dreht er sich, die Tür schwingt auf, du gehst durch in den Raum und setzt dich
  an den Schreibtisch; wirst du abgewiesen, dreht er sich nicht. Sperren ist derselbe Ablauf
  rückwärts -- aus dem Raum, die Tür zu, der Schlüssel gedreht --, mit
  `Super+L` oder dem blauen Knopf SPERREN am Bedienfeld. Geprüft wird mit
  PAM, wie bei der Anmeldung.
- **Sieben Sprachen.** Alles, was DEsk selbst druckt, und die Namen der
  Programme gibt es auf Englisch, Japanisch, Chinesisch (vereinfacht), Koreanisch,
  Spanisch, Französisch oder Deutsch: in der Sprache der Locale oder mit `language = en | ja | zh |
  ko | es | fr | de` in `~/.config/desk/shell.conf` (oder in der App Shell-Einstellungen),
  und sie wechseln sofort. Der Kalender ist gedruckt wie einer, der dort verkauft wird,
  und Chinesisch und Koreanisch sind in ihrem eigenen Schnitt der CJK-Schriften gesetzt.

## Standardprogramme

DEsk ist dafür gedacht, als ganzer Desktop installiert zu werden, wie GNOME oder KDE, und wählt deshalb
für jede Aufgabe, die der Schreibtisch hat, ein Standardprogramm: ein Terminal, einen Webbrowser,
einen Dateimanager und einen Texteditor. Die Dinge in der Schublade und
`Super+Enter` öffnen sie. Für jede Aufgabe gilt das erste hiervon, das vorhanden ist:

1. `app.terminal`, `app.browser`, `app.files`, `app.editor` in `shell.conf`
   (eine `.desktop`-ID),
2. die Listen der Standardanwendungen in der Reihenfolge von freedesktop.org:
   `~/.config/desk-mimeapps.list` (nur DEsk), `~/.config/mimeapps.list`
   (was „Standardprogramme“ in den Shell-Einstellungen, xfce4-mime-settings, schreibt) und
   dieselben beiden in den Ordnern des Systems, zuletzt die
   mit DEsk installierte `desk-mimeapps.list` -- dieselben Antworten, die xdg-open
   und GIO geben,
3. der Standardsatz, klassische GTK-Programme zuerst: Xfce Terminal, Firefox
   ESR, Thunar, DEsks Notizbuch (dann MATE Terminal, Caja, Mousepad und so weiter),
4. jedes Programm, das unter der passenden Kategorie abgelegt ist.

## Ein Rundgang

| | |
| --- | --- |
| ![Die umgeschlagene Ecke eines Fensters, mit Falten, Entfalten und Wegwerfen auf ihrer Rückseite](docs/screenshots/corner.jpg) | ![Die unter dem Schreibtisch herausgezogene Schublade, mit ihren fünf Dingen auf grünem Filz](docs/screenshots/drawer.jpg) |
| Die Ecke jedes Fensters: Falten, Entfalten, Wegwerfen. | Die Schublade: das Dock. |
| ![Ein zu einem Päckchen gefaltetes Fenster, auf dem Schreibtisch liegen gelassen](docs/screenshots/folded.jpg) | ![Das Bücherregal: acht Ringordner, das Buch ALLE APPS, der Kalender, der Notizblock, die Uhr und der Briefkasten](docs/screenshots/bookcase.jpg) |
| Ein gefaltetes Fenster, das unter den anderen auf dem Schreibtisch liegt. | Das Bücherregal hinter dem Schreibtisch. |
| ![Das Buch ALLE APPS, aufgeschlagen bei A bis D](docs/screenshots/book.jpg) | ![Das Buch ALLE APPS bei der Suche nach „term“](docs/screenshots/book-search.jpg) |
| ALLE APPS, jedes Programm von A bis Z ... | ... und eine Zeile zum Hineintippen. |
| ![Das Bedienfeld: Messinstrumente, Hebel, der Lautstärkeknopf und die Netzschalter](docs/screenshots/control-panel.jpg) | ![Der Briefkasten, offen, mit Briefen darin](docs/screenshots/post-box.jpg) |
| Das Bedienfeld. | Der Briefkasten: Benachrichtigungen. |
| ![Der Tischkalender im Oktober, neben seinem Ringordner mit Haftnotizen](docs/screenshots/calendar.jpg) | ![Shell-Einstellungen, Reiter System: Jede Zeile nennt das Programm, das sie öffnet](docs/screenshots/shell-settings.jpg) |
| Der Tischkalender und seine Notizen. | Shell-Einstellungen. |

## Dokumentation

- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) -- wie DEsk gebaut ist: die
  Programme, der Compositor, der per Raytracing berechnete Raum, Threads, Dateien.
- [docs/MODDING.md](docs/MODDING.md) -- DEsk verändern: Wörter und Sprachen,
  Einstellungen, geliehene Programme, Klänge, der Raum, Dinge auf dem Schreibtisch.
- [docs/CONFIGURATION.md](docs/CONFIGURATION.md) -- jede Einstellung, Datei und
  Umgebungsvariable.
- [RELEASE-NOTES.md](RELEASE-NOTES.md) -- was in v0.3 und den Versionen davor steckt
  und was bekanntermaßen noch nicht funktioniert.

## Als Desktop

DEsk zeichnet den Schreibtisch; die Arbeit darauf wird mit freier Software erledigt, die
es schon gibt. Es erreicht Vollständigkeit durch Leihen und zieht eine feste Grenze
zwischen dem, was es selbst macht, und dem, was es leiht:

| | DEsk macht | beides: DEsk zeichnet es, etwas anderes erledigt die Arbeit | geliehen |
| --- | --- | --- | --- |
| was | was als der Raum gezeichnet und als seine Dinge gehandhabt wird; was nur der Compositor kann | | Programme, Einstellungsdialoge des Systems, Hilfsprogramme im Hintergrund |
| Beispiele | Fenster als Papier, die Schublade, das Bücherregal, die Uhr, das Bedienfeld, der Briefkasten, die Haustür, der Kalender und der Notizblock, der Taschenrechner, das Notizbuch (ein Texteditor); Tastatur, Zeiger und ihre Tasten (auch Lautstärke- und Medientasten), die Bildschirme und ihre Stromversorgung, das Merken ihrer Anordnung, der Leerlauf, die Sperre; die Shell-Einstellungen | Lautstärkeknopf und Stummschaltung (PipeWire/PulseAudio), Helligkeit (logind), Hebel für WLAN und Bluetooth, der Briefkasten (der Schreibtisch ist der Benachrichtigungsdienst), die Streifen des Infobereichs (die eigenen Einträge der Applets), die Seite MUSIK der Uhr (MPRIS), Bildschirmfotos (grim für den ganzen Bildschirm und das vordere Fenster; die Kamera von Print schneidet ihre eigenen aus den angehaltenen Bildschirmen), Filme (der Schreibtisch übergibt die Bilder des Bildschirms; ffmpeg macht den Film), die Eingabemethode (eine Brücke zu IBus) | Netzwerkverbindungen, Bluetooth-Geräte, Audiogeräte, Bildschirmanordnung, Drucker, das Aussehen anderer Programme, Standardprogramme, Datenträger, polkit-Agent, Schlüsselbund, Portale -- und die Programme selbst |

Die Regel für neue Fälle: Mach, was als Teil des Raums gezeichnet wird, was nur
innerhalb des Compositors getan werden kann, und ein Werkzeug für den Schreibtisch, wo es in diese
Welt gehört (der Taschenrechner, das Notizbuch), und lass die geliehenen zur Auswahl;
ansonsten such ein vorhandenes Programm, das
so, wie es ist, unter einem wlroots-Compositor funktioniert, und mach etwas nur als
letzten Ausweg. KDEs Systemeinstellungen (System Settings) und kcmshell (die außerhalb von
Plasma nicht funktionieren), die reinen X11-Dialoge von Xfce und MATE sowie die Anzeige- und
Darstellungsdialoge von Xfce (die xfsettingsd brauchen, und xfsettingsd überschreibt
beim Start GSettings mit den Vorgaben von Xfce) werden nicht verwendet.

```sh
sudo sh scripts/install_debian.sh     # DEsk and the whole set (install_ubuntu.sh, install_arch.sh, install_fedora.sh, install_opensuse.sh)
sh scripts/install-desktop.sh         # only the programs (shows them, then asks for sudo)
sh scripts/install-desktop.sh --extras   # and the office suite, mail...
```

`install-desktop.sh` funktioniert mit apt, dnf, pacman und zypper. Unter Debian und
Ubuntu ist derselbe Satz auch ein einzelnes Paket:
`equivs-build packaging/debian/desk-desktop.equivs`.

| Für | Was kommt |
| --- | --- |
| Terminal, Dateien, Text | Xfce Terminal, Thunar (mit tumbler und thunar-volman), DEsks Notizbuch (Mousepad wird auch installiert) |
| das Web | Firefox (Firefox ESR unter Debian, das Snap unter Ubuntu) |
| Bilder, Dokumente, Musik und Video | Ristretto, Atril, Parole |
| Werkzeuge | Engrampa, GNOME Disks |
| Netzwerke, Bluetooth, Ton | NetworkManager mit seinem Applet und Editor, Blueman, PipeWire, pavucontrol |
| Bildschirme, Aussehen, Standards | Xfces Anzeigeeinstellungen (xfce4-display-settings, geöffnet über DEsks `desk-display-settings`; sonst wdisplays), nwg-look (GNOME Tweaks unter Ubuntu 24.04 und Fedora), Xfces MIME-Einstellungen |
| Drucken | system-config-printer, CUPS |
| Hinweise | udiskie (USB-Sticks eingebunden, mit einem Brief), poweralertd (schwacher Akku; batsignal unter Arch; keins unter Fedora oder openSUSE), package-update-indicator (Updates; Debian und Ubuntu) |
| Pflege des Rechners | der Disk Usage Analyzer (baobab), Datum und Uhrzeit sowie Benutzer von LXQt (mit seinen Übersetzungen, lxqt-admin-l10n, unter Debian und Ubuntu; nicht unter openSUSE), Mugshot (dein Name und Bild), Seahorse (Passwörter und Schlüssel; wo KWallet installiert ist, verwahrt es die Passwörter, gnome-keyring wird nicht hinzugefügt, und Debian und Ubuntu bekommen KWallet Manager an Stelle von Seahorse), GNOMEs Software (Programme hinzufügen und entfernen), Déjà Dup (Sicherungen), Xfce Task Manager, CPU-X (über diesen Computer) -- jedes in den sieben Sprachen; wo eines nicht installiert ist, öffnet sich stattdessen das zuvor verwendete (QDirStat, gnome-packagekit, Back In Time, hardinfo2); kein Mugshot unter Fedora |
| Passwörter | der polkit-Agent von MATE, GNOME Keyring |
| Unterbau | xdg-desktop-portal (wlr, gtk), Xwayland, xdg-user-dirs, xdg-utils, wl-clipboard, grim, ffmpeg, curl |
| Aussehen | das GTK-Plattform-Theme von Qt, damit Qt-Programme zu den GTK-Programmen passen |
| Tippen und Schriften | IBus (und Mozc für Japanisch), Noto (CJK, Emoji), die URW base 35, Klee One (nicht unter Arch, Fedora oder openSUSE) |
| `--extras` | LibreOffice (mit GTK gezeichnet), Thunderbird, Galculator, Xfce Task Manager, Simple Scan |

Die klassischen GTK-Programme von Xfce und MATE kommen zuerst, weil sie die
Art Fenster sind, für die das Papier des Schreibtischs zugeschnitten ist -- eine Menüleiste, schlichte Werkzeuge und
das Dokument --, und sie sind leicht, starten schnell und laufen unter Wayland so, wie
sie sind. GTK 3 bittet den Compositor über KDEs
server-decoration-Protokoll um seinen Rahmen, also liegen sie auf DEsks Papier mit dessen gedrucktem
Kopf und ohne GTK-Titelleiste. Fenster mit einer Header-Bar (GNOMEs Programme,
Firefox) behalten ihren eigenen Rahmen, innerhalb eines Papierrands.

Die Shell-Einstellungen (`desk-settings`) enthalten DEsks eigene Einstellungen -- Fenster, die
Größe der Dinge, wie viel gezeichnet wird, Sprache, Uhr, deinen Geburtstag und das
Wetter, wann der Bildschirm
ausgeht und ob der Schreibtisch dann sperrt -- auf ihrem Reiter Shell, und auf ihrem Reiter System
Zeilen, die die geliehenen Programme öffnen (Netzwerk, Bluetooth, Ton, Bildschirme, Drucker, das Aussehen
anderer Programme, Standardprogramme, Datenträger, Speicherbelegung, Farbprofile, die
Eingabemethode, Datum und Uhrzeit, dein Name und Bild, Benutzer, Passwörter und Schlüssel,
Programme hinzufügen und entfernen, Sicherungen, was der Computer gerade tut, und den
DEsk-Leistungsindex), klassisch aussehende Programme zuerst, jede mit dem eigenen Symbol des Programms
und seinem Namen -- „Bildschirme (wdisplays)“ --, damit du siehst, was
die Einstellung vornimmt. Eine Zeile, deren Programm nicht installiert ist, ist blass gedruckt, mit dem
zu installierenden Paket, unter dem Namen dieser Distribution. Die beiden Reiter sitzen auf dem
Bogen wie die Registerreiter einer Mappe, und in jeder Tasche steckt ein Block mit Drahtbindung
mit einem Blatt für jeden Teil des Formulars und einer Haftnotiz am Rand
jedes Blattes; fasst du eine Notiz an, schlagen die Blätter über die Drahtbindung bis zu ihr um, wie beim
Tischkalender (auch Page Up und Page Down). Ein Wechsel des Reiters (ein Klick, Ctrl+Tab oder
Ctrl+Page Up/Down) zieht den anderen Block von unten aus der Mappe herauf, und
der Block kommt auf dieselbe Weise herauf, wenn sich das Fenster öffnet. Deine Einstellungen werden
in `~/.config/desk/shell.conf` gespeichert, das die Shell-Einstellungen schreiben, sobald du zum ersten Mal
eine änderst (du kannst sie auch selbst schreiben); bis dahin gelten die Vorgaben des Rechners
(`/etc/xdg/desk/shell.conf`, vom Installer) und DEsks eigene. Jede
Einstellung steht in [docs/CONFIGURATION.md](docs/CONFIGURATION.md).

Als Sitzung gestartet (`desk-session`, von einem Anmeldebildschirm), teilt DEsk
D-Bus und systemd mit, wo sein Display ist, führt die XDG-Autostart-Einträge aus
(ohne die, die ihm in die Quere kämen, etwa einen anderen Benachrichtigungsdienst
oder ein X-Sperrprogramm), und startet einen Authentifizierungsagenten, den
Schlüsselbund, die Eingabemethode und das Netzwerk-Applet mit dem jeweiligen freien
Programm, das installiert ist. Die Kandidaten der Eingabemethode erscheinen unter
dem Text, der gerade geschrieben wird -- im Fenster eines Programms wie auf den eigenen Seiten des Schreibtischs --,
und lassen die Tasten, wo sie sind. Es schaltet den Bildschirm aus, wenn niemand am
Schreibtisch ist (standardmäßig sperrt es vorher), lässt Videoplayer ihn anlassen und
spricht wlr-output-management (wdisplays, wlr-randr, kanshi), wobei es sich die Anordnung eines
Anzeigewerkzeugs für jede Kombination von Bildschirmen merkt; ein dort ausgeschalteter Bildschirm
kann dort wieder eingeschaltet werden. Abmelden, Neustarten
und Ausschalten bitten zuerst jedes Fenster, sich zu schließen, damit ein Programm mit ungespeicherter
Arbeit danach fragen kann; ein Fenster, das sich nicht schließt, hält es auf und wird nach
vorne geholt.

Die Shell-Einstellungen stellen auch ein, was nur ein Wayland-Compositor kann: Tippen zum Klicken,
natürliches Scrollen, Zeigergeschwindigkeit und Tasten für Linkshänder (über libinput),
die Tastaturbelegung, eine zweite Belegung und die Tasten, die zu ihr wechseln, und die
Tastenwiederholung -- sofort angewendet auf das, was angeschlossen ist.

Wie viel der Schreibtisch zeichnet, ist ebenfalls eine Einstellung, Grafik: Ultra (der Raum feiner getraced,
und breiter, wo eine GPU es kann, und nichts gröber gezeichnet, während es sich bewegt),
Hoch (wie ab Werk, die Vorgabe), Mittel, Niedrig
und 2D-Notbetrieb -- für einen Rechner ohne GPU oder eine virtuelle Maschine, die
auf ihrer CPU rendert: keine Schatten, nichts blendet, verschwimmt oder bewegt sich, nichts wird in Bewegung
per Raytracing berechnet, und der Raum wird einmal getraced, klein und schlicht. Auf zwei CPU-Kernen
ohne GPU sinkt der erste Start von fast zehn Minuten auf etwa eine Viertelminute
und ein Bild von 2 ms auf 0,5 ms. Der Installer wirft einen kurzen Blick
auf den Rechner (`desk-index --suggest`: die Grafik oder den Prozessor, ein
paar Sekunden lang, die Threads und den Speicher, und wie lange der Prozessor braucht,
um einen sich faltenden Papierbogen zu zeichnen) und wählt die passende Stufe, als Vorgabe
des Rechners (`/etc/xdg/desk/shell.conf`); die eigene Wahl jedes Benutzers hat Vorrang.

Wo der Bildschirm vom Prozessor gezeichnet wird -- keine GPU, eine virtuelle Maschine ohne
3D, eine GPU ohne ihren Treiber --, läuft der Schreibtisch im 2D-Notbetrieb, sofern du nicht
selbst eine Stufe wählst, und sagt es auch: ein Brief im Briefkasten (prüfe die Grafiktreiber
oder die Einstellungen der virtuellen Maschine) und eine rote Zeile neben Grafik
in den Shell-Einstellungen. Der 2D-Notbetrieb ist derselbe Schreibtisch mit ausgeschalteten Effekten, kein
zweiter, sein Raum mit einer Probe pro Pixel getraced und weichgezeichnet; was man darauf
liest -- Text, Zahlen, Knöpfe, Nadeln --, wird auf jeder Stufe in der eigenen
Auflösung des Bildschirms gezeichnet, nur der Raum so klein wie die Stufe. Und ein erster
Start, der den Raum von Grund auf traced, legt einen Brief in die Mitte des
Schreibtischs, der sagt, dass es eine oder zwei Minuten dauern kann, auf manchen Rechnern länger, und dass
der Schreibtisch inzwischen benutzt werden kann.

Es soll auf alten Rechnern leicht bleiben. Gemessen auf einem Rechner, der auf
etwa das Tempo eines Laptops von 2010 gedrosselt ist (je ein Viertel eines Kerns auf zwei Kernen, 2 GB, keine
GPU für den Raum): Eine spätere Anmeldung zeigt den Schreibtisch in unter einer halben Sekunde und
hat das Licht nach 1,4 s an; die allererste, die den Raum
auf dem Prozessor tracen muss, zeigt einen weichen ersten Anblick und das Licht innerhalb von sieben
Sekunden statt nach anderthalb Minuten im Dunkeln; einen Bogen zu falten kostet
5 ms pro Bild bei Niedrig. Der getracete Raum bleibt über Updates hinweg erhalten, und Papier in
Bewegung wird je nach Stufe feiner oder gröber gezeichnet (ganz bei Hoch, halb bei Niedrig).

Auch die Programme auf dem Schreibtisch sind dafür gekleidet: DEsks eigene Symbole, so gezeichnet, dass sie
wie die echten Dinge aussehen, die auf dem Schreibtisch liegen, so wie iOS 6 sie zeichnete -- Mappen aus
Manilakarton mit Papieren darin, eine getippte Seite mit umgeknickter Ecke, ein
mit blauer Tinte unterschriebener Brief, ein Kassenbuch, Dias in ihren Rähmchen, Sofortbilder,
eine Schallplatte, die aus ihrer Hülle gleitet, eine Filmklappe, ein zugeklebter Karton für ein
Archiv, ein Stapel Lochkarten für ein Programm, ein Holzletter für eine
Schrift, ein Papierkorb aus Draht, durch den man hindurchsieht, ein Messingglobus für das Netzwerk, ein
Laufwerk in seinem Aluminiumgehäuse -- mit der Maserung von Papier, Karton, Holz und
gebürstetem Metall und den Schatten, die sie werfen; und ein GTK-Theme aus Papier, Tinte und
Messing, für GTK 3 und GTK 4 (das für GTK 4 von VKOWinHecker201). Sie sind
in einer eigenen dconf-Schicht von DEsk über der des Benutzers gesetzt, sodass ein anderer Desktop auf
demselben Rechner sein Aussehen behält.

Programme, die mit libadwaita gemacht sind (die meisten von GNOME, etwa Files und
Calculator), folgen keinen GTK-Themes. Um auch sie auf Papier zu bringen, füge diese
Zeile zu `~/.config/gtk-4.0/gtk.css` hinzu (sie gilt dann in jedem Desktop, den du
benutzt; entferne die Zeile, um es rückgängig zu machen, und wenn DEsk mit einem anderen
`--prefix` installiert wurde, liegt der Pfad darunter):

    @import url("file:///usr/local/share/themes/DEsk/gtk-4.0/paper.css");

Wenn auf dem Schreibtisch etwas hängt: Zweimal Ctrl+Alt+Del räumt alles
Eigene des Schreibtischs weg und zeichnet es neu (die Fenster bleiben, wie sie sind);
dreimal meldet ab. `desk-ctl reset` und `desk-ctl logout` tun dasselbe von
einem Terminal oder einem anderen VT aus.

### Der DEsk-Leistungsindex

`desk-index` bewertet den Rechner danach, was der Schreibtisch von ihm verlangt, so wie es der
Windows Experience Index tat: Prozessor, Speicher, 2D-Grafik (das eigene
Zeichnen des Schreibtischs), 3D-Grafik (der Shader des Raums, gegen die CPU geprüft) und
Datenträger, jeweils 1,0-9,9, auf Messinstrumenten mit Messingrand; die Grundbewertung ist die niedrigste.
`desk-index --text` gibt dasselbe in einem Terminal aus.

## Voraussetzungen

Am einfachsten ist der Installer für deine Distribution (siehe unten), der
alles mitbringt. Um es selbst zu bauen:

- wlroots 0.18 (Debian 13 hat es, Fedora 43 und neuer als `wlroots0.18`, openSUSE
  Tumbleweed als `wlroots-0_18`;
  Ubuntu 24.04 hat 0.17, Ubuntu 26.04 nur 0.19 und Arch nur 0.20, daher
  bauen die Installer 0.18.3 aus seinem Release nach `/opt/desk-wlroots`, das
  allein DEsk über seinen Run-Path benutzt)
- wayland, wayland-protocols, xkbcommon, cairo, pixman, fontconfig, libdrm, PAM
- libsystemd (optional): der Benachrichtigungsdienst und der Infobereich.
  Baue mit `-Dpost=disabled`, um sie wegzulassen.
- libpulse (optional): die Klänge des Schreibtischs (`-Dsound=disabled`)
- libinput (optional): Einstellungen für Touchpad und Maus
- EGL, GLES, gbm (optional): den Raum auf der GPU per Raytracing berechnen. Ohne sie
  macht es die CPU.
- Xwayland und xcb (optional): reine X11-Apps.
- Schriften: die URW base 35 (`fonts-urw-base35`) und Noto CJK
  (`fonts-noto-cjk`); `fonts-klee` für den Notizblock.
- Zur Laufzeit: `grim` für Bildschirmfotos, `ffmpeg` für Filme, `curl` für das Wetter an der Tür.

### Minimum und Empfehlung

Gemessen mit gedrosselter CPU, GPU und gedrosseltem Speicher (`systemd-run` CPUQuota und
MemoryMax, `taskset`; verschachtelt, 1440x900, bei jedem Durchlauf dieselben Handbewegungen).
Sobald der Raum getraced ist, ließ selbst ein Kern ohne GPU keine Bilder aus; ein
Bild kostet etwa 2 ms. Nur die erste Anmeldung traced den Raum: 6-9 s auf einer
GPU, ein paar Minuten ohne, da der Raum aus vorab gemachten Bildern
zusammengesetzt wird (danach ist er zwischengespeichert).

| | Minimum | empfohlen |
| --- | --- | --- |
| CPU | 2 x86-64-Kerne (1 geht) | 4 Kerne oder mehr |
| Speicher | 4 GB (DEsk selbst etwa 370 MB ohne GPU, 530-700 MB mit, bis etwa 900 MB bei Ultra auf 1920x1080) | 8 GB oder mehr |
| GPU | keine nötig (eine lange erste Anmeldung) | OpenGL ES 3.0 mit GBM (Mesa Intel, AMD, Nouveau; VMwares SVGA3D) |
| Bildschirm | 800x600 (der ganze Raum schrumpft; kleine Beschriftungen werden sehr klein) | 1366x768 oder mehr (1440x900 ist die Größe, für die er entworfen wurde) |
| Festplatte | etwa 1,5 GB (`--bare`; `--no-apps` fügt hinzu, was die Shell-Einstellungen öffnen) | 2,5-3 GB mit dem ganzen Satz |
| System | Debian 13, Ubuntu 24.04 / 26.04 LTS, Arch Linux, Fedora 43 / 44, openSUSE Tumbleweed | dasselbe |

Der Speicher ist das, was DEsk selbst nach 10-40 Minuten Benutzung belegte (verschachtelt, der
Bildschirm auf der CPU zusammengesetzt; 2026-12-02). Er pendelt sich innerhalb weniger
Minuten ein und bleibt dort.

<a id="build"></a>
## Bauen

```sh
meson setup build
meson compile -C build
```

<a id="run"></a>
## Ausführen

Innerhalb deiner aktuellen Sitzung, als Fenster:

```sh
./build/desk -s foot
```

Als eigene Sitzung, ausgewählt auf dem Anmeldebildschirm (GDM, SDDM, LightDM,
Plasma Login Manager), benutze den Installer für dein System
([Installation](#install)). Alle fünf nehmen dieselben Optionen:

```sh
sudo sh scripts/install_debian.sh              # or install_ubuntu.sh, install_arch.sh, install_fedora.sh, install_opensuse.sh
sudo sh scripts/install_debian.sh --no-apps    # DEsk, what it needs and what Shell Settings opens
sudo sh scripts/install_debian.sh --bare       # DEsk and what it needs, no programs (containers)
sudo sh scripts/install_debian.sh --prefix /opt/desk
sudo sh scripts/install_debian.sh --no-boot-screen   # leave the computer's start as it is
```

`sh scripts/install_session.sh` wählt selbst den richtigen und hält fest, was
er sagt, in `~/.local/state/desk/install.log`. Jeder Installer tut dasselbe
(Ableger wie Mint, Pop!_OS, EndeavourOS, Manjaro, CachyOS und Nobara werden erkannt):
Pakete, ein Release-Build in `build-install`, die PAM-Datei, der Anmeldeeintrag,
DEsks Startbildschirm und das Entfernen dessen, was der alte Name DeskWM hinterlassen hat
(nach Rückfrage). Der Startbildschirm ist ein Plymouth-Theme, `desk-clock`: die Uhr des
Schreibtischs, die im Dunkeln zählt, während der Computer startet. Wo Plymouth den Start bereits zeigt,
wird beim ersten Mal darauf umgeschaltet (`--no-boot-screen` legt es nur
dort ab).
Jedes Programm, das der Reiter System der Shell-Einstellungen öffnet, wird installiert, mit `--no-apps` oder
ohne, und am Ende listet `desk-settings --check` auf, was jede Zeile öffnet (oder
welches Paket es mitbringen würde).
Auf anderen Distributionen installiere die Voraussetzungen und führe `scripts/install.sh` aus.
Oder von einem TTY aus: `desk-session`.

Zum Aktualisieren holst du die neue Kopie und führst den Installer noch einmal auf dieselbe
Weise aus („this updates it“, sagt er): Was installiert ist, wird ersetzt, der letzte Build
wird wiederverwendet (oder neu gemacht, wenn das nicht geht), und deine Einstellungen und der getracete
Raum bleiben. Alles, was der Installer sagt, wird auch in
`~/.local/state/desk/install.log` festgehalten (vom letzten Lauf) -- das, was man ansehen oder
schicken sollte, wenn er mittendrin stehen bleibt. Eine Kopie zum Weitergeben trägt SHA256SUMS,
und der Installer prüft vor dem Bauen jede Datei dagegen: Eine unterwegs
beschädigte Kopie sagt, welche Dateien falsch sind, und hält an (kopiere sie noch einmal; wenn auch eine frische Kopie
beschädigt ist, hab den Speicher oder die Festplatte des Rechners im Verdacht -- memtest86+). Eine japanische
Locale bekommt den Mozc-Konverter unter den vorgeschlagenen Programmen; IBus selbst wird
für alle installiert, läuft aber nur bei Sprachen, die über eine Eingabemethode getippt werden,
oder wenn eine eingerichtet ist.

Der erste Start bei einer neuen Bildschirmgröße verbringt eine kleine Weile damit, den
Raum per Raytracing zu berechnen, auf der GPU, mit der der Bildschirm gezeichnet wird: zuerst den Schreibtisch, dann das Bücherregal,
das Bedienfeld und den Briefkasten, jedes bereit zum Hinwenden, sobald sein
Bild fertig ist, und zuletzt die Filme der Kamerafahrten dorthin (bis ein Film
fertig ist, ist die Fahrt zu seiner Ansicht ein harter Schnitt). Jeder Teil wird zwischengespeichert, sobald er fertig ist, sodass ein
abgebrochener erster Start dort weitermacht, wo er aufgehört hat. Was DEsk beim Laufen sagt, wird
in `~/.local/state/desk/session.log` festgehalten (die Sitzung davor in
`session.log.old`); seine Zeilen `desk: room:` sagen, worauf der Raum getraced wurde
und wie lange jeder Teil gedauert hat -- das, was man schicken sollte, wenn ein Start langsam ist. Eine GPU
wird einmal in einem Kindprozess ausprobiert, bevor der Raum auf ihr getraced wird; eine, die
durchfällt, sagt warum (`failed its trial: ...`), und der Prozessor traced den Raum
stattdessen -- in der Qualität von Hoch, auch wo Ultra gewählt ist, denn Ultra
zu tracen ist Sache einer GPU.

## Tasten

| Taste | |
| --- | --- |
| `Super+Enter` | Terminal |
| `Super+Q` / `Alt+F4` | das fokussierte Fenster schließen |
| `Super+M` | den fokussierten Bogen falten / entfalten |
| `Super+D` | die Schublade öffnen / schließen |
| `Super+A` | zum Bücherregal hinaufschauen |
| `Super` (allein) | dasselbe wie `Super+A`, wenn sie gedrückt und losgelassen wird, ohne eine andere Taste, einen Klick oder das Mausrad dazwischen (nicht länger als anderthalb Sekunden gehalten, nicht während ein Fenster alle Tasten verlangt hat, an der Haustür oder während in etwas auf dem Schreibtisch getippt wird). Shell-Einstellungen, Tastatur und Zeiger, schaltet es aus |
| `Super` einen Moment gehalten | die Tastenkarte: die Tasten des Schreibtischs, wie shell.conf sie hat, deine eigenen auch, auf eine Karte gedruckt; lass los, und sie geht wieder hinunter |
| `Super+C` | das Bedienfeld |
| `Super+N` | der Briefkasten |
| `Super+G` | der Spielbereich; in einem Spiel hinaus an die Wand, und dasselbe noch einmal wieder hinein (auch die Home-Taste eines Controllers) |
| `Super+F` | das fokussierte Fenster auf dem ganzen Bildschirm und zurück (Spiele) |
| `Super+Left` / `Super+Right` | das fokussierte Fenster auf die linke / rechte Hälfte seines Bildschirms; dieselbe Taste noch einmal legt es zurück (oder lass ein Fenster am linken oder rechten Bildschirmrand los) |
| `Alt+Tab` (Alt gehalten) | alle Fenster über den Schreibtisch ausgebreitet, auch die gefalteten, jedes mit Symbol und Namen seines Programms beschriftet; `Tab` und `Shift+Tab` gehen sie durch, die zuletzt benutzten zuerst, die Pfeile gehen zum nächsten in dieser Richtung, oder zeig auf eines. Lass Alt los (oder `Enter`, oder klick), um dorthin zu gehen, `Esc` (oder klick auf den Schreibtisch), um sie zurückzulegen. Ein kurzes `Alt+Tab` geht zum vorherigen Fenster zurück, ohne sie auszubreiten |
| `Super+Tab` / `Alt+F1` | Fenster durchgehen (eines auf dem ganzen Bildschirm kehrt zuerst auf seinen Bogen zurück); gefaltete, auf dem Schreibtisch oder in der Schublade, werden entfaltet, wenn sie an der Reihe sind |
| `Esc` | zurück zum Schreibtisch |
| Helligkeitstasten | die Hintergrundbeleuchtung des Bildschirms (oder, wenn keine da ist, die Lampe) |
| Lautstärke-, Stumm- und Medientasten | der Mixer und der Player, der gerade spielt (wie die Seite MUSIK der Uhr) |
| `Print` | eine Kamera, ans Auge gehoben, der Bildschirm angehalten, wie er war, und durch ihren Sucher gesehen -- der Bildschirm etwas kleiner im Dunkeln, sein Rand aus Glas, die grüne Anzeige des Suchers darunter: Zieh einen Bereich auf, und das Licht fällt darauf, lass los für den Auslöser. Die Kamera am Fuß des Bildschirms hat ein Moduswahlrad (ein Bereich, ein Fenster, ein Bildschirm: zeig auf einen und klick), einen Selbstauslöser (2 oder 10 Sekunden, der Bildschirm gehört in der Zeit dir) und einen Ein/Aus-Hebel, um sie wegzulegen. `Enter` oder die Leertaste ist ihr Auslöser; `Esc` oder die rechte Maustaste bricht ab |
| `Shift+Print` | ein Film: die Kamera mit einer Kassette darin ans Auge gehoben (klick auf das Fach auf ihrer Rückseite, um eine einzulegen oder herauszunehmen). Ihr Auslöser beginnt, den Bereich, das Fenster oder den Bildschirm aufzunehmen, samt Ton, und die Uhr zeigt, wie lange es schon läuft; noch einmal Print oder ein Klick auf das Zifferblatt der Uhr hält an. Eine .mp4 in Videos/Screencasts |
| `Ctrl+Print` / `Alt+Print` | Bildschirmfoto des ganzen Bildschirms / des vorderen Fensters. Während ein Film gemacht wird, hält jedes Print ihn an |
| `Super+Shift+S` | dasselbe wie `Print`: die Kamera ans Auge gehoben (die Taste, die andere Desktops für einen Teil des Bildschirms benutzen) |
| `Super+L` | den Bildschirm sperren: die Haustür; tipp das Passwort, Enter (oder klick auf den Schlüssel) |
| `Super+1` ... `Super+4`, `Super+Ctrl+Left` / `Right` | ein anderer Schreibtisch: Die Reihe der Schreibtische gleitet mit all ihrem Papier weiter, während das Bedienfeld, die Uhr, der Briefkasten und das Schild ALLE APPS bleiben, wo sie sind (oder klick auf seinen Lederreiter am linken Bildschirmrand, oder wisch mit drei Fingern über den leeren Schreibtisch) |
| `Super+Shift+Ctrl+Left` / `Right` | das vordere Fenster zum Schreibtisch davor oder danach getragen, und du mit ihm: Es bleibt, wo es ist, während die Schreibtische darunter vorbeiziehen (oder lass ein Fenster auf einem Reiter los: Es geht dorthin, und du bleibst) |
| `Super+Esc` / `Alt+Esc` | abmelden (zuerst werden die Fenster gebeten, sich zu schließen) |

Die Tasten des Schreibtischs lassen sich in `shell.conf` verlegen: `shortcut.<action> = <keys>`,
etwa `shortcut.terminal = Ctrl+Alt+t` (`none` für keine Taste). Die Aktionen und wie
Tasten geschrieben werden, stehen in docs/CONFIGURATION.md unter „The desk's keys“. Die
Taste eines Kürzels erreicht kein Fenster, weder beim Drücken noch beim Loslassen (ihre Modifikatortasten schon).

Eigene Tasten starten Programme: `launch.<keys> = <program>` in `shell.conf`,
eine Desktop-Datei-ID oder eine Befehlszeile (docs/CONFIGURATION.md, „Your own keys
for programs“).

### Was Ctrl tut

| Wo | Tasten | |
| --- | --- | --- |
| der Taschenrechner auf dem Schreibtisch | `Ctrl` + Mausrad | größer / kleiner, ein Zehntel pro Raste (oder zieh an seiner Ecke) |
| Tippen auf dem Taschenrechner | `Ctrl+C` / `Ctrl+V` | die angezeigte Zahl kopieren / eine Zahl einfügen |
| ein Foto unter der Klarsichtunterlage (zuerst seine Ecke hochgeklappt) | `Ctrl` + Mausrad | größer / kleiner, 6 % pro Raste; das Mausrad allein dreht es um 3 Grad pro Raste |
| dasselbe auf einem Touchscreen | ein zweiter Finger neben dem, der das Foto hält | auseinander oder zusammen, größer oder kleiner; gedreht, dreht sich das Foto |
| überall | `Ctrl+Print` | ein Bildschirmfoto des ganzen Bildschirms (`Alt+Print`: das vordere Fenster) |
| der Notizblock | `Ctrl+N` / `Ctrl+Home`, `Ctrl+End` | ein leeres Blatt / das erste, das letzte |
| das Notizbuch | `Ctrl+N` / `Ctrl+PageUp`, `Ctrl+PageDown` | eine neue Seite / umblättern |
| das Notizbuch | `Ctrl+S` / `Ctrl+Shift+S` / `Ctrl+O` / `Ctrl+E` | speichern / speichern unter / öffnen / ein PDF |
| das Notizbuch | `Ctrl+Z` / `Ctrl+Y` (`Ctrl+Shift+Z`) | rückgängig / wiederholen (Getipptes und Geschriebenes, in einer Reihenfolge) |
| das Notizbuch | `Ctrl+F` / `Ctrl+H` / `Ctrl+G` (`Ctrl+Shift+G`) | suchen / ersetzen / weitersuchen (das vorherige) |
| das Notizbuch | `Ctrl+T` / `Ctrl++`, `Ctrl+-`, `Ctrl+0` | Schreibmaschinenschrift oder Handschrift / Schrift größer, kleiner, wie vorher |
| das Notizbuch | `Ctrl+W` / `Ctrl+Q` | schließen / alle schließen |
| die Haustür | `Ctrl+U` | das getippte Passwort löschen |
| überall | `Ctrl+Alt+Del` zweimal / dreimal | den Schreibtisch wieder in Ordnung bringen / abmelden |
| eine Anmeldesitzung | `Ctrl+Alt+F1`..`F12` | VT wechseln |

<a id="reporting-a-problem"></a>
## Ein Problem melden

Am schnellsten geht es so: Führe dies in einem Terminal aus (in jedem Desktop oder einer Konsole -- DEsk
muss nicht starten) und häng die Datei an, die es schreibt, `~/desk-report.txt`:

```sh
desk-report
```

Es sammelt DEsks Version, dein Linux, deine Grafikkarten mit ihren
Treibern und die daran angeschlossenen Bildschirme, das Protokoll der letzten Sitzung und
ob DEsk abgestürzt ist, wobei dein Benutzername, dein Home-Ordner, der Rechnername und
die Netzwerkadressen entfernt werden. Lies es durch, bevor du es schickst. Sag auch,
was du getan hast und was passiert ist.

Ohne es (ein älteres DEsk oder eines, das nicht installiert ist) hängst du von Hand an:

- `~/.local/state/desk/session.log` (und `session.log.old`, wenn das Problem
  in der Sitzung davor war) -- was DEsk beim Laufen gesagt hat;
- wenn der Installer angehalten hat, seine letzten Zeilen aus dem Terminal (oder
  `~/.local/state/desk/install.log`, wenn er über
  `install_session.sh` ausgeführt wurde).

Beides ist reiner Text; sieh es durch, bevor du es schickst. Wenn der Schreibtisch hängt,
zeichnet `desk-ctl reset` aus einem Terminal (oder einem anderen VT) alles neu,
ohne deine Fenster zu schließen.

## Wie es gemacht wurde

DEsk wurde mit Hilfe von KI gebaut. Ein großer Teil des Codes und der Dokumentation
wurde von Claude (dem KI-Modell von Anthropic) unter der Leitung des Autors geschrieben:
Der Autor hat entschieden, was DEsk sein und wie es aussehen soll, hat es auf
echten Rechnern getestet und geprüft, was hineinkam. Berichte und Patches sind trotzdem
willkommen.

## Lizenz

[MIT](LICENSE)
