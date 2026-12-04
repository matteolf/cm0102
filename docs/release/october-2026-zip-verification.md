# Verifica ZIP October 2026 fornito dall'utente

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

11 novembre 2026. File: `October 2026 Data Update.zip`, SHA-256 `722b40587a44943886a2dc7a739da821f83d4ed8d588539cbfcee5dc16207b34` (18.063.581 byte). Verificato con l'importatore di produzione del commit cd12db82, identico al codice incluso in Gold-ZIP-Compatibility-1.0.0-x64-Setup.exe.

## Struttura e riconoscimento

69 elementi, dati nella cartella `October 2026 Data Update/`, compressione Stored/Deflate supportata. Tabelle obbligatorie presenti nella stessa cartella di index.dat. I file tattiche e grafica non sono necessari all'importazione e non interferiscono.

La firma corrisponde alla versione October 2026 gia censita. Record staff da 110 byte, rispetto ai 157 byte del 3.9.68; entrambi supportati. Applicata la correzione verificata +25 anni per nascita e storia dei club. Esempi nel pack risultante: Francesco Camarda 2008, Lionel Messi 1987, Cristiano Ronaldo 1985.

## Risultato effettivo

- 116.405 identita disponibili nel pack, incluse 9.561 marcate come svincolati senza contratto.
- 12.214 identita nel catalogo richiedono verifica.
- Zero ZIP rifiutati; CRC del pack verificato.
- Tutti i 139.587 record giocatore della sorgente hanno esattamente un ID corrispondente nell'audit: nessuno perso prima della creazione dell'identita.
- Audit: 116.446 record accettati, 21.022 in revisione, 2.119 esclusi automaticamente per nascita assente/incompleta. I record fonte non equivalgono alle identita: i duplicati compatibili sono accorpati.
- CSV compatto: 16.069 righe, ripartite in 8.634 CLUB_AMBIGUOUS, 3.878 CLUB_MISSING, 1.915 BIRTH_DATE_CONFLICT e 1.642 NATIONALITY_CONFLICT.
- Riselezione dello stesso ZIP: 0 ZIP registrati, 1 gia presente, stesso pack, nessun duplicato.

I record rimasti in revisione non indicano un errore di decompressione o di struttura. Per esempio, il primo club storico di Dovydas Norvilas e FK Atlantas Klaipeda (ID 980), che nella sorgente ha nazione -1: il club attuale FK Banga Gargzdai e invece valido. Analogamente KSCT Menen e KSK Ronse hanno nazione -1. L'importatore non inventa la nazione del club storico e richiede la correzione tramite CSV. I trasferimenti multipli nello stesso primo anno possono produrre CLUB_AMBIGUOUS.

## Uso

Installare a gioco chiuso [l'aggiornamento ZIP](https://github.com/matteolf/cm0102/raw/refs/heads/codex/player-import-recovery/downloads/Gold-ZIP-Compatibility-1.0.0-x64-Setup.exe). Selezionare direttamente lo ZIP originale: non occorre estrarlo, rinominarlo o modificarlo. Esportare il database CSV per correggere le righe in revisione. La verifica non comprende una partita completa su Windows.
