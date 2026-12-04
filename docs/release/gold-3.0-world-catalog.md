# Gold 3.0: pacchetto completo con catalogo e nazioni corretti

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Installazione completa offline](https://github.com/matteolf/cm0102/archive/refs/tags/v3.0.0-world-catalog-offline.zip).
Estrarre tutto lo ZIP e avviare Setup.exe lasciando accanto installer-data.

Il setup chiede una sola cartella e installa automaticamente la base completa
3.0 e le correzioni successive prima di offrire l'avvio del gioco. Non richiede
Internet o un aggiornamento manuale successivo. Entrambe le fasi vengono
verificate con SHA-256; un errore interrompe il completamento.

Il catalogo corretto è già in main dalla PR #117. Anche una nuova installazione
riceve la correzione permanente del catalogo e delle cronologie, prima della
prima partita. Non si tratta di una riparazione ripetuta a ogni caricamento.
La base offline resta immutata; il nuovo launcher incorpora l'aggiornamento e
lo applica automaticamente anche sulle installazioni esistenti.

Il selettore conserva il continente del database per i codici nazionali nativi
non riconosciuti, anziché assumere Europa. Il confronto dei codici usa i tre
caratteri del codice nazionale, senza richiedere un byte nullo successivo:
KOR con padding viene riconosciuto come Asia. Identica gestione del padding
nel riconoscimento dei proprietari delle competizioni regionali.

Il catalogo definisce 27 nazioni native e 200 regionali, senza sovrapposizioni.
Questo conteggio non prova che ogni database dell'utente renda selezionabili
tutte le 227 righe: eventuali ulteriori esclusioni richiedono i nomi delle
nazioni e il database di partenza per essere riprodotte.

Verifica mirata del raggruppamento: KOR con padding, codice tradotto e Australia.
Compilazione Windows e verifica delle risorse/versione/dipendenze del programma;
compilazione dei due installer e dei controlli SHA-256 del launcher. Installazione
interattiva completa su Windows non eseguita in questo ambiente.
