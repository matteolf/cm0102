# Gestire i giocatori con il CSV

Apri **Importa giocatori > Esporta database CSV**, poi **CSV e guida errori**. Trovi:

| File | Uso |
| --- | --- |
| `database.csv` | Copia completa del catalogo locale: aggiungi, modifica ed elimina giocatori. |
| `correzioni.csv` | Report delle righe ZIP ancora da correggere, compatibile con il formato precedente. Non è una copia completa. |
| `GUIDA-CSV.txt` | Guida e spiegazione dei codici di errore, leggibile con Blocco note. |
| `risultato-CSV.txt` | Esito dell'ultima reimportazione, con i conteggi. |

Esporta una copia nuova prima di ogni operazione. Conserva le prime due righe di `database.csv`: identificazione della generazione e intestazione delle colonne. Dopo una modifica riuscita il gioco rigenera il file con la nuova generazione. Una vecchia copia viene rifiutata, così non può cancellare o sovrascrivere modifiche successive.

## Modificare, eliminare, aggiungere

**Modifica:** correggi le celle della riga esistente. Non cambiare `tipo`, `chiave`, colonne della provenienza o prima riga. La colonna `azione` può restare vuota: le modifiche valide vengono applicate automaticamente. Per confermare deliberatamente i dati di una riga in revisione, scrivi `conferma` in `azione`.

**Elimina:** togli l'intera riga del giocatore da `database.csv`, oppure scrivi `elimina` nella sua colonna `azione`. Dopo la reimportazione quel giocatore viene tolto dal catalogo e dal pack dell'intake futuro. La scelta resta registrata, per impedirne la ricreazione durante successive importazioni ZIP. Per ripristinarlo, aggiungi una riga `nuovo` con i suoi dati.

**Attenzione:** `database.csv` è una sincronizzazione completa. Non reimportare una selezione filtrata, un sottoinsieme copiato in un altro file o un file a cui hai tolto righe che volevi conservare: le righe mancanti vengono eliminate. Il vecchio `correzioni.csv` mantiene invece il comportamento selettivo e le azioni `apply`, `replace_review`, `skip`.

**Aggiungi:** inserisci una nuova riga con `tipo=nuovo` e `chiave` vuota. Compila:

| Colonna | Esempio | Regola |
| --- | --- | --- |
| `nome` | Mario | Facoltativo, fino a 50 caratteri nel formato CP1252 del gioco. |
| `cognome` | Rossi | Obbligatorio; nome e cognome non devono duplicare una persona già presente. |
| `data_nascita` | 2005-03-21 | AAAA-MM-GG; è accettato anche GG/MM/AAAA, usato da Excel italiano. |
| `nazione` | Italy | Copia il nome esatto da una riga valida del catalogo. |
| `club` | AC Milan | Copia una coppia club/nazione_club presente nei dati importati, oppure lascia entrambi vuoti per uno svincolato senza contratto. |
| `nazione_club` | Italy | Va insieme al club; non usare una sigla o traduzione diversa. |
| `ruolo` | MC | Obbligatorio per un nuovo giocatore; codici nella tabella seguente. |
| `abilita_attuale` | 60 | 1–200; per un nuovo giocatore, vuota = 50. |
| `abilita_potenziale` | 120 | Almeno l'abilità attuale e non oltre 200; vuota = 100 per un nuovo giocatore. Le fonti possono conservare i codici speciali -1/-2. |

Per un nuovo giocatore puoi lasciare vuoti `attributi` e `personalita`: ricevono valori neutri 10, non valutazioni casuali. Se copi una riga esistente, puoi mantenere questi campi per usarla come modello. Sono dati tecnici: per modificarli consapevolmente occorrono rispettivamente 140 e 16 caratteri esadecimali, con valori ammessi dal formato originale. Le colonne numeriche CA e PA prevalgono sui corrispondenti byte.

| Codice ruolo | Significato |
| --- | --- |
| GK | Portiere |
| SW | Libero |
| DC / DL / DR | Difensore centrale / sinistro / destro |
| DMC | Mediano |
| MC / ML / MR | Centrocampista centrale / sinistro / destro |
| AMC / AML / AMR | Trequartista centrale / sinistro / destro |
| SC | Punta |

Per più ruoli usa `/`, per esempio `DC/DMC`. Sulle righe esistenti `DA_DATI` conserva tutti i ruoli originali.

Salva come CSV UTF-8 con separatore punto e virgola (`;`), quindi scegli **Re-importa CSV**. Le stringhe che Excel potrebbe interpretare come formule sono protette con un apostrofo. Non trasformare le chiavi in numeri o formule.

## Capire l'esito

