# Aggiornamento 06 — preferenze incrementali durante l'inserimento

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Il log dell'utente mostra Inserimento Giocatori a 534/1000 dopo 1.394 secondi, su 312.444 record. Il codice originale `0x7c6a30` aggiunge una preferenza di sei byte e, con il flag richiesto dalla rigenerazione, chiama qsort sull'intera tabella (`0x7c6bda`). Per ciascuna nuova persona il rigeneratore cerca inoltre di eliminare 64 preferenze precedenti (`0x7abddd`), anche quando quella persona non ne ha nessuna. Queste operazioni sono ripetute centinaia di migliaia di volte.

Durante l'intake la tabella viene verificata una sola volta: righe ordinate, chiavi uniche, categorie 1..64 e dimensioni valide. Dopo ogni aggiunta la sola nuova riga viene inserita con ricerca binaria e spostamento del tratto necessario, mantenendo l'ordine. Le 64 ricerche di eliminazione vengono evitate solo dopo aver verificato che non esistano righe per l'identità corrente e solo nel punto originale dedicato a quella pulizia. La generazione originale, i dati mancanti, i contratti e le estrazioni casuali continuano a essere eseguiti.

Solo le chiamate originali verificate partecipano; fuori dall'inserimento resta il percorso normale. Duplicati, categorie wildcard, dati incoerenti o contesti diversi usano il riordino originale. Non vengono saltati giocatori o eliminate preferenze. I formati dei salvataggi restano invariati.

Il log mostra `intake engine build=2026-11-13-06`, l'abilitazione dell'inserimento incrementale e un riepilogo finale del numero di riordini e ricerche evitati. `RECOMP_INTAKE_FAST=off` conserva il percorso precedente per confronto tecnico. `RECOMP_QSORT=original/check` continua a usare il percorso di verifica originale del riordino.

## Verifica mirata

Con una tabella iniziale di 20.000 righe e 300 aggiunte, il risultato dopo ciascuna aggiunta è identico byte per byte al qsort6 compatibile con il CRT originale. Evitati 300 riordini completi e 19.200 ricerche senza risultati. Il test verifica anche contesti errati, fine intake, dati non ordinati, duplicati e wildcard. ASan/UBSan superato. Nella prova sintetica con sanitizzatori la parte incrementale ha richiesto circa 0,022 s contro 3,85 s dei riordini completi; questo NON misura il tempo della nuova partita completa.

Il test del runtime verifica anche il wrapper della pulizia, lo stack, le assegnazioni B/società madre, la protezione degli attributi esistenti e le identità salvate. Compilazione MinGW Windows x64 e setup NSIS completati. Nessuna esecuzione della carriera privata completa o prova interattiva Windows in questo ambiente Linux: non viene promessa una durata totale.

## Installazione

Chiudere gioco e preparatore, eseguire `Gold-Update-2026-11-13-06-Incremental-Intake-1.0.0-x64-Setup.exe` selezionando la Gold Edition esistente. Include tutte le modifiche precedenti e il preparatore consolidato. Aggiorna anche l'eventuale eseguibile di un’installazione precedente per evitare che un collegamento precedente avvii un programma non aggiornato; salva i programmi precedenti come `.before-update-06` e crea `Avvia Gold Edition.lnk` nella cartella del gioco.

Le modifiche riguardano l'inserimento delle nuove carriere. Non aggiungono persone caricando un salvataggio e non spostano i file di partita. L'inclusione del catalogo privato nel setup resta predisposta, ma nella repo al momento di questa build non erano presenti manifest e parti esportate dell'utente.

## Correzione successiva alla review

Il chiamante della pulizia scrive solo un byte nello slot dello stack poi letto come DWORD. Il remover originale usa soltanto quel byte. Il controllo dell'ottimizzazione ora maschera `type & 0xff` prima di verificare l'intervallo 1..64: i byte superiori residui non disabilitano più il salto delle ricerche vuote. Restano necessari il chiamante verificato, lo stesso staff e l'assenza di preferenze.

Il test passa categorie pulite, categorie con prefisso `0x01800000` (incluso `0x01800001`) e `0xffffff00`, verificando anche byte bassi 0/65/255, staff/caller errati e preferenze esistenti. ASan/UBSan superati; 300 confronti byte per byte contro qsort6 e 57.600 chiamate vuote accettate nei tre gruppi sintetici. Questi controlli non misurano il tempo di una carriera reale.

Questa correzione è nei sorgenti della PR; i setup già pubblicati 06 e 07 non vengono sostituiti e non la contengono nel gioco. Il setup 07 aggiorna soltanto il preparatore.
