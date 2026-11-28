# Espansione di campionati e nazioni in Gold 2.6

La tabella del motore Gold comprende 27 nazioni con regole di lega, inclusa
la Corea del Sud. La 2.6 mantiene tutte le selezioni disponibili.
I nuovi campionati richiedono identificativi propri per nazione, divisioni e
coppe, insieme a calendari e verifiche di salvataggio.

| Richiesta | Riscontro e lavoro necessario |
| --- | --- |
| Cina | Nick's Patcher offre la conversione Corea del Sud → Cina. Per avere entrambe, Gold deve inizializzare una struttura di campionato cinese separata, con regole e club della stagione selezionata. |
| Repubblica Ceca, Egitto, Arabia Saudita, Cile, Svizzera | Le nazioni possono comparire nei database. Una lega selezionabile richiede una definizione propria di divisioni, coppa, calendario, retrocessioni e accessi continentali. La presenza dei club nel database da sola lascia le leghe non selezionabili. |
| Categorie inferiori | Il motore ha già codice per promozioni, retrocessioni e variazione delle dimensioni su divisioni esistenti, compresa la struttura storica della Serie C. Una categoria aggiuntiva richiede una divisione persistente, un collegamento con la categoria superiore e una base di club completa. Le conversioni Galles → categorie inglesi sono incompatibili con il vincolo di mantenere il Galles giocabile. |
| Giappone, Irlanda del Nord, Portogallo | Sono già nella struttura Gold. Il Giappone ha J1 e J2, l'Irlanda del Nord due divisioni, il Portogallo regole per le prime due serie. Per estendere la catena sotto l'ultimo livello, serve una prova di calendario, promozioni e retrocessioni su più anni. |
| San Marino e altre nazionali minori | San Marino è già presente nelle tabelle della Nations League. La qualificazione europea usa formati diversi secondo l'edizione. Va verificato il sorteggio di ciascuna edizione prima di estendere il numero delle partecipanti. |
| Serbia e Australia | Gold gestisce già i nomi e le federazioni secondo l'epoca. La Jugoslavia resta disponibile per le epoche pertinenti. L'Australia passa all'AFC a partire dal 2006. |

Una nuova lega può entrare nel setup dopo una prova di nuova partita che
selezioni insieme la lega aggiunta e quelle esistenti, completi una stagione,
registri promozioni, retrocessioni e posti continentali, quindi ricarichi il
salvataggio. I binari Tapani, Saturn e Nick operano su indirizzi del gioco
originale. In Gold, le modifiche di struttura e calendario vanno applicate
al motore ricompilato e alle tabelle che distribuisce.

Riferimenti:
[Nick's CM0102Patcher](https://github.com/nckstwrt/CM0102Patcher),
[guida alle sostituzioni di lega](https://champman0102.net/viewtopic.php?t=1540),
[tabella nazioni Gold](../../src/recomp_rt/win/season_nation_table.c),
[regole internazionali Gold](../../src/recomp_rt/win/season_intl.c),
[qualificazioni Gold](../../src/recomp_rt/win/season_intl_euroq.c).
