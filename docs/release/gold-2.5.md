# Gold Edition 2.5 — installazione completa

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica il pacchetto completo offline](https://github.com/matteolf/cm0102/archive/refs/tags/v2.5.0-installer.zip).
Estrai **tutto** e avvia **Setup.exe**.

Installer Windows x64 offline: **Gold-Edition-2.5.0-x64-Setup.exe**.
Non richiede Gold 2.0 né aggiornamenti precedenti. Include gioco, immagini,
suoni, database base, cinque database storici preparati, carriere, club storici,
Nick's Patcher/tattiche e i pacchetti giocatori fino agli ultimi aggiornamenti.

La build incorpora `main` db8d4956 e il tag `v2.0.24-player-table` 9d277bad,
compresi mercato/prestiti 2.24 e limiti reali delle allocazioni dei giocatori.
Il lotto cumulativo Italia/Uruguay contiene 3.438 profili con le valutazioni
riviste della 2.23. Il catalogo completo preparato dispone di 584.374 giocatori;
non è una dichiarazione di completezza di ogni rosa storica.

In **Gold Edition Options → Game → Velocita commento**, scegliere con +/-.
La velocità scelta nel match aggiorna anche Gold e viceversa. La scelta viene
salvata e ripresa dopo tattiche, intervallo, match successivo e riavvio.
«Dal match» conserva la modalità nativa finché non viene scelta una velocità.

Chiudere il gioco prima di installare. È possibile usare la cartella Gold
esistente: impostazioni, salvataggi e correzioni locali vengono conservati.
Alla fine «Avvia Gold Edition» è già selezionato. La sincronizzazione del
catalogo continua a dare priorità alle decisioni locali esplicite.

Il pacchetto contiene solo la generazione corrente del catalogo principale
ed esclude gli ZIP moderni già elaborati. Resta il template 3.9.68 necessario
al gioco; gli ZIP personali dell'installazione precedente non vengono cancellati.
L'uninstaller elimina solo i file censiti come installati da questo pacchetto,
lasciando gli eventuali salvataggi e altri file personali presenti nella cartella.

Cinque test automatici mirati passati, compilazione Windows AMD64 e verifica
per hash del contenuto del setup. Nessuna stagione completa giocata su Windows.
Gli errori Database.cpp 6424/index.cpp 5809 del log precedente non sono qui
presentati come riprodotti o risolti: questa modifica riguarda la velocità e
l'integrazione degli aggiornamenti esistenti, come richiesto per la 2.5.