Il riepilogo mostra, per esempio: **1 aggiunti, 1 aggiornati, 1 eliminati**, il numero delle righe escluse rimosse, quante fonti restano da correggere e quanti giocatori sono utilizzabili. Se non cambia nulla, mostra esplicitamente **0 aggiunti, 0 aggiornati, 0 eliminati**.

Un file con errori viene rifiutato integralmente: il messaggio indica riga, campo da correggere e che nessuna modifica è stata salvata. Il catalogo precedente rimane attivo. Le righe `escluso` lasciate invariate restano da correggere; non impediscono di sincronizzare le altre righe valide del CSV completo.

## Errori: cosa significano e cosa correggere

| Codice | Significato | Cosa correggere |
| --- | --- | --- |
| `NAME_MISSING` | Nome o cognome assente/non leggibile. | Compila entrambi, senza formule e con caratteri supportati dal gioco. |
| `BIRTH_DATE_MISSING` | Manca la data di nascita. | Inserisci la data reale completa, non l'anno della stagione. |
| `BIRTH_DATE_INVALID` | Giorno, mese o anno impossibile. | Usa una data valida; ad esempio il 29/02/2001 non esiste. I valori grezzi sono in `source_values` del report errori. |
| `BIRTH_DATE_CONFLICT` | Le fonti danno date diverse. | Verifica la persona, scegli la data reale e conferma esplicitamente la riga. |
| `NATIONALITY_MISSING` | Nazionalità assente o non riconosciuta. | Copia il nome esatto di una nazione presente nel catalogo. |
| `NATIONALITY_CONFLICT` | Le fonti indicano nazionalità discordanti. | Verifica l'identità e conferma il valore corretto. |
| `CLUB_MISSING` | Il club di ingresso non è mappato. | Correggi insieme `club` e `nazione_club`, copiando una coppia valida. B e C sono club distinti. |
| `CLUB_AMBIGUOUS` | Più club risultano possibili alla stessa data. | Verifica la destinazione reale e confermala; non scegliere a caso. |
| `HOMONYM` | Più record hanno lo stesso nome normalizzato. | Confronta date, nazionalità e provenienze. Non unire persone diverse e non inventare dati per distinguerle. Il catalogo blocca i duplicati di nome/cognome. |
| `IDENTITY_INCOMPLETE` | Riferimenti giocatore/attributi danneggiati. | Serve correggere o recuperare la fonte: cambiare soltanto il nome non ricostruisce gli attributi. |
| `DATABASE_NOT_RECOGNIZED` | Versione o metadati delle date sconosciuti. | Identifica il database o usa una fonte riconosciuta. Non inventare uno spostamento delle date. |
| `DATABASE_INCOMPLETE` | Tabelle mancanti o incoerenti. | Recupera uno ZIP completo e corretto. |
| `ZIP_INVALID` | ZIP non valido o non sicuro. | Leggi il dettaglio in `reason`/`riepilogo.txt` e sostituisci l'archivio. |
| `ZIP_UNREADABLE` | File assente o non accessibile. | Controlla percorso e permessi, poi riseleziona lo ZIP. |
| `OK` | Giocatore presente nel catalogo. | Nessun errore da correggere. La riga può essere modificata o eliminata nel CSV completo. |

Il gioco non completa automaticamente informazioni sconosciute per dichiarare riuscita l'importazione.

## Quali database cambiano

Cambiano il **catalogo locale PlayerImports** e il pack usato per gli ingressi futuri. Le copie originali nei file ZIP e i database originali del gioco non vengono riscritti. Le carriere già salvate non vengono ripulite o modificate retroattivamente: un giocatore già entrato in una carriera non viene cancellato da quella carriera modificando il CSV.

Il catalogo v4 legge i cataloghi v1–v3 e conserva l'audit delle fonti, le correzioni e le esclusioni esplicite. Catalogo e pack vengono scritti in una nuova generazione prima del cambio atomico di `current`; rimane una generazione precedente. Le versioni vecchie del programma possono non leggere il nuovo formato v4.

## Regole automatiche

Premi **Esporta database CSV** per applicare le regole anche al catalogo gia importato. I giocatori senza data di nascita completa vengono esclusi automaticamente. Il solo cognome e valido: il nome puo restare vuoto. I giocatori esplicitamente senza squadra entrano come svincolati, senza contratto; il contratto di due anni si applica ai nuovi giocatori con squadra.

I duplicati con identita, data di nascita e nazionalita compatibili vengono accorpati conservando i migliori attributi. Per omonimi con dati discordanti rimane una sola riga da verificare, proposta in base ai migliori attributi. Tutte le fonti originali restano registrate nell’audit. Le correzioni e le eliminazioni esplicite restano prioritarie; le carriere salvate non vengono riscritte.
