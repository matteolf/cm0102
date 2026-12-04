# Gold Edition 2.06 aggiornata (r2)

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica il setup Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.6-r2/downloads/Gold-Update-2.06-r2-x64-Setup.exe).

Chiudi il gioco e installa nella cartella Gold Edition esistente. Include tutte le correzioni precedenti e CA/PA sulla prima riga di Nascoste. La versione mostrata nelle opzioni e nel titolo è **2.06 r2**, per distinguere questa build dalla prima 2.06. Il setup conserva dati, impostazioni e salvataggi; mantiene il backup eseguibile `.before-2.06-r2` e rimuove i precedenti backup eseguibile 2.01–2.05.

## Frecce nel profilo

La routine originale `0x55fa98` costruisce il widget all’indirizzo `Display + 0xba95e + indice * 0x18c`; `0x5ee590` riceve lo stesso puntatore per disegnarlo. Il codice delle frecce aggiungeva erroneamente altri 8 byte, confondendo il widget con il campo interno dell’azione. Le associazioni non coincidevano mai con i widget disegnati.

Ora il profilo riconosce i widget corretti: freccia verde per crescita, rossa per peggioramento, nessuna per valori invariati o storico indisponibile. Usa il delta nativo `TrainingManager::get_attribute_change` (`0x8b37c0`), lo stesso usato dai colori nella schermata Allenamento (`0x8b8184`). La correzione vale anche nelle Under e sulle partite esistenti: riaprire il profilo del giocatore. I dati di giocatore e allenamento vengono ripristinati dopo la lettura e rimangono invariati.

Il test precedente costruiva lo stesso indirizzo errato della produzione. La fixture ora usa il puntatore nativo: il test fallisce sulla build precedente e passa dopo la correzione. Verifica pixel verdi/rossi, direzione, valori invariati, celle strette, cambio scheda e ripristino dei dati anche dopo interruzione.

Tre test mirati ASan/UBSan passati: attribute_trends, hidden_search, updates_screen. Build Windows x64, versione risorse 2.0.6, eseguibile/logo estratti dal setup confrontati con gli input. Nessuna sessione interattiva Windows o verifica sul salvataggio reale di Calvi effettuata.
