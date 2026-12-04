# Aggiornamento Windows x64 — giocatori elaborati localmente

> For a fresh installation or an update, use the [complete Gold Edition 3.1.1 installer](README.md). The material below documents an earlier release.

1. Chiudi il gioco e installa `Gold-New-Game-Players-1.0.0-x64-Setup.exe` nella cartella Gold Edition esistente.
2. Avvia `game\add from downloaded database.exe` o il collegamento omonimo dentro `game`. Puoi anche aprire **Importa giocatori → Avvia preparatore** dal menu del gioco prima di iniziare una carriera. All’avvio si apre Esplora risorse: seleziona la cartella che contiene gli ZIP, ad esempio `C:\Program Files\CM 01-02 Gold Edition\game\Seasons`. Annulla chiude il preparatore senza avviare importazioni. Il programma separato elabora tutti gli ZIP della cartella, conserva il catalogo locale e prepara i nomi. Attendi `COMPLETATO` e controlla il riepilogo delle identità da correggere.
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

## Pulizia ZIP e file elaborati

Il collegamento **Pulisci ZIP** apre la selezione della cartella e crea la sottocartella `ZIP-alleggeriti`. Il preparatore offre la stessa operazione prima dell'importazione. Da terminale:

```powershell
& '.\game\add from downloaded database.exe' --clean-zips 'C:\Program Files\CM 01-02 Gold Edition\game\Seasons'
```

Le copie conservano soltanto `index.dat`, `staff.dat`, `club.dat`, `nation.dat`, `first_names.dat`, `second_names.dat` e, quando presenti, `common_names.dat` e `staff_history.dat`. I contenuti delle tabelle e i percorsi dei database restano invariati; ogni tabella viene verificata tramite CRC. Gli ZIP originali restano nella cartella di partenza. Per la repo puoi usare le copie in `ZIP-alleggeriti`, mantenendo gli originali sul tuo PC. Archivi incompleti o danneggiati vengono segnalati e non sostituiscono una copia precedente valida. La pulizia conserva i dati necessari all'importatore di giocatori, non tutti quelli necessari per usare lo ZIP come database completo del gioco.

Dopo una preparazione riuscita, vengono verificate le generazioni correnti e rimosse quelle obsolete (`catalog-*.dat` e `players-*.bin` con identificativo di generazione). Restano il catalogo corrente, i pacchetti derivati, CSV, correzioni e cache nomi riutilizzabili. `import.lock` è un piccolo file di coordinamento e viene conservato. Anche l'esportazione nella repo elimina soltanto le vecchie generazioni dalla cartella di destinazione dopo aver pubblicato quella nuova.

## Preparazione: memoria e avanzamento

La preparazione evita di copiare l'intera storia delle fonti per ogni ZIP: il backup temporaneo conserva i soli giocatori modificabili, mentre un errore annulla i record aggiunti da quello ZIP. Le verifiche sulle fonti, il ripristino in caso di errore e le regole CA/PA restano attivi. La procedura esegue una sola separazione tra nuovi giocatori e aggiornamenti base e riutilizza i controlli già completati dall'importazione, evitando una seconda preparazione identica del catalogo.

La console indica ZIP corrente, numero di persone e record fonte, controllo di date e duplicati, calcolo CRC, scrittura catalogo/pacchetto, esportazione CSV, preparazione nomi e pulizia finale. I cataloghi di grandi dimensioni richiedono comunque memoria e spazio per conservare tutte le fonti e le correzioni.

Il preparatore Windows viene compilato con ottimizzazione `-O2` anche quando la configurazione CMake non specifica `BUILD_TYPE`; la build precedente del programma separato non attivava le ottimizzazioni del compilatore.


## Avvio dal gioco

Il setup installa `add from downloaded database.exe`, `add from downloaded database.lnk` e `Pulisci ZIP.lnk` dentro `game`, rimuovendo le precedenti copie dalla cartella principale. Il preparatore trova `Data`, `Seasons` e gli eventuali pacchetti inclusi in `PlayerData` accanto al proprio eseguibile.

Dalla schermata **Importa giocatori**, **Avvia preparatore** apre il programma separato con il database base selezionato nel gioco. Il gioco resta responsivo mentre attende la chiusura del preparatore; gli altri comandi della schermata rimangono sospesi per evitare operazioni concorrenti sul catalogo. Alla riuscita viene ricaricato il catalogo per le nuove partite; se lo stato corrente non consente di ricaricarlo compare la richiesta di riavvio. L'annullamento non ricarica i dati. La funzione è disponibile prima di iniziare una carriera.


## Schermo intero o finestra

Apri **Gold Edition Options → Graphics → Visualizzazione** e scegli **Schermo intero** oppure **Finestra**. Il cambio è immediato e viene salvato nelle impostazioni. In finestra sono disponibili barra del titolo e pulsanti Windows per ridurre a icona, ingrandire e chiudere; la finestra è ridimensionabile. Il comando è stato spostato dalla scheda Starter Kit a Graphics. Su Windows resta disponibile anche **F11** per passare tra schermo intero e finestra quando le scorciatoie sono abilitate.


## Scrittura dei cataloghi grandi

Il catalogo viene scritto con chiamate da massimo 1 MiB, con avanzamento in MiB e percentuale ogni due secondi circa tra i blocchi completati. La console distingue la scrittura dalla sincronizzazione effettiva sul disco e stampa il percorso e la dimensione prevista. La preparazione non attiva più la compressione NTFS sui nuovi cataloghi, pack o CSV; **Riduci spazio** rimane disponibile come azione esplicita dopo la preparazione. Il formato dei file e la conferma atomica della generazione restano invariati: un errore durante la scrittura conserva la generazione precedente. Non è stata riprodotta su Windows la specifica attesa di venti minuti segnalata dall'utente.
