# Gold Edition — setup Windows completo

Questo setup installa il programma aggiornato e tutti i file di base del gioco:
non richiede una precedente installazione. Il nome dell'eseguibile, della
cartella proposta e dei collegamenti è **CM 01-02 Gold Edition**.

Chiudi il gioco, estrai tutto il pacchetto ZIP e avvia **Setup.exe**. Mantieni la
cartella Gold Edition proposta. I salvataggi, le impostazioni e le importazioni
personali restano nella cartella dati già utilizzata, `%APPDATA%\cm0102`.
La precedente installazione in una diversa cartella resta disponibile.
I database ZIP personali non sono inclusi né sostituiti: restano nell'archivio
utente. Il setup contiene i database di base e gli archivi stagionali della
distribuzione completa 0.6.1, insieme al nuovo programma della PR #39.

Correzioni incluse:

- le statistiche vengono estese prima dell'ingresso dei nuovi giocatori,
  evitando letture e scritture oltre la tabella;
- i salvataggi precedenti con una tabella troppo corta vengono aggiornati;
  i riferimenti disciplinari impossibili vengono scartati conservando quelli
  strutturalmente validi. La cronologia già danneggiata non è ricostruibile
  integralmente: conserva una copia del salvataggio originale;
- il ricaricamento riconosce gli indici delle competizioni anche dopo il
  passaggio da nomi italiani a nomi inglesi;
- sono comprese le correzioni della PR #39 per la scansione dei ritiri degli
  slot storici ancora vuoti, oltre alle funzionalità di main fino alla PR #37.

Il setup è completo e non firmato, come richiesto. Il nome interno
`bosman_season.dat` nei vecchi salvataggi e la cartella dati `cm0102` restano
compatibili: non devono essere rinominati manualmente.

Il [pacchetto completo scaricabile](https://github.com/matteolf/cm0102/archive/bda9d16dcfbe680d902ec874fe3387a6fe3bd201.zip) è conservato nel branch dedicato
`codex/gold-edition-setup-20261109` della repository. **Estrarre tutto lo ZIP e
avviare Setup.exe**, lasciando accanto la sottocartella `data`. Il setup
ricompone e verifica automaticamente i cinque pezzi, poi avvia l'installer
completo. Non scarica altro durante l'installazione.

GitHub ha rifiutato il file unico di 425.484.307 byte perché il budget Git LFS
è esaurito. I pezzi restano sotto il limite Git per singolo file; l'archivio
GitHub permette comunque un unico download. L'hash dell'installer ricomposto è
`e4b020181126309431faab9b011bc6d6fd25873a479e685adaf4833862e65f98`.
`SHA256SUMS.txt` verifica i pezzi e il programma di avvio;
`Game-files-manifest.tsv` elenca gli 849 file di base inclusi.

`Gold-Edition-Executable.zip` contiene solo il programma utilizzato per creare
il setup. Il workflow `Gold Edition complete setup` offre un'altra procedura
per generare una release, ma GitHub Actions non ha avviato i job di questa
sessione. Il setup distribuito è stato compilato e controllato direttamente
nell'ambiente di lavoro, incluso il confronto con il manifest dei file.

Verifica: 17 test mirati superati; il salvataggio fornito ha superato il 23 e
24 agosto, è stato salvato e ricaricato, ed è poi avanzato fino all'11 settembre
con un altro salvataggio riuscito. La scansione dei ritiri dell'8 settembre
ha richiesto 0,302 secondi nella prova con gli slot vuoti precedenti corretti.
L'installazione interattiva su Windows resta da verificare sul computer utente.
