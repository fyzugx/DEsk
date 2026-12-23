[English](README.md) | [日本語](README.ja.md) | [中文](README.zh.md) | [한국어](README.ko.md) | **Español** | [Français](README.fr.md) | [Deutsch](README.de.md)

*Esta es una traducción del README en inglés; donde no coincidan, vale lo que dice el inglés.*

# DEsk

**v0.3 (BETA)** -- el escritorio hecho a tu manera, y un sitio para jugar: un espacio de juegos junto a la estantería, donde tus juegos están de pie como juegos en caja bajo una tele; más de un escritorio; un plano para reordenar lo que hay al fondo y montar a tu manera el Panel de control, el reloj y la estantería, con lámpara, escritorio y puerta de entrada a elegir; más cosas en la esquina de una ventana; Ajustes del shell (Shell Settings), que empieza por una página de índice; y una carta en el buzón cuando hay un DEsk más nuevo. La v0.2 trajo una calculadora, un cuaderno, Print como cámara, la imagen en imagen como un teléfono antiguo, el manejo táctil y con lápiz, y el Panel de control en cuatro. Consulta [RELEASE-NOTES.md](RELEASE-NOTES.md).

Página web: https://fyzugx.github.io/DEsk/ -- lo más destacado, un escritorio que puedes probar en el navegador, los pasos de instalación y unas preguntas frecuentes.

¡He creado un servidor de Discord!
¡Allí también puedes informar de errores y proponer ideas para nuevas funciones!
enlace : https://discord.gg/bscPSCsram

> **DEsk** es **D**esktop **E**nvironment (entorno de escritorio) y **desk**
> (escritorio) en una sola palabra -- un nombre que salió de la comunidad de Reddit. Antes se llamaba DeskWM:
> los comandos ahora son `desk`, `desk-session`, `desk-settings`, etc., y
> lo que estaba configurado para DeskWM (sus ajustes, sus datos, las variables `DESKWM_*`)
> pasa al nuevo por sí solo.

Un escritorio Wayland para Linux en esqueuomorfismo realista -- el que tenía
iOS 6, donde todo lo que hay en pantalla se dibuja para que parezca el objeto real.
Aquí el escritorio es, literalmente, un escritorio.

Las ventanas son hojas de papel sobre un escritorio de nogal. El dock es un cajón, tus
apps están archivadas en carpetas de anillas en una estantería detrás del escritorio, las notificaciones
llegan a un buzón, y los controles del sistema son un panel empotrado en el
fondo del escritorio. La habitación está trazada con rayos (ray tracing), y una sola lámpara de escritorio la ilumina entera.

![El escritorio: dos programas en papel, el reloj, el Panel de control al fondo a la izquierda y el buzón al fondo a la derecha](docs/screenshots/desk.jpg)

> **Estado: beta.** DEsk se usa a diario en las máquinas de su autor y se ha
> revisado con cuidado (consulta [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md),
> sección 9), pero todavía está en sus inicios: espera asperezas, y espera
> que las cosas cambien. Tus ajustes y tus datos se conservarán.

<a id="install"></a>
## Instalar

Descarga la última versión desde la
[página de Releases](https://github.com/fyzugx/DEsk/releases) y descomprímela (o
clona este repositorio). Después, en su carpeta, ejecuta la línea de tu sistema:

**Debian 13**

```sh
sudo sh scripts/install_debian.sh
```

**Ubuntu 24.04 / 26.04** (y Linux Mint, Pop!_OS)

```sh
sudo sh scripts/install_ubuntu.sh
```

**Arch Linux** (y EndeavourOS, Manjaro, CachyOS)

```sh
sudo sh scripts/install_arch.sh
```

**Fedora 43 / 44** (y Nobara)

```sh
sudo sh scripts/install_fedora.sh
```

**openSUSE Tumbleweed** (y Slowroll)

```sh
sudo sh scripts/install_opensuse.sh
```

Después cierra la sesión y elige **DEsk** en la pantalla de inicio de sesión.

**NixOS**: en `packaging/nix` hay un flake mantenido por la comunidad; su README
explica cómo añadirlo a tu sistema.

- Muestra lo que va a instalar y pregunta antes. `--yes` acepta las respuestas
  sugeridas; `--no-apps` instala DEsk sin los programas recomendados.
- El primer inicio de sesión dibuja la habitación una vez: unos segundos con GPU, más
  sin ella. Después arranca al instante.
- Para actualizar, consigue la nueva versión y vuelve a ejecutar la misma línea. Tus ajustes
  se conservan.
  Un DEsk instalado con su instalador también recibe una carta en el buzón cuando sale
  una versión más nueva: **Update**, en el reverso de su esquina, abre un terminal
  que la descarga de las versiones de DEsk en GitHub, comprueba su SHA-256 (que
  ha llegado entera) y ejecuta su instalador con las opciones que usaste (allí se pide
  la contraseña). Ajustes del shell también tiene **Buscar ahora un DEsk más nuevo** y
  **Update**, y su opción "Avisarme cuando haya un DEsk más nuevo" desactiva la consulta
  diaria; de github.com solo se lee la lista de versiones.
