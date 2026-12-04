# Gold Edition 2.20 — carriere, Leggende e 1.000 giocatori

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Richiede Gold **2.19**. Chiudere il gioco ed eseguire il setup nella cartella
dell'installazione esistente. Le correzioni alle rose iniziali, alle abilità e
le nuove identità si applicano a una **nuova partita**. I salvataggi conservano
le proprie carriere e i propri trasferimenti.

- Il caricamento iniziale consulta una cronologia già elaborata per scegliere
  il club alla data selezionata, aggiornando insieme profilo, rosa e data di
  arrivo. Vale anche per i profili importati successivamente durante la
  preparazione iniziale. Identità e club ambigui non vengono associati a caso.
- La conversione degli anni conserva il significato normale di inizio stagione
  del database. Le biografie documentate prevalgono sulle carriere storiche
  modificate che usano invece anni di fine stagione. La procedura considera
  anche i calendari nazionali e i loro cambiamenti nel tempo.
- Le Leggende con un profilo giovane ricevono una CA coerente con età e PA:
  a 24 anni almeno il 95% della PA, conservando una CA osservata già superiore.
  Gli attributi relativi crescono insieme alla CA; non restano congelati sui
  valori del profilo adolescente. PA e regola della migliore CA fonte restano
  indipendenti. Questa preparazione non viene eseguita sui salvataggi caricati.
- Aggiunte esattamente **1.000** identità documentate, con inizio della carriera
  fra il 1881 e il 1904; 704 risultano attive nel 1900. I 1.837 profili del lotto
  precedente sono conservati. Il pacchetto nativo contiene quindi 2.837 persone.
- Un paese del club non risolto nel catalogo storico non fa più rifiutare
  l'intero pacchetto: il singolo abbinamento resta da risolvere. CRC, struttura,
  ordinamento delle identità e date di nascita rimangono controllati.
- Il CSV degli errori non viene rigenerato, riaperto o ripopolato. Modifiche ed
  eliminazioni locali restano prioritarie nella sincronizzazione del bundle.

## Fonti e limiti dei dati

Il nuovo lotto è confrontato con i pacchetti moderni e storici di riferimento
della 2.19. Nomi alternativi e conflitti di nascita vicini sono esclusi in modo
conservativo. `packaging/early-football-1000/players.json` contiene le revisioni
Wikipedia citate, date, posizioni e intervalli di carriera. Le abilità sono
stime editoriali secondo il criterio già usato dalla 2.17.

Per 944 nuovi profili il primo club documentato non è identificato univocamente
nel mondo del gioco: il record iniziale rimane svincolato. La cronologia può
assegnare un club successivo documentato alla data iniziale scelta. Non viene
inventato il paese di un club dalla nazionalità del giocatore. Non si deduce
un ritiro dall'ultima riga di una carriera incompleta.

La cronologia usa tutti i 30 archivi disponibili, le 95 biografie precedenti,
i 1.000 nuovi profili e altre 30 biografie di riferimento. Quando la fonte
riporta soltanto l'anno, il confine gennaio/luglio è una stima stagionale,
non un giorno di trasferimento verificato. Destinazioni assenti o rose native
senza posto vengono segnalate e rinviate; non si forza un collegamento errato.

## Controlli limitati come richiesto

Compilazione Windows x64 del gioco e del preparatore; costruzione del setup.
Un controllo mirato sugli attributi verifica la maturazione di CA 80 / PA 200
a CA 190 a 24 anni e il mantenimento dei profili già più forti.

Controllo diretto della cronologia preparata:

| Giocatore | Data iniziale | Club |
|---|---|---|
| Van Basten | 01/01/1989 | Milan |
| Zidane | 01/01/1996 | Bordeaux |
| Zidane | 01/01/1997 | Juventus |
| Baggio | 01/01/1989 | Fiorentina |
| Baggio | 01/01/1991 | Juventus |
| Shevchenko | 01/01/1999 | Dinamo Kiev |
| Shevchenko | 01/01/2000 | Milan |

Non è stata eseguita una campagna completa nel gioco Windows: la verifica
interattiva è lasciata all'utente, come richiesto.
