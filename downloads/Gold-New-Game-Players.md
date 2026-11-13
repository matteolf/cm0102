# Aggiornamento Windows x64 — giocatori elaborati localmente

1. Chiudi il gioco e installa `Gold-New-Game-Players-1.0.0-x64-Setup.exe` nella cartella Gold Edition esistente.
2. Avvia `Gold-Prepara-Giocatori.exe` dalla cartella Gold Edition o dal collegamento `Prepara giocatori`. Lascia gli ZIP in `game\Seasons`, ad esempio `C:\Program Files\CM 01-02 Gold Edition\game\Seasons`. Il programma separato elabora tutti gli ZIP della cartella, conserva il catalogo locale e prepara i nomi. Attendi `COMPLETATO` e controlla il riepilogo delle identità da correggere.
3. Apri Gold Edition e crea una **nuova partita**. Il gioco legge i file elaborati, non gli ZIP. Non occorrono Python, Git o caricamenti su GitHub sul PC dell'utente.

Ogni nuovo ZIP viene confrontato con il catalogo delle importazioni precedenti: una persona già importata resta esistente, senza un secondo giocatore. Sono conservate le regole per date reali, fonti riconosciute, correzioni CSV, omonimie, club e il filtro dei nati dal 01-01-1980. Per CA/PA: il profilo con CA superiore fornisce gli attributi, la PA è il massimo indipendente tra le fonti. Le parità di CA sono risolte in modo deterministico, indipendente dall'ordine degli ZIP.

Alla creazione della nuova carriera si applica questa regola anche al database base, prima dell'inizializzazione nativa: un profilo con CA inferiore non sostituisce gli attributi esistenti, ma può aumentare la PA. Gli aggiornamenti del database base e i nuovi giocatori sono separati nei file elaborati. Durante la carriera i file non aggiornano più CA/PA e non aggiungono giocatori.

Tutti i nuovi giocatori ricevono i propri ID durante la creazione della carriera. Chi ha almeno 12 anni è disponibile subito. I più giovani mantengono la vera data di nascita, restano nascosti e vengono attivati al dodicesimo compleanno con gli ID già assegnati. L'elenco, i valori e i compleanni ancora in attesa appartengono al salvataggio. Aggiungere altri ZIP serve alle carriere create successivamente. I vecchi salvataggi restano caricabili; per usare il nuovo elenco completo serve una nuova partita.

Il catalogo è in `%APPDATA%\cm0102\PlayerImports`; i nomi preparati sono in `%APPDATA%\cm0102\PreparedDatabases`. I file `new-players.bin` e `base-updates.bin` separano nuovi giocatori e aggiornamenti iniziali; il catalogo completo e il pack di generazione restano necessari per confrontare gli ZIP futuri. Usare `Pulisci e prepara` per rigenerare la separazione dai dati già importati, senza cancellare la storia delle identità.

## Dati già elaborati per la distribuzione

La repo contiene `packaging/player-data/PlayerImports` e `packaging/player-data/PreparedDatabases`. Per copiarvi i dati del proprio PC:

```powershell
powershell -ExecutionPolicy Bypass -File tools/players/export_ready.ps1
```

L'installer completo include quella struttura in `game\PlayerData`. Una prima installazione può leggerla direttamente senza elaborare gli ZIP. Il catalogo personale ha precedenza; il preparatore parte dal catalogo incluso se non esiste ancora un catalogo personale. Le cartelle della repo fornite con questo aggiornamento sono uno schema, non contengono i database moderni del PC dell'utente.

Il setup di aggiornamento conserva il vecchio programma con suffisso `.before-new-game-players`. Include il preparatore separato e mantiene la diagnostica dello stato giocatori e delle eccezioni native Windows. La chiusura spontanea segnalata non è stata riprodotta su una partita Windows: non viene dichiarata risolta senza quella verifica.
