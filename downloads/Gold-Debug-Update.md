# Aggiornamento Debug mode

> For a fresh installation or an update, use the [complete Gold Edition 3.1.1 installer](README.md). The material below documents an earlier release.

Chiudi il gioco e avvia `Gold-Debug-Update-1.0.0-Setup.exe`, scegliendo la
cartella della Gold Edition gia installata. Questo e un aggiornamento del
programma: conserva dati, salvataggi e impostazioni, e crea il backup del
programma precedente. Per una nuova installazione completa usare prima il
pacchetto completo indicato nel README, poi questo aggiornamento.

Nel gioco: **Gold Edition Options > Setup > Debug mode**, ultima riga.

- **On**: mostra subito la console dei log.
- **Off**: nasconde subito la console. Non interrompe il log persistente.
- La scelta e salvata in `settings.txt` come `debug_mode = on/off` e vale
  anche al successivo avvio. Il valore predefinito e Off.

`%APPDATA%\cm0102\Gold-diagnostic.log` resta attivo in entrambi i casi.
Nascondere la console non la scollega: riattivandola si conserva la sua
cronologia. Una console ereditata da un terminale esterno non viene nascosta.
Il pulsante di chiusura della console creata dal gioco e rimosso per evitare
che chiuderla termini anche il gioco: per nasconderla usare Debug mode Off.

Verifica: test delle opzioni superato, inclusa persistenza On/Off e default;
prova della schermata originale con clic On e Off; compilazione Windows e
controlli PE, versione, icona e DLL di sistema superati. L'effettiva finestra
console Windows resta da verificare su Windows.
