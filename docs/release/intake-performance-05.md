# Aggiornamento 05 — Inserimento giocatori

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Il controllo dell'importazione confrontava sempre il club del contratto con la squadra richiesta. Il costruttore originale (`0x85ea42..0x85ea6d`) può invece registrare il contratto con la società madre e lasciare il giocatore nella squadra B/C. Ora il controllo applica esattamente la relazione e il flag restituiti da `0x540a50`, conservando la distinzione fra squadra del giocatore e società del contratto. Questo elimina i falsi «incomplete placement» dovuti a questa relazione; le righe fornite dall'utente non contenevano i dettagli necessari per attribuire ogni singolo avviso allo stesso caso.

## Lavoro ridotto

- La tabella nativa dei contratti cresce normalmente di 200 righe per volta. L'importazione riserva una volta lo spazio massimo necessario prima di richiamare il codice originale, preservando contratti e indici esistenti. Riduce le riallocazioni e le possibili copie ripetute del blocco.
- I valori relativi degli attributi vengono convertiti dal getter originale solo quando il database non contiene già un valore valido. Per i valori espliciti il risultato della conversione veniva scartato. Nessun valore viene cambiato e non vengono saltate estrazioni casuali.
- Riconoscimento degli attributi relativi con maschera costante invece di una scansione ripetuta della lista.
- La relazione con la società madre viene calcolata una volta per club durante l'inserimento.

La durata completa sul catalogo privato non è stata misurata: non viene promessa una riduzione percentuale o un numero di minuti.

## Assegnazioni realmente incomplete

Le identità dei giocatori già creati vengono registrate anche se l'assegnazione resta parziale; non vengono eliminate né rese nuovamente importabili. Restano visibili le informazioni reali del motore, senza sovrascrivere contratti incoerenti. Il riepilogo distingue `retained partial placements` dagli inserimenti non avvenuti. I primi 16 casi riportano nome, ID, squadra richiesta, società attesa e dati effettivi del contratto; tutti i casi sono conteggiati, evitando un log enorme. Non significa che un'assegnazione realmente incompleta sia stata automaticamente corretta.

## Installazione

Chiudere gioco e preparatore. Eseguire `Gold-Update-2026-11-13-05-Intake-Performance-1.0.0-x64-Setup.exe` nella Gold Edition esistente. Include tutte le modifiche 04, barra Inserimento Giocatori e preparatore consolidato. Backup dei programmi `.before-update-05`; nessuno spostamento dei salvataggi. Le modifiche dell'inserimento si applicano creando una nuova partita; nessuna reimportazione automatica delle carriere esistenti.

## Verifiche mirate

- Test runtime con attributi completi: zero chiamate al getter scartato, valore finale atteso invariato, contratti preesistenti preservati e scadenza a due anni verificata.
- Test runtime squadra B: società madre nel contratto, squadra B sul giocatore, identità e dati salvati, nessun falso errore. Un solo riconoscimento del parent club per le assegnazioni allo stesso club.
- Test con assegnazione volutamente incoerente: identità conservata nel registro, conteggi corretti, nessuna modifica al contratto incoerente.
- I primi due scenari eseguiti anche con ASan/UBSan. Confronto di 4.000 conversioni con il codice originale superato.
- Gioco MinGW Windows x64 e installer NSIS compilati. Nessuna prova interattiva Windows o elaborazione integrale del catalogo privato in questo ambiente Linux.
