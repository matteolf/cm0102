# Gold 2.17 — primo lotto di giocatori 1900–1950

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica l'aggiornamento Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.17/downloads/Gold-Update-2.17-Early-Football-x64-Setup.exe).

Richiede **Gold 2.16**. Chiudi il gioco e installa nella stessa cartella.
Avvia **Avvia Gold Edition.lnk**: nelle impostazioni compare **2.17**.
Non serve importare nuovamente ZIP o CSV; il preparatore sincronizza il nuovo
pacchetto e il gioco riprova con l'account corrente se necessario.

Il primo lotto comprende **1.837 profili** da Mondiali, Olimpiadi e biografie:
CA, PA e abilità sono stime per il gioco, distinte dai dati biografici
verificati. Gli attributi dei giocatori già presenti vengono conservati.
Correzioni, eliminazioni locali, salvataggi e formati Gold rimangono invariati.
Il setup conserva il precedente programma in `.before-2.17`.

Fra i nomi selezionati figurano Billy Meredith, José Piendibene, Paulino
Alcántara, Imre Schlosser, Hughie Gallacher, Alex James, Frank Swift,
Adolfo Pedernera, Ángel Labruna, Arsenio Erico, Heleno de Freitas e numerosi
componenti del Grande Torino. I giocatori già presenti vengono saltati.

**1.105** profili hanno una squadra riconosciuta; **732** sono svincolati.
Il lavoro sui club non identificati resta alla prossima sessione: elenco
conservato con giocatori e fonti. I 94 profili con fine carriera documentata
usano quel termine; gli altri 1.743 limitano i nuovi ingressi all'ultima
presenza osservata, senza dichiararla come ritiro. Una persona già attiva
nella partita non viene ritirata forzatamente.

[Elenco dei giocatori e ricerca](../../packaging/early-football/README.md).
Il conteggio effettivo dipende dalle persone già importate sul PC.
Il pacchetto non completa ancora tutte le rose storiche mondiali.

Verifiche: tre test mirati ASan/UBSan (pacchetto con sole aggiunte e decisioni
locali, varianti d'identità, schermata Aggiornamenti), fusione reale con il
catalogo 2.16, build Windows x64 e verifica dei file estratti dall'installer.
L'installazione interattiva su Windows non è stata eseguita.
