# Recupero dei giocatori esclusi e cartelle dei salvataggi

La modifica parte da `67e95b025f9d2a8903bb86b173d220b82b355157`.

## Installazione Windows 10/11 x64

1. Chiudere il gioco. Installare prima la Gold Edition completa se non è presente.
2. Eseguire **Gold-Import-Recovery-1.0.0-x64-Setup.exe** e selezionare la cartella della Gold Edition. L'installer controlla eseguibile, `game/cm0102.exe` e database.
3. L'eseguibile precedente viene copiato con suffisso `.before-import-recovery`; l'aggiornamento sostituisce il programma e include il supplemento ufficiale `3.9.68.zip` già previsto dalla base.
4. Avviare il gioco. Aprire **Importa giocatori** prima di creare una partita.

L'installer non cancella né sposta salvataggi, impostazioni o `PlayerImports`. Per tornare indietro, chiudere il gioco e ripristinare la copia dell'eseguibile precedente. Conservare separatamente una copia dei propri salvataggi prima di qualsiasi aggiornamento.

## ZIP e CSV

**Aggiornamento CSV completo:** per aggiungere, modificare o eliminare giocatori usare il nuovo `database.csv` esportato da **Esporta database CSV**. Il vecchio `correzioni.csv` resta un report selettivo degli errori ZIP. Vedere la [guida completa con esempi ed errori](guida-csv-database.md).


Selezionare gli ZIP: lo storico distingue importazioni complete e righe ancora da correggere. Uno ZIP non leggibile o non sicuro viene registrato e non annulla gli altri ZIP della selezione. Lo stesso contenuto SHA-256 non viene importato due volte, anche cambiando nome.

**Esporta CSV da correggere** rigenera `correzioni.csv`; **Apri cartella CSV** apre `PlayerImports`. Su Windows il percorso predefinito è `%APPDATA%\cm0102\PlayerImports`. `riepilogo.txt` contiene l'elenco completo degli archivi e i conteggi, anche quando la schermata li abbrevia.

Aprire il CSV con Excel. È UTF-8 con BOM, separatore punto e virgola, campi quotati e terminatori CRLF. Se Excel chiede il formato, scegliere UTF-8 e `;`. Le stringhe che potrebbero diventare formule vengono protette con un apostrofo. Non modificare intestazione, chiavi, provenienza e colonne `original_*`.

Correggere `first_name`, `surname`, `birth_date` (AAAA-MM-GG), `nationality`, `club` e `club_nation`. I nomi devono essere rappresentabili nel formato originale CP1252, fino a 50 byte. Nazioni e coppie club/nazione devono essere già documentate nei dati importati: non si creano mapping inventati.

Compilare **action**:

- vuoto: lasciare la riga irrisolta;
- `apply`: recuperare una riga che non ha ancora un'identità nel catalogo;
- `replace_review`: sostituire deliberatamente la stessa identità solo se il catalogo la blocca per revisione;
- `skip`: confermare l'esclusione, conservandone la traccia.

Salvare mantenendo formato e intestazione, quindi premere **Re-importa CSV** e scegliere il file. Il gioco valida tutto prima di rendere attiva la nuova generazione. Una riga sconosciuta, duplicata, obsoleta, con data/mapping non validi o che toccherebbe un giocatore già valido fa fallire l'intero CSV con numero di riga. Correggere e riprovare; catalogo e pack precedenti restano utilizzabili. Dopo il successo usare il CSV rigenerato, non una vecchia copia.

Le date di un database non identificato e le tabelle strutturalmente danneggiate non possono essere ricostruite inventando informazioni nel CSV: identificare/correggere lo ZIP e importarne la versione corretta, oppure scegliere `skip`.

I cataloghi precedenti mantengono i giocatori. Occorre riselezionare i vecchi ZIP per recuperare gli esclusi che le versioni precedenti non registravano. Le correzioni accettate sono persistenti e prevalgono sulle successive importazioni ZIP. Non si aprono né modificano carriere esistenti; il pack resta `BOSINPK1`.

## Perché il gioco vede salvataggi assenti nella cartella mostrata da Windows

La lista originale usa percorsi virtuali del gioco. Il livello file della Gold Edition combina la cartella del programma con la cartella utente; normalmente le scritture fisiche vanno in `%APPDATA%\cm0102`, oppure nel percorso configurato in **Impostazioni > Save folder**. Il percorso virtuale non è necessariamente la posizione dei file in Esplora file. Questa è una spiegazione verificata nel codice, non una diagnosi dell'installazione di un PC non accessibile da qui.

Nella schermata Carica partita, **Cartelle salvataggi** apre la cartella fisica attiva e anche la cartella dell'installazione quando contiene vecchi `.sav` che contribuiscono alla lista. Con un `save_folder` personalizzato apre la destinazione effettiva; i vecchi file non vengono spostati. Non cambia attributi nascosti né byte dei salvataggi. Il log riporta i percorsi fisici completi.

La schermata mantiene l'aggancio esistente al build originale `0x58f7c0` e all'input `0x58ff80`; sono stati letti i corrispondenti corpi C tradotti prima di modificare il pulsante. Il comportamento dell'unione dei file è implementato in `src/recomp_rt/win/files.c`, non nel file manager di Windows.

## Persistenza e protezioni

Il catalogo v3 conserva hash/nome ZIP, timestamp, database, indice sorgente, valori sorgente (ID nomi, data, nazione, club e giocatore), motivo, dati originali e correzioni. La chiave di recupero deriva da SHA-256 ZIP + directory database + indice sorgente; funziona anche se nome o identità sono mancanti. Date di nascita o nazionalità discordanti e omonimie bloccano l’identità per revisione prima di ammetterla nel pack. Vengono conservate anche le righe valide per attribuire i conflitti emersi dall'unione di fonti successive.

I file di generazione sono immutabili e controllati con CRC. Solo dopo scrittura e sincronizzazione di catalogo e pack viene sostituito `current`. Rimane disponibile anche la generazione precedente. ZIP e CSV condividono il lock di importazione. CSV e riepilogo vengono pubblicati tramite file temporanei; se l'esportazione fallisce dopo il commit viene segnalata e può essere ripetuta dal pulsante.
