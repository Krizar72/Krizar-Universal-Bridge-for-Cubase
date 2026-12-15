# Krizar Universal Bridge for Cubase

**VST3 per Steinberg Cubase · macOS · Apple silicon · 0.2.0 beta**

**[Scarica la 0.2.0 beta per macOS (ZIP, 34,4 MB)](https://github.com/Krizar72/Krizar-Universal-Bridge-for-Cubase/releases/download/v0.2.0-beta/Krizar-Universal-Bridge-for-Cubase-0.2.0-beta-macOS.zip)** · [Note della versione](https://github.com/Krizar72/Krizar-Universal-Bridge-for-Cubase/releases/tag/v0.2.0-beta) · [English](../README.md) · [Compilazione](Build.md) · [Sostieni il progetto](../SUPPORT.md)

Usa gli effetti e gli strumenti VST3 per Mac Intel con **Cubase in modalità nativa su Apple silicon**. Ogni istanza del bridge avvia un processo Intel separato con Rosetta per il VST3 che scegli. La compatibilità dipende dal singolo plug-in e dalla sua licenza. Lavora su una copia del progetto e conserva una traccia esportata.

## Novità della 0.2.0

- **Automazione dall’editor originale.** Attiva **W** in Cubase e muovi una manopola durante la riproduzione. Per riascoltare l’automazione disattiva **W** e attiva **R**.
- **Nomi dei parametri.** Il bridge trasmette i nomi del plug-in a Cubase e conserva gli identificativi dei primi 64 controlli. La registrazione diretta richiede che il plug-in segnali le modifiche a un parametro automatizzabile.
- **Barra compatta.** Quando carichi il plug-in o riapri l’insert, l’editor originale si apre in una finestra separata in primo piano. **Editor** la richiama e **Controls** mostra il selettore e i comandi del bridge.

## Prove in Cubase Pro 15

Cubase ha creato la corsia **Test Cutoff** e ha registrato il movimento inviato dall’editor di un effetto Intel di prova. Al secondo passaggio, con la scrittura disattivata, il plug-in ha ricevuto da Cubase la curva registrata. Abbiamo verificato anche il richiamo del valore di **hiCut** in un progetto precedente con Dirty Filter Plus.

In un host VST3 separato abbiamo verificato un trascinamento simulato nell’editor originale di Dirty Filter Plus, le finestre di Dirty Filter Plus e HoRNet3XOver e uno strumento Intel di prova.

## Installazione

Occorrono macOS 13.5 o successivo, [Rosetta disponibile](https://support.apple.com/it-it/102527) e il VST3 originale per Mac Intel a 64 bit, già installato e autorizzato. Apple ha annunciato limitazioni a Rosetta dopo macOS 27.

- Chiudi Cubase.
- Se stai aggiornando, sposta i due vecchi Krizar Bridge fuori da `~/Library/Audio/Plug-Ins/VST3` e conservali come copia di sicurezza. Lascia installati i plug-in originali.
- Estrai il pacchetto che termina con **macOS.zip** oppure [compila i sorgenti](Build.md).
- Apri la cartella che contiene i due file VST3.
- Fai doppio clic su **Install.command**.
- Riapri Cubase in modalità nativa.
- Se necessario, ripeti la scansione da **Studio → Gestore dei plug-in VST**.
- Cerca **Krizar Bridge**.

L’installazione si ferma se trova una copia esistente.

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
