# Gold 2.19 — titolo leggibile e creazione con tutti i giocatori

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica il setup Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.19/downloads/Gold-Update-2.19-Readable-Title-x64-Setup.exe).

Richiede **2.18**. Chiudi il gioco e installa nella stessa cartella.

Il titolo «Championship Manager: Gold Edition» usa il carattere normale
bianco, centrato, invece del carattere decorativo che rendeva le lettere
illeggibili. Le altre intestazioni rimangono invariate.

Corretto il blocco «historical clubs lost during native trim: 0 of 664»
quando è attiva l’opzione Carica tutti i giocatori. Questa opzione salta
la selezione nativa e non genera la mappa di conversione degli ID: ora il
controllo legge gli ID effettivi della tabella conservata. Non disattiva
l’opzione e continua a controllare presenza e assenza di competizioni dei
club nuovi.

L’aggiornamento modifica solo il programma, mantenendo database, impostazioni
e salvataggi. Backup del programma precedente in `.before-2.19`.
Rimane valido il requisito di una nuova partita per creare i club della 2.18.

Il log allegato segnala anche un pacchetto locale giocatori rifiutato come
non valido. Questo aggiornamento non dichiara di aver riparato quel file,
che non è allegato: non sostituisce né cancella il catalogo locale.

Riferimenti controllati sul PE originale 3.9.68: heading 0x803f30..0x803f79
(font 7, argomento 11 del widget a 0x55f990); trim 0x5269d8..0x5269ef
con deviazione Force Load All di `starter.py` a 0x527229; costruzione mappa
0x5270aa..0x52714a. Nessuna nuova procedura nativa sostituita.
