# Gold Edition 2.0 — installazione completa Windows x64

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

## Download e installazione

[Scarica il pacchetto completo 2.0](https://github.com/matteolf/cm0102/archive/refs/tags/gold-edition-2.0.0-installer.zip).

1. Chiudere gioco e preparatore.
2. Estrarre **tutto** lo ZIP in una cartella locale.
3. Avviare **Setup.exe**, lasciando accanto la cartella `installer-data`.
4. Scegliere la cartella di installazione, quindi avviare il collegamento Gold Edition.

Il download contiene tutto: programma Windows x64, dati base, immagini, suoni, database storici, tabelle, preparatore con CSV e invio alla repo e pacchetto giocatori gia elaborato. L'installazione non richiede Internet o una precedente versione del gioco. Prevedere almeno 4 GB liberi fra download, temporanei e installazione.

Il piccolo Setup.exe ricompone l'installer completo dai file locali, verifica SHA-256 e avvia l'installazione. Nessuna parte va aperta separatamente. Il formato suddiviso supera il limite per-file GitHub senza dipendere da LFS. Le API Releases non sono raggiungibili dall'ambiente di pubblicazione, Actions restituisce startup_failure e LFS segnala quota esaurita: viene quindi distribuito un unico ZIP da un tag dedicato.

## Contenuto e comportamento

Base `3.9.68` verificata, con gli otto file principali corrispondenti per dimensione e CRC allo ZIP della repo, e originale cm0102.exe SHA-256 `0c78e7da6d0bcb4603fa179449bbe6d1b6b5e1c627a22c445d14d489bd9bff86`. Sono inclusi anche i dati e gli archivi storici del pacchetto completo esistente.

Pacchetto elaborato di circa 638 MiB, generazione `00066027229eb6b5`: catalogo da 395.477 persone, pacchetto pronto da 312.444 righe, suddiviso in 296.614 nuovi giocatori e 15.830 aggiornamenti base, oltre a quattro cache nomi. Verificati CRC di catalogo e tutti e tre i pacchetti; la distinzione fra persone del catalogo e righe pronte riflette i filtri e le decisioni dell'importatore. Nessuna nuova importazione degli ZIP e necessaria sul nuovo PC.

I dati inclusi vengono installati in `game/PlayerData`. I cataloghi personali esistenti mantengono la precedenza e non sono sovrascritti. Le carriere salvate mantengono i propri giocatori. L'installer sostituisce i file distribuiti senza cancellare l'intera cartella `game`, conservando file aggiunti dall'utente come ZIP e salvataggi locali. Non vengono recuperati o spostati salvataggi da altre cartelle.

Contiene tutte le modifiche fino alla PR #57 e la correzione del titolo del profilo: Under 20/18/16/14 anche nei testi nativi senza il separatore `{}` o nei titoli semplici. Club e contratti restano invariati. Il numero 2.0.0 e visibile nelle opzioni; il log registra versione e percorso dell'eseguibile avviato.

I limiti delle statistiche e dello storico Under disponibili sono quelli documentati in [native-under-10.md](native-under-10.md): i dati non registrati non sono inventati o copiati dai senior.

## Verifica

Test del renderer/azioni giocatore con ASan/UBSan: categorie Under, quattro punti di chiamata e formati con collegamenti/separatori assenti/testo semplice; identita, testi sorgente e comandi originali preservati. Build MinGW x64 del gioco e del preparatore. Risorse versione 2.0.0, icona e dipendenze Windows di sistema controllate. Manifest dei file base, pacchetto completo estratto, hash dei programmi e dati giocatori confrontati con gli input. Ricomposizione dei segmenti verificata con SHA-256.

Questi controlli non equivalgono a una sessione interattiva Windows o al completamento della carriera privata dell'utente.

## Nuovo punto di partenza

`main` contiene i sorgenti 2.0 e le parti del pacchetto giocatori necessarie alle compilazioni future. I vecchi eseguibili di aggiornamento vengono rimossi dalla versione corrente della repo dopo la pubblicazione verificata della 2.0. I branch remoti diversi da main vengono eliminati dopo aver consolidato la 2.0; lo storico Git non viene riscritto. Il tag `gold-edition-2.0.0-installer` conserva soltanto il pacchetto installabile, separato dai sorgenti.
