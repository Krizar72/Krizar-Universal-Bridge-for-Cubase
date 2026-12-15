# Krizar Universal Bridge for Cubase

**VST3 per Steinberg Cubase · macOS · Apple silicon · 0.2.0 beta**

[Versioni pubblicate](https://github.com/Krizar72/Krizar-Universal-Bridge-for-Cubase/releases) · [English](../README.md) · [Compilazione](Build.md) · [Sostieni il progetto](../SUPPORT.md)

Usa gli effetti e gli strumenti VST3 per Mac Intel con **Cubase in modalità nativa su Apple silicon**. Ogni istanza del bridge avvia un processo Intel separato con Rosetta per il VST3 che scegli. La compatibilità dipende dal singolo plug-in e dalla sua licenza. Lavora su una copia del progetto e conserva una traccia esportata.

## Verifiche della beta

La 0.2.0 apre automaticamente l’editor originale quando carichi il plug-in o riapri l’insert. Il bridge si riduce a una barra. **Editor** riporta in primo piano la finestra separata, **Controls** mostra il selettore e i comandi alternativi. Chiudendo l’insert nascondi anche l’editor e l’audio continua. Dopo l’aggiornamento riavvia Cubase.

In un host VST3 di prova abbiamo verificato i gesti inviati dallo strumento Intel di test e un trascinamento simulato nell’editor originale di Dirty Filter Plus. Abbiamo verificato anche la lettura e il richiamo del valore salvato.

Su macOS 26.7.4 le finestre originali di DirtyFilterPlus e HoRNet3XOver hanno superato una verifica separata del livello delle finestre con cambi di app simulati. Con la 0.1.0 abbiamo provato in Cubase Pro 15 nativo entrambi gli effetti in insert e in esportazione, oltre al richiamo del progetto e all’automazione di DirtyFilterPlus. Per lo strumento abbiamo usato un sintetizzatore di prova in un host separato.

## Installazione

Occorrono macOS 13.5 o successivo, [Rosetta disponibile](https://support.apple.com/it-it/102527) e il VST3 originale per Mac Intel a 64 bit, già installato e autorizzato. Apple ha annunciato limitazioni a Rosetta dopo macOS 27.

- Chiudi Cubase.
- Estrai il pacchetto che termina con **macOS.zip** oppure [compila i sorgenti](Build.md).
- Apri la cartella che contiene i due file VST3.
- Fai doppio clic su **Install.command**.
- Riapri Cubase in modalità nativa.
- Se necessario, ripeti la scansione da **Studio → Gestore dei plug-in VST**.
- Cerca **Krizar Bridge**.

L’installazione si ferma se trova una copia esistente. Per aggiornarla o rimuoverla, chiudi Cubase e sposta i due Krizar Bridge fuori da `~/Library/Audio/Plug-Ins/VST3`. Lascia installati i plug-in originali.

Le firme sono locali e manca la notarizzazione Apple. macOS può bloccare i file scaricati. In quel caso usa la compilazione locale mantenendo attive le protezioni del Mac.

## Primo utilizzo

- Per un effetto, inserisci **Krizar Bridge FX** negli insert audio.
- Per uno strumento, crea una traccia Instrument con **Krizar Bridge Instrument**.
- Ferma la riproduzione.
- Premi **Scan**.
- Scegli il VST3 Intel. **U** indica la cartella utente, **S** quella di sistema. La lista comprende sia strumenti sia effetti.
- Premi **Load**. Il caricamento riparte dalle impostazioni iniziali del plug-in.
- Attiva **W** in Cubase.
- Avvia la riproduzione.
- Muovi una manopola nella finestra originale.
- Ferma la riproduzione.
- Disattiva **W**.
- Attiva **R**.
- Riascolta il passaggio per leggere l’automazione.
- Salva il progetto e verifica il richiamo prima di usarlo in produzione.

## Limiti

Un VST3 Intel per istanza, con ingresso e uscita principali mono o stereo. Il bridge sceglie la prima classe compatibile nel pacchetto. Sono esclusi VST2, AU, Windows, 32 bit, sidechain e uscite multiple. I plug-in universali o nativi restano fuori dall’elenco.

L’ingresso MIDI accetta fino a 512 messaggi brevi per blocco interno di 2.048 campioni. SysEx e uscita MIDI sono esclusi. L’automazione viene aggiornata a blocchi.

Il bridge usa i primi 64 parametri nell’ordine del plug-in e conserva gli identificativi delle versioni precedenti. Per scrivere dall’editor, il parametro deve essere automatizzabile e il plug-in deve inviare gli eventi di modifica. Alcuni host conservano i nomi numerati. Se cambi plug-in o versione controlla la corrispondenza con **Controls**. I valori sul bridge sono in percentuale.

Lo scambio audio sincrono può causare interruzioni. Se il processo Intel si ferma, FX lascia passare il suono originale e Instrument resta muto. Abbassa il volume prima di ricaricare. Il salvataggio accetta fino a 8 MiB per istanza e dipende dal plug-in. In caso di errore può rimanere lo stato precedente. La latenza viene letta al caricamento. Usa solo plug-in e progetti affidabili.

Il software è gratuito sotto [licenza AGPLv3](../LICENSE). I [contributi PayPal](../SUPPORT.md) sono facoltativi.
