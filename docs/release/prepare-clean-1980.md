# Prepara database: pulizia, preparazione e spazio

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Il pulsante **Importa giocatori > Prepara database** esegue ora queste operazioni:

1. Richiede la compressione dei cataloghi, backup e CSV esistenti per liberare spazio prima di scrivere la nuova generazione. Restano i limiti NTFS gia descritti in `import-storage-compression.md`; l'eventuale indisponibilita viene segnalata senza annullare la pulizia.
2. Ripulisce il catalogo attivo e il suo audit dai record di persone nate prima del **01-01-1980**, salva il nuovo pack e aggiorna i CSV. Conserva le correzioni che assegnano una data reale valida dal 1980 in avanti e i marcatori di eliminazione persistente.
3. Prepara i nomi usando il pack appena aggiornato. Il pack precedentemente in memoria viene invalidato sul thread principale, prima del worker, cosi la preparazione non usa dati vecchi. Anche le nuove copie preparate richiedono la compressione del file system alla creazione.

## Filtro permanente

Il limite e inclusivo: 31-12-1979 escluso; **01-01-1980 ammesso** quando la data completa e disponibile. Si usano le date reali normalizzate: una fonte moderna con anni spostati di 25 anni viene corretta prima di applicare il filtro. Le date grezze di versioni non riconosciute non vengono indovinate; tali record rimangono comunque non importabili.

Il filtro resta applicato ai nuovi ZIP e alla pulizia automatica del catalogo. Il CSV rifiuta esplicitamente l'inserimento o la correzione con una data precedente al 1980. Il lettore dell'intake filtra anche i pack di versioni precedenti dopo averne verificato integralmente CRC e struttura: il ripristino di una copia vecchia non fa reintrodurre quelle persone nell'intake con questo aggiornamento.

La generazione precedente resta come copia di sicurezza e viene compressa; non e il catalogo attivo. La pulizia non cancella persone da carriere gia salvate e non modifica le tabelle originali dei database: riguarda il catalogo importato, la preparazione dei suoi nomi e gli ingressi dell'intake.

## Installazione

A gioco chiuso, eseguire `Gold-Prepare-Clean-1980-1.0.0-x64-Setup.exe` e selezionare l'installazione Gold Edition esistente. L'eseguibile precedente viene conservato con suffisso `.before-prepare-clean`. Aprire **Importa giocatori > Prepara database**: il risultato mostra pulizia, preparazione e riduzione spazio. Non occorre premere separatamente Riduci spazio. La colonna Dimensione in Explorer rimane logica; leggere Dimensioni su disco per la compressione.

## Verifiche

- Suite nativa ZIP/CSV ASan/UBSan superata: nuovi ZIP prima/dal 1980, reimportazione, preparazione idempotente e rifiuto CSV 31-12-1979, oltre alle protezioni precedenti.
- `player_import_prepare`: catalogo legacy ripulito, confine 01-01-1980, correzione valida conservata, vecchio overlay manuale rimosso e seconda preparazione senza nuova generazione. Superato.
- `historical_intake_birth_cutoff`: pack legacy con 31-12-1979 escluso e 01-01-1980 conservato anche dopo reload. Verificato anche il controllo di capacita oltre 400.000, ora allineato al limite condiviso. Superato.
- `player_import_screen`: il pulsante esegue pulizia, preparazione e compressione, con invalidazione del pack sul thread principale. Superato.
- Regressioni intake svincolati e finestre giornaliere superate.
- Pulizia sul catalogo reale October 2026 gia importato: 33 identita e 36 record rimossi; 116.374 giocatori disponibili dopo il filtro.
- Compilazione Windows x64 e NSIS completate. Non verificata una partita completa su Windows o una misura fisica NTFS nell'ambiente Linux.