- ¿Algo ha ido mal? Consulta [Informar de un problema](#reporting-a-problem).

### Desinstalar

Cierra la sesión de DEsk y, desde otro entorno de escritorio (o una consola de texto), en la
carpeta desde la que lo instalaste:

```sh
sudo sh scripts/uninstall.sh
```

Muestra lo que va a quitar y pregunta antes: los programas y archivos de DEsk,
"DEsk" en la pantalla de inicio de sesión, sus ajustes para toda la máquina
(`/etc/xdg/desk`) y el wlroots que el instalador compiló para él
(`/opt/desk-wlroots`, en Ubuntu, Arch y algunos Fedora; `--keep-wlroots`
lo deja). Los paquetes que el instalador trajo de tu distribución se quedan,
porque otros programas pueden usarlos, y también todo lo tuyo: para
quitar eso también, `rm -rf ~/.config/desk ~/.local/share/desk
~/.local/state/desk ~/.cache/desk`.

Más opciones, la compilación a mano y cómo ejecutar DEsk en una ventana están en
[Compilar](#build) y [Ejecutar](#run).

## Qué hay en el escritorio

Nada de esto es un símbolo de una cosa en un escritorio. Como en el esqueuomorfismo
realista de iOS 6, cada cosa se dibuja para que parezca el objeto real puesto
ahí -- su material, la luz que le da, su sombra y el desgaste del uso.

- **Las ventanas son papel.** Cada ventana está sobre una hoja color crema con fibra de verdad,
  grosor y una esquina doblada. Deja el puntero sobre la esquina y se
  levanta para mostrar lo que hay impreso en el reverso: **Doblar** (minimizar: se dobla
  como una carta y se deja en el escritorio, bajo las ventanas, como queda el papel que se
  deja ahí), **Desdoblar / Volver a doblar** (maximizar y restaurar) y **Tirar** (cerrar:
  se arruga en una bola y se tira).
  Al arrastrar un borde sale más papel de detrás de la hoja.
  Debajo de eso, en el reverso de la esquina: **Pisapapeles** (la hoja se queda
  encima de las demás), **Papel de calco** (se ve a través de ella), **Favorito** (a
  los favoritos de la estantería) y **Fotocopiar** (lo que hay en ella, guardado y en
  el portapapeles). Esquinas de las ventanas, en Ajustes del shell, elige cómo va la esquina:
  Enrollada sobre la hoja, como está hecha; Sencilla, con las marcas en el
  encabezado de la hoja; o Clásica, como en la v0.1. La primera ventana de un programa aparece
  donde se cerró la última.
- **El cajón es el dock.** Tira del tirador de latón (o pulsa `Super+D`).
  ¿Hay una ventana encima del tirador? Haz clic en su borde inferior y se levanta
  del tirador; otro clic la vuelve a bajar.
  Guarda lo que pongas en él: cualquier app, o una ventana doblada. De
  serie trae los programas estándar de DEsk (más abajo) y un destornillador que
  abre Ajustes del shell.
- **La estantería guarda tus apps** (`Super+A`, o la placa TODAS LAS APPS).
  Cada categoría es una carpeta de anillas cuyas hojas se abren en abanico desde una sola anilla.
  Toma una hoja y se lleva hasta el escritorio, donde la ventana de la app
  se abre sobre ella. Al final de la fila hay un **libro índice TODAS LAS APPS**:
  todos los programas de la A a la Z, con pestañas de índice y una línea en lo alto de la
  página para escribir (los métodos de entrada mediante IBus funcionan).
- **El espacio de juegos** está en la pared a la derecha de la estantería (el letrero JUEGOS
  bajo el reloj, o `Super+G`): una tele y, debajo, un estante bajo donde
  tus juegos están de pie como juegos en caja -- los de los lanzadores de juegos que tengas,
  y cualquier programa que pongas ahí. Saca una caja y se abre como un libro
  (cuánto tiempo has jugado, una nota tuya); lleva su disco a la
  consola y entras en la tele, con el juego en toda la pantalla, mientras el
  escritorio de detrás descansa. La tecla Super sola te saca otra vez, y un clic en
  la tele te devuelve dentro. JUEGOS, en Ajustes del shell, ajusta la tele, las otras pantallas,
  el tearing y la frecuencia de refresco variable, y una tecla para pulsar y hablar.
- **El buzón es el centro de notificaciones** (`Super+N`). Las cartas muestran el
  remitente y el asunto, y una carta que se saca queda en el escritorio, donde
  puedes llevarla a cualquier parte, o hacer clic en ella para guardarla.
  En la esquina de una carta, Leer la abre delante del buzón y, si hay dos
  o más, Tirar todas las tira todas; cuelga la tarjeta NO MOLESTAR en
  el buzón y las cartas llegan sin hacer ruido. Cuando hay un DEsk más nuevo, una
  carta lo dice, y su Update ejecuta el instalador por ti (una vez al día DEsk
  lee la lista de sus versiones en github.com y no envía nada; Ajustes del
  shell lo desactiva).
- **El Panel de control** (`Super+C`) es una máquina de la época de las válvulas empotrada en el
  fondo del escritorio: medidores de verdad, un mando de volumen, palancas de red y
  Bluetooth, un deslizador para la lámpara de la habitación y otro para la retroiluminación
  de la propia pantalla (en un portátil, mediante logind; las teclas de brillo también funcionan),
  una llave para desbloquear los botones de encendido, y la bandeja del sistema como tiras de papel
  debajo (si no caben todas, la rueda desliza la fila).
- **Un calendario de mesa, un bloc de notas y un reloj** están en el estante. El
  calendario tiene un cuaderno de planes y tareas, y las notas se despegan y
  se pegan en el día. El bloc de notas se baja del mismo modo y se escribe
  en él (IBus también funciona ahí); sus hojas pasan por encima del alambre. El reloj
  muestra los segundos en pequeño junto a los minutos, bajo dos pilotos que se encienden
  solo mientras se usa una cámara o un micrófono.
  Entre las páginas que pueden mostrar las teclas del reloj hay una ALARMA, y un día del
  cuaderno del calendario puede tener más de cinco tareas.
- **La puerta de entrada está en el mundo real.** La puerta de la pantalla de bloqueo tiene
  la luz de la hora -- el sol calculado a partir de la ciudad de tu zona horaria, la
  lámpara del porche encendiéndose al anochecer -- y, si le dejas preguntar a open-meteo.com por
  el tiempo de esa ciudad (solo se envían su latitud y su longitud), el
  tiempo: la lluvia oscureciendo el ladrillo y cayendo en rayas ante la lámpara, la nieve
  posándose en lo que mira hacia arriba, niebla, relámpagos. Y ciertos días del
  año la puerta y el reloj tienen algo más para ti -- no hay ningún
  ajuste para ello; lo que es, lo verás ese día (dale a Ajustes del shell
  tu cumpleaños, y ese es uno de ellos). Esc lo detiene.
- **Luz.** La habitación (escritorio, estante, consola, buzón) se traza con rayos en la
  GPU (GLES 3), con un trazador en la CPU como alternativa, y se guarda en caché para cada tamaño
  de pantalla. Todo lo que se dibuja encima lo ilumina la misma lámpara. Al iniciar sesión la habitación
  empieza a oscuras y la lámpara se enciende a medida que se prepara, mientras el reloj
  cuenta en un rojo encendido cuánto lleva.
- **Los tamaños van en puntos.** Una pantalla más grande es un escritorio más grande, no cosas
  más grandes.
- **Más de una pantalla.** El escritorio está en una pantalla; cada una de las otras muestra
  más tablas del escritorio, que continúan a partir de él, para dejar ventanas encima. Una
  ventana nueva aparece en la pantalla donde está el puntero, Desdoblar y la pantalla
  completa llenan la pantalla en la que está la ventana, una ventana doblada ahí queda
  doblada en la parte delantera de esa pantalla, y nada de lo que hace la pantalla
  del propio escritorio -- el cajón, volverse hacia la estantería -- mueve lo que hay en
  las otras ni lo deja fuera de tu alcance. Una pantalla que se quita deja sus
  ventanas en una de las que quedan.
- **Más de un escritorio**, cuando los quieras (Escritorios, en Ajustes del shell): hasta
  cuatro, uno al lado del otro, con una pestaña de cuero para cada uno en el borde izquierdo de la pantalla.
  Una pestaña, `Super+1` a `4`, o tres dedos sobre el escritorio despejado deslizan la
  fila con todo su papel, mientras lo que está al fondo se queda donde
  está.
- **El panel táctil es una mano.** Tres dedos hacen con la ventana que está bajo el
  puntero lo que hace una mano en una pantalla táctil -- lanzada a un lado, queda en
  esa mitad; hacia abajo, se dobla; hacia arriba, las ventanas se extienden; al juntar los dedos,
  se tira -- y cuatro se vuelven hacia el cajón, la estantería, el Panel de
  control y el buzón. Los pellizcos llegan a los programas, para hacer zoom.
- **Hazlo tuyo.** DISPOSICIÓN, en Ajustes del shell, abre el plano: el escritorio
  dibujado en hojas de papel de plano puestas encima. Lleva el Panel de control,
  el reloj o el buzón al sitio de otro; monta el Panel de control
  (su tapa, interruptores, piezas y tamaños, y botones tuyos),
  y el reloj (su caja, su pantalla y sus teclas); ordena y colorea las carpetas,
  y elige lo que hay en el estante bajo de la estantería, entre ello portarretratos con
  tus propias fotos; haz el cajón más largo o más profundo. Firma el
  cajetín y el escritorio se construye así. Ajustes del shell también cambia de sitio la
  lámpara (delante a la derecha, delante a la izquierda o en medio), hace el escritorio de madera, metal,
  plástico o piedra, y elige la puerta de entrada.
- **Las apps de X11** funcionan mediante Xwayland, y las ventanas que dibujan su propio marco
  también quedan sobre papel.
- **El bloqueo de pantalla es la puerta de entrada** (`Super+L`, o logind): llegas
  andando hasta ella de noche, tan cerca como para tocarla, trazada en 3D con sus propias
  lámparas y sombras suaves. Tu foto y tu nombre están en el letrero colgado en
  ella, la contraseña se escribe en la placa de latón, con la llave al lado; al pulsar
  Intro (o hacer clic en la llave) te inclinas y giras la llave. Si te deja entrar,
  gira, la puerta se abre, entras en la habitación y te sientas
  al escritorio; si te dice que no, no gira. Bloquear es lo mismo
  al revés -- fuera de la habitación, la puerta cerrada, la llave girada -- desde
  `Super+L` o el botón azul BLOQUEAR del Panel de control. Se comprueba con
  PAM, como al iniciar sesión.
- **Siete idiomas.** Todo lo que DEsk imprime por sí mismo, y los nombres de los
  programas, están en inglés, japonés, chino (simplificado), coreano,
  español, francés o alemán: el de la configuración regional, o `language = en | ja | zh |
  ko | es | fr | de` en `~/.config/desk/shell.conf` (o la app Ajustes del
  shell), y cambian en directo. El calendario se imprime como uno de los que se venden allí,
  y el chino y el coreano se componen con su propio corte de las fuentes CJK.

## Programas estándar

DEsk está pensado para instalarse como un entorno de escritorio completo, como GNOME o KDE, así que
elige un programa estándar para cada tarea que tiene el escritorio: un terminal, un navegador
web, un gestor de archivos y un editor de texto. Las cosas del cajón y
`Super+Enter` los abren. Para cada tarea, el primero de estos que esté instalado:

1. `app.terminal`, `app.browser`, `app.files`, `app.editor` en `shell.conf`
   (un id de `.desktop`),
2. las listas de aplicaciones predeterminadas en el orden de freedesktop.org:
   `~/.config/desk-mimeapps.list` (solo DEsk), `~/.config/mimeapps.list`
   (lo que escribe Programas predeterminados de Ajustes del shell, xfce4-mime-settings) y
   las mismas dos en las carpetas del sistema, terminando con el
   `desk-mimeapps.list` que se instala con DEsk -- las mismas respuestas que dan xdg-open
   y GIO,
3. el conjunto estándar, primero los programas GTK clásicos: Xfce Terminal, Firefox
   ESR, Thunar, el Cuaderno de DEsk (después MATE Terminal, Caja, Mousepad, etc.),
4. cualquier programa archivado en la categoría correcta.

## Un recorrido

| | |
| --- | --- |
| ![La esquina doblada de una ventana, con Doblar, Desdoblar y Tirar en el reverso](docs/screenshots/corner.jpg) | ![El cajón abierto bajo el escritorio, con sus cinco cosas sobre fieltro verde](docs/screenshots/drawer.jpg) |
| La esquina de cada ventana: Doblar, Desdoblar, Tirar. | El cajón: el dock. |
| ![Una ventana doblada como un sobre y dejada en el escritorio](docs/screenshots/folded.jpg) | ![La estantería: ocho carpetas, el libro TODAS LAS APPS, el calendario, el bloc de notas, el reloj y el buzón](docs/screenshots/bookcase.jpg) |
| Una ventana doblada, sobre el escritorio bajo las demás. | La estantería detrás del escritorio. |
| ![El libro TODAS LAS APPS abierto por la A a la D](docs/screenshots/book.jpg) | ![El libro TODAS LAS APPS buscando "term"](docs/screenshots/book-search.jpg) |
| TODAS LAS APPS, todos los programas de la A a la Z ... | ... y una línea para escribir. |
| ![El Panel de control: medidores, palancas, el mando de volumen y las teclas de encendido](docs/screenshots/control-panel.jpg) | ![El buzón, abierto, con cartas dentro](docs/screenshots/post-box.jpg) |
| El Panel de control. | El buzón: las notificaciones. |
| ![El calendario de mesa en octubre, junto a su carpeta de notas adhesivas](docs/screenshots/calendar.jpg) | ![Ajustes del shell, pestaña Sistema: cada fila nombra el programa que abre](docs/screenshots/shell-settings.jpg) |
| El calendario de mesa y sus notas. | Ajustes del shell. |

## Documentación

- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) -- cómo está hecho DEsk: los
  programas, el compositor, la habitación trazada con rayos, los hilos, los archivos.
- [docs/MODDING.md](docs/MODDING.md) -- cambiar DEsk: palabras e idiomas,
  ajustes, programas prestados, sonidos, la habitación, las cosas del escritorio.
- [docs/CONFIGURATION.md](docs/CONFIGURATION.md) -- cada ajuste, archivo y
  variable de entorno.
- [RELEASE-NOTES.md](RELEASE-NOTES.md) -- qué hay en v0.3 y en las versiones anteriores,
  y lo que se sabe que todavía no funciona.

## Como entorno de escritorio

DEsk dibuja el escritorio; el trabajo que se hace en él se hace con software libre que
ya existe. Llega a estar completo tomando prestado, y mantiene una línea firme
entre lo que hace y lo que toma prestado:

| | DEsk lo hace | ambos: DEsk lo dibuja, otro hace el trabajo | prestado |
| --- | --- | --- | --- |
| qué | lo que se dibuja como la habitación y se maneja como sus cosas; lo que solo puede hacer el compositor | | programas, paneles de ajustes del sistema, ayudantes en segundo plano |
| ejemplos | las ventanas como papel, el cajón, la estantería, el reloj, el Panel de control, el buzón, la puerta de entrada, el calendario y el bloc de notas, la calculadora, el cuaderno (un editor de texto); el teclado, el puntero y sus teclas (también las de volumen y multimedia), las pantallas y su encendido, recordar su disposición, la inactividad, el bloqueo; Ajustes del shell | el mando de volumen y el silencio (PipeWire/PulseAudio), el brillo (logind), las palancas de Wi-Fi y Bluetooth, el buzón (el escritorio es el demonio de notificaciones), las tiras de la bandeja (los elementos propios de los applets), la página MÚSICA del reloj (MPRIS), las capturas de pantalla (grim para la pantalla entera y la ventana del frente; la cámara de Print recorta las suyas de las pantallas congeladas), las grabaciones (el escritorio entrega los fotogramas de la pantalla; ffmpeg hace el vídeo), el método de entrada (un puente a IBus) | conexiones de red, dispositivos Bluetooth, dispositivos de sonido, disposición de las pantallas, impresoras, el aspecto de otros programas, programas predeterminados, discos, agente de polkit, llavero, portales -- y los propios programas |

La regla para los casos nuevos: hacer lo que se dibuja como parte de la habitación, lo que solo
se puede hacer dentro del compositor, y una herramienta para el escritorio donde encaje en ese
mundo (la calculadora, el cuaderno), dejando las prestadas para elegir;
si no, buscar un programa existente que
funcione tal cual bajo un compositor wlroots, y hacer algo solo como
último recurso. No se usan System Settings de KDE ni kcmshell (que no funcionan fuera de
Plasma), los diálogos solo para X11 de Xfce y MATE, ni los diálogos de pantalla y
apariencia de Xfce (que necesitan xfsettingsd, y xfsettingsd sobrescribe
GSettings con los valores predeterminados de Xfce al arrancar).

```sh
sudo sh scripts/install_debian.sh     # DEsk and the whole set (install_ubuntu.sh, install_arch.sh, install_fedora.sh, install_opensuse.sh)
sh scripts/install-desktop.sh         # only the programs (shows them, then asks for sudo)
sh scripts/install-desktop.sh --extras   # and the office suite, mail...
```

`install-desktop.sh` funciona con apt, dnf, pacman y zypper. En Debian y
Ubuntu el mismo conjunto también es un paquete:
`equivs-build packaging/debian/desk-desktop.equivs`.

| Para | Lo que viene |
| --- | --- |
| terminal, archivos, texto | Xfce Terminal, Thunar (con tumbler y thunar-volman), el Cuaderno de DEsk (también se instala Mousepad) |
| la web | Firefox (Firefox ESR en Debian, el snap en Ubuntu) |
| imágenes, documentos, música y vídeo | Ristretto, Atril, Parole |
| herramientas | Engrampa, GNOME Disks |
| redes, Bluetooth, sonido | NetworkManager con su applet y su editor, Blueman, PipeWire, pavucontrol |
| pantallas, aspecto, predeterminados | los ajustes de pantalla de Xfce (xfce4-display-settings, abierto mediante `desk-display-settings` de DEsk; si no, wdisplays), nwg-look (GNOME Tweaks en Ubuntu 24.04 y Fedora), los ajustes MIME de Xfce |
| impresión | system-config-printer, CUPS |
| avisos | udiskie (memorias USB montadas, con una carta), poweralertd (batería baja; batsignal en Arch; ninguno en Fedora ni openSUSE), package-update-indicator (actualizaciones; Debian y Ubuntu) |
| cuidar de la máquina | Disk Usage Analyzer (baobab), la fecha y hora y los usuarios de LXQt (con sus traducciones, lxqt-admin-l10n, en Debian y Ubuntu; no en openSUSE), Mugshot (tu nombre y tu foto), Seahorse (contraseñas y claves; donde está instalado KWallet, él guarda las contraseñas, no se añade gnome-keyring, y Debian y Ubuntu reciben KWallet Manager en lugar de Seahorse), Software de GNOME (añadir y quitar programas), Déjà Dup (copias de seguridad), Xfce Task Manager, CPU-X (acerca de este ordenador) -- cada uno en los siete idiomas; donde uno no está instalado, se abre en su lugar el que se usaba antes (QDirStat, gnome-packagekit, Back In Time, hardinfo2); no hay Mugshot en Fedora |
| contraseñas | el agente de polkit de MATE, GNOME Keyring |
| fontanería | xdg-desktop-portal (wlr, gtk), Xwayland, xdg-user-dirs, xdg-utils, wl-clipboard, grim, ffmpeg, curl |
| aspecto | el tema de plataforma GTK de Qt, para que los programas Qt combinen con los GTK |
| escritura y fuentes | IBus (y Mozc para japonés), Noto (CJK, emoji), las URW base 35, Klee One (no en Arch, Fedora ni openSUSE) |
| `--extras` | LibreOffice (dibujado con GTK), Thunderbird, Galculator, Xfce Task Manager, Simple Scan |

Los programas GTK clásicos de Xfce y MATE van primero porque son el
tipo de ventana para el que está cortado el papel del escritorio -- una barra de menús, herramientas sencillas y
el documento -- y son ligeros, arrancan rápido y funcionan en Wayland tal
cual. GTK 3 pide su marco al compositor mediante el protocolo
server-decoration de KDE, así que quedan sobre el papel de DEsk con su encabezado
impreso y sin barra de título de GTK. Las ventanas con barra de cabecera (los programas de GNOME,
Firefox) conservan su propio marco, dentro de un margen de papel.

Ajustes del shell (`desk-settings`) contiene los ajustes propios de DEsk -- las ventanas, el
tamaño de las cosas, cuánto se dibuja, el idioma, el reloj, tu cumpleaños y el
tiempo, cuándo se apaga
la pantalla y si entonces se bloquea el escritorio -- en su pestaña Shell, y en su pestaña
Sistema, filas que abren los programas prestados (red, Bluetooth, sonido, pantallas, impresoras, el aspecto
de otros programas, programas predeterminados, discos, uso del disco, perfiles de color, el
método de entrada, fecha y hora, tu nombre y tu foto, usuarios, contraseñas y claves,
añadir y quitar programas, copias de seguridad, qué está haciendo el ordenador y el
Índice de experiencia), primero los programas de aspecto clásico, cada uno con el
icono propio del programa y su nombre -- "Pantallas (wdisplays)" -- para que veas qué hace
el ajuste. Una fila cuyo programa no está instalado se imprime tenue, con el
paquete que hay que instalar, con el nombre de esta distribución. Las dos pestañas están en la
hoja como las pestañas de índice de una carpeta, y en cada bolsillo hay un bloc de anillas de alambre
con una hoja para cada parte del formulario y una nota adhesiva en el
borde de cada hoja; al tomar una nota, las hojas pasan por el alambre hasta ella, como en el
calendario de mesa (también con Page Up y Page Down). Al cambiar de pestaña (un clic, Ctrl+Tab o
Ctrl+Page Up/Down) el otro bloc sube desde abajo, saliendo de la carpeta, y
el bloc sube del mismo modo cuando se abre la ventana. Tus ajustes se guardan
en `~/.config/desk/shell.conf`, que Ajustes del shell escribe la primera vez que
cambias uno (también puedes escribirlo tú); hasta entonces valen los predeterminados de la máquina
(`/etc/xdg/desk/shell.conf`, del instalador) y los propios de DEsk. Todos los
ajustes están en [docs/CONFIGURATION.md](docs/CONFIGURATION.md).

Iniciado como sesión (`desk-session`, desde una pantalla de inicio de sesión), DEsk le dice a
D-Bus y a systemd dónde está su pantalla, ejecuta las entradas de inicio automático XDG
(dejando fuera las que se pelearían con él, como otro demonio de
notificaciones o un bloqueador de pantalla de X), e inicia un agente de autenticación, el
llavero, el método de entrada y el applet de red con el programa libre
que haya instalado para cada uno. Los candidatos del método de entrada aparecen bajo
el texto que se está escribiendo -- tanto en la ventana de un programa como en las páginas del propio escritorio --
y no se quedan con las teclas. Apaga la pantalla cuando no hay nadie en el
escritorio (bloqueándolo antes, por defecto), deja que los reproductores de vídeo la mantengan encendida, y
habla wlr-output-management (wdisplays, wlr-randr, kanshi), recordando la
disposición de una herramienta de pantallas para cada conjunto de pantallas; una pantalla que se apaga ahí
se puede volver a encender ahí. Cerrar la sesión, reiniciar
y apagar piden primero a cada ventana que se cierre, para que un programa con trabajo
sin guardar pueda preguntar por él; una ventana que no se cierra lo detiene y se pone
delante.

Ajustes del shell también ajusta lo que solo puede un compositor Wayland: tocar para hacer clic,
desplazamiento natural, velocidad del puntero y botones para zurdos (mediante libinput),
la distribución del teclado, una segunda distribución y las teclas que cambian a ella, y la repetición
de teclas -- aplicado al momento a lo que esté conectado.

Cuánto dibuja el escritorio también es un ajuste, Gráficos: Ultra (la habitación trazada
más fina, y más ancha donde puede una GPU, y nada se dibuja más basto mientras se mueve),
Alto (tal como está hecho, el predeterminado), Medio, Bajo,
y 2D básico -- para una máquina sin GPU o una máquina virtual que dibuja
con su CPU: sin sombras, sin fundidos, desenfoques ni movimiento, nada trazado con rayos
mientras se mueve, y la habitación trazada una vez, pequeña y sencilla. Con dos núcleos de CPU
sin GPU el primer arranque pasa de casi diez minutos a más o menos un cuarto
de minuto, y un fotograma de 2 ms a 0,5 ms. El instalador echa un vistazo rápido
a la máquina (`desk-index --suggest`: los gráficos, o el procesador, durante un
par de segundos, los hilos y la memoria, y cuánto tarda el procesador
en dibujar una hoja de papel doblándose) y elige el nivel para ella, como el predeterminado
de la máquina (`/etc/xdg/desk/shell.conf`); la elección propia de cada usuario manda.

Donde la pantalla la dibuja el procesador -- sin GPU, una máquina virtual sin
3D, una GPU sin su controlador -- el escritorio funciona en 2D básico a menos que elijas
tú un nivel, y lo dice: una carta en el buzón (revisa los controladores
gráficos, o la configuración de la máquina virtual) y una línea en rojo junto a Gráficos
en Ajustes del shell. 2D básico es el mismo escritorio con sus efectos desactivados, no un
segundo escritorio, con su habitación trazada a una muestra por píxel y suavizada; lo que se lee en
él -- texto, cifras, botones, agujas -- se dibuja a la resolución propia de la pantalla
en todos los niveles, y solo la habitación es tan pequeña como el nivel. Y un primer
arranque, que traza la habitación desde cero, deja una carta en el centro del
escritorio que dice que puede tardar uno o dos minutos, más en algunas máquinas, y que
mientras tanto se puede usar el escritorio.

Está pensado para seguir siendo ligero en máquinas antiguas. Medido en una máquina limitada
a más o menos el ritmo de un portátil de 2010 (un cuarto de núcleo en cada uno de dos núcleos, 2 GB, sin
GPU para la habitación): un inicio de sesión posterior muestra el escritorio en menos de medio segundo y
tiene la luz encendida en 1,4 s; el primerísimo, que tiene que trazar la habitación
con el procesador, muestra un primer aspecto suave y la luz en menos de siete
segundos en lugar de un minuto y medio a oscuras; doblar una hoja cuesta
5 ms por fotograma en Bajo. La habitación trazada se conserva entre actualizaciones, y el papel en
movimiento se dibuja más fino o más basto según el nivel (entero en Alto, a la mitad en Bajo).

Los programas del escritorio también van vestidos para él: los iconos propios de DEsk, dibujados para parecer
las cosas reales puestas sobre el escritorio, como los dibujaba iOS 6 -- carpetas
de cartulina manila con papeles dentro, una página mecanografiada con la esquina doblada, una
carta firmada con tinta azul, un libro de cuentas, diapositivas en sus marcos, fotos instantáneas,
un disco de vinilo saliendo de su funda, una claqueta, una caja de cartón precintada para un
archivo comprimido, un mazo de tarjetas perforadas para un programa, un bloque de tipos de madera para una
fuente, una papelera de alambre que se ve a través, un globo de latón para la red, una
unidad en su carcasa de aluminio -- con el grano del papel, la cartulina, la madera y el
metal cepillado y las sombras que proyectan; y un tema GTK de papel, tinta y
latón, para GTK 3 y GTK 4 (el de GTK 4, de VKOWinHecker201). Se aplican
en una capa de dconf propia de DEsk por encima de la del usuario, para que otro entorno de escritorio en la
misma máquina conserve su aspecto.

Los programas hechos con libadwaita (la mayoría de los de GNOME, como Files y
Calculator) no siguen los temas GTK. Para ponerlos también sobre papel, añade esta
línea a `~/.config/gtk-4.0/gtk.css` (entonces se aplica en todos los entornos de escritorio que
uses; quita la línea para deshacerlo, y si DEsk se instaló con otro
`--prefix`, la ruta está bajo ese):

    @import url("file:///usr/local/share/themes/DEsk/gtk-4.0/paper.css");

Cuando algo del escritorio se atasca: Ctrl+Alt+Del dos veces guarda todo lo
propio del escritorio y lo vuelve a dibujar todo (las ventanas se quedan como están);
tres veces cierra la sesión. `desk-ctl reset` y `desk-ctl logout` hacen lo mismo desde
un terminal u otro VT.

### El Índice de experiencia de DEsk

`desk-index` puntúa la máquina en lo que el escritorio le pide, como hacía el
Windows Experience Index: procesador, memoria, gráficos 2D (el dibujo propio
del escritorio), gráficos 3D (el shader de la habitación, comparado con la CPU) y
disco, cada uno de 1,0 a 9,9, en medidores con aro de latón; la puntuación base es la más baja.
`desk-index --text` imprime lo mismo en un terminal.

## Requisitos

La forma más sencilla es el instalador de tu distribución (más abajo), que
lo trae todo. Para compilarlo tú:

- wlroots 0.18 (Debian 13 lo tiene, Fedora 43 y posteriores como `wlroots0.18`, openSUSE
  Tumbleweed como `wlroots-0_18`;
  Ubuntu 24.04 tiene 0.17, Ubuntu 26.04 solo 0.19 y Arch solo 0.20, así que los
  instaladores compilan 0.18.3 desde su versión publicada en `/opt/desk-wlroots`, que usa
  solo DEsk mediante su ruta de ejecución)
- wayland, wayland-protocols, xkbcommon, cairo, pixman, fontconfig, libdrm, PAM
- libsystemd (opcional): el demonio de notificaciones y la bandeja del sistema.
  Compila con `-Dpost=disabled` para dejarlos fuera.
- libpulse (opcional): los sonidos del escritorio (`-Dsound=disabled`)
- libinput (opcional): ajustes del panel táctil y del ratón
- EGL, GLES, gbm (opcional): trazar la habitación con rayos en la GPU. Sin ellos
  lo hace la CPU.
- Xwayland y xcb (opcional): apps solo de X11.
- Fuentes: las URW base 35 (`fonts-urw-base35`) y Noto CJK
  (`fonts-noto-cjk`); `fonts-klee` para el bloc de notas.
- En tiempo de ejecución: `grim` para las capturas de pantalla, `ffmpeg` para las grabaciones, `curl` para el tiempo en la puerta.

### Mínimo y recomendado

Medido con la CPU, la GPU y la memoria recortadas (`systemd-run` CPUQuota y
MemoryMax, `taskset`; anidado, 1440x900, los mismos movimientos de mano en cada prueba).
Una vez trazada la habitación, ni siquiera un núcleo sin GPU perdió fotogramas; un
fotograma cuesta unos 2 ms. Solo el primer inicio de sesión traza la habitación: 6-9 s con
GPU, unos minutos sin ella, ya que la habitación se monta a partir de imágenes hechas de
antemano (luego queda en caché).

| | mínimo | recomendado |
| --- | --- | --- |
| CPU | 2 núcleos x86-64 (con 1 funciona) | 4 núcleos o más |
| memoria | 4 GB (DEsk en sí unos 370 MB sin GPU, 530-700 MB con ella, hasta unos 900 MB en Ultra a 1920x1080) | 8 GB o más |
| GPU | no hace falta (un primer inicio de sesión largo) | OpenGL ES 3.0 con GBM (Mesa Intel, AMD, Nouveau; SVGA3D de VMware) |
| pantalla | 800x600 (toda la habitación se encoge; las etiquetas pequeñas se vuelven muy pequeñas) | 1366x768 o más (1440x900 es el tamaño para el que se diseñó) |
| disco | unos 1,5 GB (`--bare`; `--no-apps` añade lo que abre Ajustes del shell) | 2,5-3 GB con el conjunto completo |
| sistema | Debian 13, Ubuntu 24.04 / 26.04 LTS, Arch Linux, Fedora 43 / 44, openSUSE Tumbleweed | lo mismo |

La memoria es lo que ocupaba DEsk en sí tras 10-40 minutos de uso (anidado, la
pantalla compuesta en la CPU; 2026-12-02). Se estabiliza en pocos
minutos y se queda ahí.

<a id="build"></a>
## Compilar

```sh
meson setup build
meson compile -C build
```

<a id="run"></a>
## Ejecutar

Dentro de tu sesión actual, como una ventana:

```sh
./build/desk -s foot
```

Como sesión propia, elegida en la pantalla de inicio de sesión (GDM, SDDM, LightDM,
Plasma Login Manager), usa el instalador de tu sistema
([Instalar](#install)). Los cinco aceptan las mismas opciones:

```sh
sudo sh scripts/install_debian.sh              # or install_ubuntu.sh, install_arch.sh, install_fedora.sh, install_opensuse.sh
sudo sh scripts/install_debian.sh --no-apps    # DEsk, what it needs and what Shell Settings opens
sudo sh scripts/install_debian.sh --bare       # DEsk and what it needs, no programs (containers)
sudo sh scripts/install_debian.sh --prefix /opt/desk
sudo sh scripts/install_debian.sh --no-boot-screen   # leave the computer's start as it is
```

`sh scripts/install_session.sh` elige el adecuado por sí solo y guarda lo que
dice en `~/.local/state/desk/install.log`. Cada instalador hace lo mismo
(se reconocen derivadas como Mint, Pop!_OS, EndeavourOS, Manjaro, CachyOS y Nobara):
paquetes, una compilación release en `build-install`, el archivo PAM, la entrada de inicio de sesión,
la pantalla de arranque de DEsk, y la eliminación de lo que dejó el nombre antiguo, DeskWM
(tras preguntar). La pantalla de arranque es un tema de Plymouth, `desk-clock`: el reloj
del escritorio contando a oscuras mientras arranca el ordenador. Donde Plymouth ya muestra
el arranque, se cambia a ella la primera vez (`--no-boot-screen` solo la deja
instalada).
Todos los programas que abre la pestaña Sistema de Ajustes del shell se instalan, con `--no-apps` o
sin él, y al final `desk-settings --check` lista lo que abre cada fila (o
qué paquete lo traería).
En otras distribuciones, instala los requisitos y ejecuta `scripts/install.sh`.
O desde una TTY: `desk-session`.

Para actualizar, consigue la copia nueva y vuelve a ejecutar el instalador del mismo
modo ("this updates it", dice): lo instalado se reemplaza, la última compilación
se reutiliza (o se hace de nuevo cuando no se puede), y tus ajustes y la habitación trazada
se quedan. Todo lo que dice el instalador también se guarda en
`~/.local/state/desk/install.log` (lo de la última ejecución) -- lo que hay que mirar, o
enviar, si se detiene a medias. Una copia hecha para pasarla a otros lleva SHA256SUMS,
y el instalador comprueba cada archivo con él antes de compilar: una copia dañada
por el camino dice qué archivos están mal y se detiene (cópiala otra vez; si una copia nueva
también está dañada, sospecha de la memoria o del disco de la máquina -- memtest86+). Con una
configuración regional japonesa se sugiere el conversor Mozc entre los programas; IBus en sí
se instala para todos, pero solo se ejecuta para idiomas que se escriben con un método
de entrada, o cuando hay uno configurado.

El primer arranque con un tamaño de pantalla nuevo pasa un rato trazando con rayos la
habitación, en la GPU con la que se dibuja la pantalla: primero el escritorio, luego la estantería,
el Panel de control y el buzón, cada uno listo para volverse hacia él en cuanto su
imagen lo está, y por último las animaciones de los movimientos de cámara hacia ellos (hasta que una animación
está hecha, el paso a su vista es un corte). Cada parte se guarda en caché al terminarse, así que un
primer arranque interrumpido sigue donde se quedó. Lo que DEsk dice mientras funciona se
guarda en `~/.local/state/desk/session.log` (la sesión anterior en
`session.log.old`); sus líneas `desk: room:` dicen en qué se trazó la habitación
y cuánto tardó cada parte -- lo que hay que enviar si un arranque es lento. Una GPU
se prueba una vez, en un proceso hijo, antes de trazar la habitación en ella; una que
falla dice por qué (`failed its trial: ...`), y el procesador traza la habitación
en su lugar -- con la calidad de Alto aunque se haya elegido Ultra, porque Ultra
le corresponde trazarlo a una GPU.

## Teclas

| Tecla | |
| --- | --- |
| `Super+Enter` | terminal |
| `Super+Q` / `Alt+F4` | cerrar la ventana enfocada |
| `Super+M` | doblar / desdoblar la hoja enfocada |
| `Super+D` | abrir / cerrar el cajón |
| `Super+A` | levantar la vista hacia la estantería |
| `Super` (sola) | lo mismo que `Super+A`, cuando se pulsa y se suelta sin otra tecla, clic ni rueda entre medias (sin mantenerla más de un segundo y medio, no mientras una ventana haya pedido todas las teclas, en la puerta de entrada, ni mientras se está escribiendo en algo del escritorio). Ajustes del shell, en Teclado y puntero, lo desactiva |
| `Super` mantenida un momento | la tarjeta de teclas: las teclas del escritorio tal como las tiene shell.conf, también las tuyas, impresas en una tarjeta; al soltarla, se va |
| `Super+C` | el Panel de control |
| `Super+N` | el buzón |
| `Super+G` | el espacio de juegos; en un juego, sale a la pared, y lo mismo otra vez para volver a entrar (también el botón de inicio de un mando) |
| `Super+F` | la ventana enfocada en toda la pantalla, y de vuelta (juegos) |
| `Super+Left` / `Super+Right` | la ventana enfocada en la mitad izquierda / derecha de su pantalla; la misma tecla otra vez la devuelve (o suelta una ventana en el borde izquierdo o derecho de la pantalla) |
| `Alt+Tab` (con Alt pulsada) | todas las ventanas extendidas sobre el escritorio, también las dobladas, cada una con una etiqueta con el icono y el nombre de su programa; `Tab` y `Shift+Tab` las recorren empezando por la última usada, las flechas van a la siguiente en esa dirección, o señala una. Suelta Alt (o `Enter`, o haz clic) para ir a ella, `Esc` (o haz clic en el escritorio) para volver a dejarlas. Un `Alt+Tab` rápido vuelve a la ventana anterior, sin extenderlas |
| `Super+Tab` / `Alt+F1` | recorrer las ventanas (una en toda la pantalla vuelve primero a su hoja); las dobladas, en el escritorio o en el cajón, se desdoblan cuando les toca |
| `Esc` | volver al escritorio |
| teclas de brillo | la retroiluminación de la pantalla (o, si no hay, la lámpara) |
| teclas de volumen, silencio y multimedia | el mezclador y el reproductor que está sonando (como la página MÚSICA del reloj) |
| `Print` | una cámara que te llevas al ojo, con la pantalla congelada tal como estaba y vista a través de su visor -- la pantalla un poco más pequeña en la oscuridad, su borde de cristal, la pantallita verde del visor debajo: arrastra un área y la luz cae sobre ella, suelta para disparar. La cámara al pie de la pantalla tiene un dial de modos (un área, una ventana, una pantalla: señala una y haz clic), un temporizador (2 o 10 segundos, con la pantalla para ti mientras tanto) y una palanca de encendido para dejarla. `Enter` o la barra espaciadora es su disparador; `Esc` o el botón derecho la abandona |
| `Shift+Print` | una grabación: la cámara con una cinta dentro (haz clic en la ranura de su parte trasera para meter o sacar una). Su disparador empieza a grabar el área, la ventana o la pantalla, con sonido incluido, y el reloj muestra cuánto lleva; Print otra vez, o un clic en la esfera del reloj, la detiene. Un .mp4 en Videos/Screencasts |
| `Ctrl+Print` / `Alt+Print` | captura de toda la pantalla / de la ventana del frente. Mientras se hace una grabación, cualquier Print la detiene |
| `Super+Shift+S` | lo mismo que `Print`: la cámara llevada al ojo (la tecla que otros escritorios usan para una parte de la pantalla) |
| `Super+L` | bloquear la pantalla: la puerta de entrada; escribe la contraseña, Intro (o haz clic en la llave) |
| `Super+1` ... `Super+4`, `Super+Ctrl+Left` / `Right` | otro escritorio: la fila de escritorios se desliza con todo su papel, mientras el Panel de control, el reloj, el buzón y la placa TODAS LAS APPS se quedan donde están (o haz clic en su pestaña de cuero en el borde izquierdo de la pantalla, o pasa tres dedos por el escritorio despejado) |
| `Super+Shift+Ctrl+Left` / `Right` | la ventana del frente llevada al escritorio anterior o siguiente, y tú con ella: se queda donde está mientras los escritorios pasan por debajo (o suelta una ventana sobre una pestaña: va allí, y tú te quedas) |
| `Super+Esc` / `Alt+Esc` | cerrar la sesión (pidiendo antes a las ventanas que se cierren) |

Las teclas del escritorio se pueden cambiar en `shell.conf`: `shortcut.<action> = <keys>`,
como `shortcut.terminal = Ctrl+Alt+t` (`none` para ninguna tecla). Las acciones y cómo
se escriben las teclas están en docs/CONFIGURATION.md, en "The desk's keys". La
tecla de un atajo no llega a ninguna ventana, ni al bajar ni al subir (sus modificadores sí).

Tus propias teclas inician programas: `launch.<keys> = <program>` en `shell.conf`,
un id de archivo .desktop o una línea de comandos (docs/CONFIGURATION.md, "Your own keys
for programs").

### Lo que hace Ctrl

| Dónde | Teclas | |
| --- | --- | --- |
| la calculadora sobre el escritorio | `Ctrl` + rueda | más grande / más pequeña, una décima por muesca (o tira de su esquina) |
| escribiendo en la calculadora | `Ctrl+C` / `Ctrl+V` | copiar el número mostrado / pegar un número |
| una foto bajo el tapete transparente (con su esquina levantada antes) | `Ctrl` + rueda | más grande / más pequeña, un 6 % por muesca; la rueda sola la gira 3 grados por muesca |
| lo mismo, en una pantalla táctil | un segundo dedo junto al que sujeta la foto | separándolos o juntándolos, más grande o más pequeña; al girar, la foto gira |
| en cualquier sitio | `Ctrl+Print` | una captura de toda la pantalla (`Alt+Print`: la ventana del frente) |
| el bloc de notas | `Ctrl+N` / `Ctrl+Home`, `Ctrl+End` | una hoja limpia / la primera, la última |
| el cuaderno | `Ctrl+N` / `Ctrl+PageUp`, `Ctrl+PageDown` | una página nueva / pasar las páginas |
| el cuaderno | `Ctrl+S` / `Ctrl+Shift+S` / `Ctrl+O` / `Ctrl+E` | guardar / guardar como / abrir / un PDF |
| el cuaderno | `Ctrl+Z` / `Ctrl+Y` (`Ctrl+Shift+Z`) | deshacer / rehacer (lo tecleado y lo escrito a mano, en un solo orden) |
| el cuaderno | `Ctrl+F` / `Ctrl+H` / `Ctrl+G` (`Ctrl+Shift+G`) | buscar / reemplazar / buscar el siguiente (el anterior) |
| el cuaderno | `Ctrl+T` / `Ctrl++`, `Ctrl+-`, `Ctrl+0` | letras de máquina de escribir o escritura a mano / letras más grandes, más pequeñas, como estaban |
| el cuaderno | `Ctrl+W` / `Ctrl+Q` | cerrar / cerrarlos todos |
| la puerta de entrada | `Ctrl+U` | borrar la contraseña escrita |
| en cualquier sitio | `Ctrl+Alt+Del` dos veces / tres veces | el escritorio puesto en orden otra vez / cerrar la sesión |
| una sesión iniciada | `Ctrl+Alt+F1`..`F12` | cambiar de VT |

<a id="reporting-a-problem"></a>
## Informar de un problema

La forma más rápida: ejecuta esto en un terminal (en cualquier entorno de escritorio, o en una consola -- no hace falta
que DEsk arranque) y adjunta el archivo que escribe, `~/desk-report.txt`:

```sh
desk-report
```

Reúne la versión de DEsk, tu Linux, tus tarjetas gráficas con sus
controladores y las pantallas conectadas a ellas, el registro de la última sesión y
si DEsk se colgó, quitando tu nombre de usuario, tu carpeta personal, el nombre de la máquina y
las direcciones de red. Léelo entero antes de enviarlo. Cuenta también
qué hiciste y qué pasó.

Sin él (un DEsk más antiguo, o uno no instalado), adjunta a mano:

- `~/.local/state/desk/session.log` (y `session.log.old` si el problema fue
  en la sesión anterior) -- lo que DEsk dijo mientras funcionaba;
- si el instalador se detuvo, sus últimas líneas del terminal (o
  `~/.local/state/desk/install.log` cuando se ejecutó mediante
  `install_session.sh`).

Los dos son texto plano; revísalos antes de enviarlos. Si el escritorio está atascado,
`desk-ctl reset` desde un terminal (u otro VT) lo vuelve a dibujar todo
sin cerrar tus ventanas.

## Cómo se hizo

DEsk se hizo con ayuda de IA. Gran parte del código y de la documentación
la escribió Claude (el modelo de IA de Anthropic) bajo la dirección del autor:
el autor decidió qué debía ser DEsk y qué aspecto debía tener, lo probó en
máquinas reales y revisó lo que entraba. Los informes y los parches son bienvenidos
igualmente.

## Licencia

[MIT](LICENSE)
