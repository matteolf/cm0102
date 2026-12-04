# Gold 2.10 — Modifica ruoli giocatore

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica il setup Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.10/downloads/Gold-Update-2.10-Role-Editor-x64-Setup.exe).

Richiede **2.09** già installata. Chiudere il gioco e installare nella stessa
cartella Gold. Avviare **Avvia Gold Edition.lnk**. Il pacchetto separato aggiorna
solo il runtime e conserva database, salvataggi e impostazioni. Backup del
programma precedente: `.before-2.10`.

1. Nelle impostazioni Gold attivare **Modifica ruoli giocatore** (predefinito Off).
2. Aprire un proprio giocatore e scegliere **Azioni → Squadra, numero di maglia
   e ruoli → Modifica ruoli giocatore**.
3. Scegliere un ruolo e **Rimuovi tutto il ruolo**, oppure una sua singola corsia.
   Per togliere un lato indipendentemente dal ruolo usare **Rimuovi lato da tutti
   i ruoli**. Sono distinte sinistra, centro-sinistra, centro, centro-destra e destra.
4. **Ripristina tutti i ruoli rimossi** annulla le esclusioni di quel giocatore.
5. Salvare normalmente la partita, preferibilmente con un nuovo nome alla prima
   modifica. Per conservarle, continuare con Gold 2.10 o successiva.

Esempi: togliere Difensore non cancella Centrocampista; togliere Destra vale per
ogni ruolo; togliere solo Difensore/Destra conserva Centrocampista/Destra.
Il comando rifiuta di eliminare l'ultima posizione valida. Le esclusioni sono
conservate nella partita, senza cambiare gli attributi originali. Disattivare
l'opzione nasconde i comandi: per annullare modifiche già fatte usare Ripristina.

Assistente e Migliori undici rispettano le esclusioni insieme a piede, lato e
linea effettiva del modulo. Verificato l'ordine portiere, libero, difesa, mediana,
centrocampo, trequarti, attacco, già distinto dal motore. La posizione manuale
fuori ruolo rimane un'azione consentita dal gioco.

Cinque test mirati passano con ASan/UBSan: role_editor, dynamic_picker,
player_actions, season_part e updates_screen. Verificati menu nel runtime nativo
diagnostico e compilazione Windows x64. Setup NSIS estratto con runtime identico
alla build; versione 2.0.10, icona e dipendenze di sistema controllate. Il checker
usa un alias tecnico 2.0.10 per il nome visualizzato 2.10. Non eseguita
installazione interattiva su Windows.

[Dettagli e formato salvataggio](../research/2026-11-19-role-editor.md) ·
[Dimensione e SHA-256](gold-2.10-artifacts.json).
