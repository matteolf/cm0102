# Gold 2.11 — Menu Azioni e rosa dell'assistente

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica l'aggiornamento Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.11/downloads/Gold-Update-2.11-Actions-Squad-x64-Setup.exe).

Richiede **2.10** già installata. Chiudere il gioco e installare nella stessa
cartella Gold; avviare **Avvia Gold Edition.lnk**. Pacchetto separato con il solo
runtime: conserva impostazioni, database e salvataggi. Backup dell'eseguibile
precedente con suffisso `.before-2.11`.

Il menu Azioni del proprio giocatore presenta:

- **Squadre** come prima voce: sostituisce il vecchio spostamento Prima/Riserve
  e contiene tutte le destinazioni disponibili.
- **Modifica numeri** prima della voce nativa di rilascio gratuito.
- **Modifica ruoli** in fondo, quando l'opzione Gold corrispondente è attiva.

I sottomenu, compresi intervalli dei numeri e scelte dei ruoli, si aprono verso
sinistra e rimangono entro lo schermo. Nessun gruppo unico annidato sotto Squadre.
Le altre azioni native restano disponibili.

L'assistente usa soltanto la squadra da cui viene richiamato: Prima squadra,
Riserve oppure la specifica Under. Vale per squadra migliore, forma, Under 21,
Migliori undici e panchina. Se mancano giocatori lascia i posti vuoti, senza
attingere alle altre rose. Riconosce sia gli spostamenti Gold sia le assegnazioni
Prima/Riserve originali.

Tre test mirati con ASan/UBSan superati: player_actions, dynamic_picker e
updates_screen. Verificati ordine, sottomenu, menu pieno e opzione ruoli On/Off;
rose miste, categorie, panchina, selezioni corte/vuote. Menu e apertura laterale
verificati nel runtime nativo diagnostico. Build Windows x64 e installer NSIS;
risorse 2.0.11, icona, import di sistema e runtime estratto identico alla build
controllati. Per il checker si usa un alias tecnico 2.0.11 del nome pubblico
2.11. Installazione interattiva su Windows non eseguita.

[Dettagli tecnici](../research/2026-11-19-actions-layout-squad.md) ·
[Dimensione e SHA-256](gold-2.11-artifacts.json).
