# Aggiornamento 10 — navigazione e grafica native delle Under

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

## Schermate club

Le Under 20/18/16/14 mantengono il renderer originale 0x454900: intestazione, cinque schede superiori, cinque comandi inferiori, rosa, Visualizza/Ordina/Filtra/Assistente, profili, tattiche e allenamento. Le selezioni e i record tattici restano separati per club e categoria; prima squadra e riserve mantengono il percorso originale.

Il comando inferiore «Ultima Partita» torna al suo nome e mostra l'ultimo risultato registrato della categoria. «Campionato Under …» apre una schermata indipendente e il tasto Indietro torna al club Under precedente. I club cliccati nel campionato si aprono nella medesima categoria. Trasferimenti, finanze e storia del club restano informazioni condivise del club, come già per le riserve.

Calendari e classifiche usano gli stessi widget originali: date e posizioni blu, risultati/punti viola, intestazioni grigie, nome del club evidenziato, indicatori casa/trasferta, scorrimento nativo. Nel calendario club sono visibili i controlli di stagione, Annulla e Organizza: quelli senza dati o operazioni Under disponibili restano disattivati e non invocano operazioni della prima squadra.

## Campionato

La cornice usa il menu originale 0x5ed780, con quattro schede sopra e cinque sotto, intestazione, barra laterale e pulsanti di navigazione originali. Lo stato appartiene al nodo dello schermo, non a una selezione globale di squadra.

| Comando | Dati e comportamento |
| --- | --- |
| Classifica | Classifica della categoria e del gruppo Under; filtri Totale/Casa/Trasferta. |
| Risultati | Partite disputate dell'intero gruppo, non soltanto del club selezionato. |
| Calendario | Calendario completo del gruppo; collegamenti a entrambe le squadre, date e risultati. |
| Programma | Elenco degli incontri del gruppo; nessuna partenza di partite da una vista di sola consultazione. |
| Statistiche Squadre | Totali di gare, vittorie, pareggi, sconfitte, reti e punti ricavati dai risultati Under. |
| Statistiche Giocatore | Intestazioni native; vuota quando non esistono statistiche individuali Under registrate. |
| Statistiche Arbitri | Intestazioni native; vuota quando non esistono statistiche arbitrali Under registrate. |
| Premi / Storia | Vincitore e secondo del campionato corrente solo quando tutti gli incontri sono conclusi. Nessun albo storico inventato. |
| Stampa | Anche il menu originale del club usa il calendario Under. Stampa PDF tramite il servizio esistente: classifiche filtrate, risultati/calendari, oppure dettaglio partita della categoria. |
| Data / risultato | Dettaglio dell'incontro con squadre, data effettiva/schedulata e punteggio. Indietro riporta alla scheda precedente. |

I calendari possono contenere tutti i 240 incontri di un gruppo di 16 squadre. La modalità Ultima Partita sceglie l'ultimo incontro effettivamente disputato, mentre Prossima Partita sceglie il prossimo non disputato. Il gioco richiede ancora gli effettivi disponibili per avviare una partita e conserva i controlli su proprietà, categoria e calendario.

## Limiti dei dati, distinti dalla grafica

Questo aggiornamento uniforma la cornice, i controlli e la navigazione. Non introduce un nuovo archivio di statistiche individuali/arbitrali, referti completi o stagioni Under precedenti, né la programmazione di amichevoli Under. Le viste prive di questi dati sono vuote e Organizza rimane disattivato: non vengono letti dati senior per riempirle. Composizione dei gruppi, simulazione e formato del salvataggio restano quelli esistenti.

## Installazione e verifica

Chiudere gioco e preparatore e installare `Gold-Update-2026-11-13-10-Native-Under-1.0.0-x64-Setup.exe` nella Gold Edition esistente. Include tutte le correzioni 09, aggiorna anche l'eventuale programma di un’installazione precedente e conserva copie .before-update-10. Nessun ricalcolo degli ZIP o sostituzione del pacchetto giocatori.

Test ASan/UBSan: le quattro categorie, nove schede native, navigazione annidata, ritorno dal dettaglio partita, link della stessa categoria, stampa, calendari completi fino a 240 partite, colori/stili dei widget, filtri casa/trasferta, selezioni e schermate senior isolate, opzioni e gestione dell'unwind. Suite campionati con persistenza e gruppi fino a 32.000 club invariata. Build Windows x64 MinGW e setup NSIS, verifica PE/versione/icona/dipendenze.

Le verifiche UI usano i servizi originali dei widget sostituiti da doppi di test: non sono screenshot di una sessione Windows. Non è stata verificata interattivamente una carriera privata.
