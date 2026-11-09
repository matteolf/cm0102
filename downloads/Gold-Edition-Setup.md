# Gold Edition — setup Windows completo

Questo setup installa il programma aggiornato e tutti i file di base del gioco:
non richiede una precedente installazione. Il nome dell'eseguibile, della
cartella proposta e dei collegamenti è **CM 01-02 Gold Edition**.

Chiudi il gioco e avvia **CM0102-Gold-Edition-1.0.0-Setup.exe**. Mantieni la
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

Il file `Gold-Edition-Executable.zip` è l'eseguibile usato per creare il setup,
non il setup completo. Il download completo si trova nella release GitHub
“Gold Edition — complete Windows setup”. La release include l'hash SHA-256 e
il commit dei sorgenti. Il workflow `Gold Edition complete setup` verifica
l'hash degli asset di base, crea il setup e pubblica il singolo file .exe.
