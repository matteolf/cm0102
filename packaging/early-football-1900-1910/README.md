# Gold 2.22 — Italia e Uruguay, 1900–1910

Pacchetto cumulativo: 338 nuovi giocatori (191 italiani, 85 uruguagi, 62 di altre nazionalità), oltre ai 3.100 profili già pubblicati, conservati byte per byte. Le nazionalità si riferiscono ai campi del database del gioco.

316 nuovi profili hanno attività documentata nel decennio; altri 22 compiono dodici anni entro il 1910 ma hanno un esordio reale documentato successivo. Il censimento minimo documentato passa da 1.124 a 1.449, includendo nove profili già presenti per cui questa ricerca aggiunge evidenze. Il censimento dei profili potenzialmente disponibili entro il 1910 secondo la regola dei dodici anni, riferito alla base 2.20, passa da 1.412 a 1.750 con questa ricerca; il pacchetto conserva inoltre le aggiunte della 2.22. Non è una dichiarazione di completezza delle rose storiche.

## Installazione

Chiudere il gioco e installare `Gold-Data-2.22-Italy-Uruguay-1900-1910-x64-Setup.exe` nella cartella di Gold 2.22. Iniziare una nuova partita per utilizzare i nuovi giocatori. Il setup installa dati già preparati: nessuno ZIP sorgente viene analizzato all'avvio.

Il pacchetto conserva tutte le 664 registrazioni di squadre già distribuite e ne aggiunge 61, senza creare campionati. Gli abbinamenti non verificabili restano irrisolti anziché assegnare una squadra omonima arbitraria. Le correzioni locali e il CSV degli errori non vengono riaperti o rigenerati.

## Provenienza e limiti

`profiles.json` contiene la selezione unificata con revisioni delle biografie e URL delle fonti. La ricerca italiana usa rose stagionali e biografie; quella uruguagia comprende il registro ufficiale AUF e l'archivio storico Atilio del Nacional. Date discordanti e omonimie sono registrate nei documenti di ricerca. Una discordanza tra fonti primarie resta esclusa. I vecchi profili con date diverse non vengono duplicati né sovrascritti.

Le abilità sono stime editoriali secondo la politica già applicata nel pacchetto precedente; non misurazioni storiche. Il ritiro resta deciso dal gioco quando non documentato. Le date annuali delle carriere usano confini stimati: gennaio per Uruguay e Italia prima del 1909, luglio per le altre stagioni; non sono date esatte di trasferimento.

## Riproduzione e verifica

Eseguire `python tools/historical/build_italian_1900.py` dalla repository con il pacchetto storico 1965-66 e la timeline 2.20 già ricostruiti. La timeline testuale espansa è ignorata da Git; viene distribuita compressa. Non sono necessari gli archivi originali per installare il pacchetto.

Controlli essenziali: dimensione, CRC, numero e unicità degli ID, conservazione dei 3.100 profili e delle 664 squadre precedenti. Nessun test del gioco eseguito, come richiesto dall'utente.

## Correzione valutazioni — Gold 2.23

La revisione successiva sostituisce i valori uniformi 126/132 dei 338 nuovi profili con stime editoriali documentate: 63 coppie CA/PA, CA 94–178 e PA 112–188. Fonti e limiti in `rating-review.json` e `docs/release/gold-2.23.md`. Installare il nuovo aggiornamento sopra il pacchetto 2.22 precedente; le modifiche manuali sono protette dal confronto con la generazione di fabbrica.
