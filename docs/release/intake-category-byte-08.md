# Aggiornamento 08 — categorie delle preferenze durante l'intake

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Il chiamante originale scrive la categoria con un'istruzione byte nello slot dello stack precedentemente usato per il puntatore staff, poi passa il DWORD intero. Il remover originale legge soltanto il byte basso. Il precedente controllo `type > 64` rifiutava gli argomenti validi con byte superiori residui, disabilitando il salto delle 64 ricerche vuote per giocatore.

Il controllo usa ora `type & 0xff` prima di validare l'intervallo 1..64. Le condizioni sul chiamante, sullo staff corrente e sull'assenza di preferenze restano necessarie. Questo corregge una perdita di prestazioni; non costituisce una diagnosi delle precedenti variazioni degli attributi.

## Setup Windows x64 08

Chiudere gioco e preparatore e installare `Gold-Update-2026-11-13-08-Intake-Category-1.0.0-x64-Setup.exe` nella Gold Edition esistente. Il setup include il gioco ricompilato con la correzione e il preparatore 07, compresi invio alla repo, backup CSV e date italiane. Aggiorna anche l'eventuale eseguibile di un’installazione precedente. Conserva copie dei programmi precedenti con suffisso `.before-update-08`.

Non modifica i salvataggi o i pacchetti giocatori già installati e non riprocessa gli ZIP. I dati caricati su main rimangono nella repo, senza essere duplicati in questo aggiornamento dei programmi. Il log dell'intake riporta `build=2026-11-13-08`.

## Verifiche

- ASan/UBSan: 300 inserimenti confrontati byte per byte con il qsort6 compatibile con il CRT originale.
- Tutte le categorie 1..64, pulite e con prefissi `0x01800000`/`0xffffff00`; rifiuto dei byte bassi 0/65/255, caller e staff errati e identità con preferenze esistenti.
- Cinque scenari del runtime intake, con il wrapper effettivo e lo slot stack contenente i byte superiori del puntatore staff.
- Sette test dei simboli runtime; generazione dai call site verificati, build MinGW x64 e NSIS; controllo icona, versione e dipendenze PE.

Nessuna esecuzione interattiva Windows o misura della carriera privata completa in questo ambiente Linux. I tempi sintetici non prevedono la durata totale della nuova partita.

## Reimportazione automatica delle correzioni

Non occorre compilare `action`: modificare i dati proposti in `correzioni.csv`, salvare e selezionare **Reimporta correzioni CSV**. Le righe modificate e valide vengono aggiunte o aggiornate automaticamente, anche quando l'identità è già presente. L'aggiornamento conserva CA/PA e attributi del profilo selezionato; non li rimpiazza con i valori di una vecchia fonte dell'errore. `apply` e `replace_review` dei file precedenti restano accettati; `skip` resta disponibile per escludere una proposta.

Le righe modificate ma ancora non valide vengono segnalate e non bloccano quelle valide. Il riepilogo conta aggiunte, aggiornamenti e righe ancora da correggere. Prima dell'importazione resta salvata una copia esatta del CSV selezionato in `PlayerImports/CSVBackup`; il report rigenerato contiene solo gli errori aperti. Per recuperare modifiche a una riga non ancora valida si può riaprire quella copia. Chiavi/provenienze alterate, duplicati e file obsoleti incompatibili interrompono invece l'operazione senza salvare, evitando di applicare dati a identità sbagliate.

Non serve `database.csv`: la procedura funziona direttamente sul CSV degli errori. `original_*` resta un riferimento: modificare `first_name`, `surname`, `birth_date`, `nationality`, `club` e `club_nation`.

## Identità e squadre visibili

Il confronto a inizio carriera indicizza anche nome completo e nome d'uso, richiedendo data di nascita completa e nazionalità coincidenti. In 3.9.68 Cristiano è registrato come `Cristiano Ronaldo Santos Aveiro`, nome d'uso `Cristiano Ronaldo`: il confronto tra i soli campi nome/cognome separati non riconosceva la variante `Cristiano` / `Ronaldo`. Gli alias ambigui restano irrisolti e non scelgono un ID. Lo stesso confronto protegge l'aggiornamento iniziale CA/PA; il log indica gli alias riconosciuti. Non vengono eliminati duplicati già presenti nei salvataggi: il nuovo controllo opera creando una nuova carriera.

Per club senza campionato caricato o con campionati giovanili disabilitati, l'assegnazione automatica usa la prima squadra, evitando categorie Under non disponibili. Le riserve restano utilizzabili per gli altri casi, con controllo della loro disponibilità anche al dodicesimo compleanno. Al caricamento vengono trasferite alla categoria senior/riserve disponibile le assegnazioni Under esplicite non esponibili dal club, mantenendo ID, contratti e attributi.

Verificati inoltre alias completi/nome d'uso, differenze di data/nazione, date stimate e ambiguità; scenari di caricamento con Under non disponibile e attivazione al compleanno; selezione nazionale/club e opzione campionati giovanili disabilitata. Sono regressioni sintetiche: gli screenshot non costituiscono un salvataggio riproducibile della carriera privata.
