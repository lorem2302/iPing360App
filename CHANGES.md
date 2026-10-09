# Modifiche a iPing360App

## 9 ottobre 2026 — lettura dei dati del sonar (ramo `fix-lettura`)

Quattro problemi che impedivano di ricevere dati corretti dal Ping360. Il resto dell'app
(connessione UDP/seriale, comandi `set_auto_transmit` / `set_transducer`, variabili MOOS) è
invariato.

### 1. Lettura di un solo byte per ciclo
- **Prima:** `m_device->read()` una volta per `Iterate()`. In ping-cpp `PingDevice::read()` legge
  **un byte** dalla porta e restituisce un messaggio solo quando il parser lo ha completato
  (`ping-device.cpp`). A 4 Hz arrivavano 4 byte al secondo, mentre una scansione è lunga
  centinaia di byte: un messaggio non arrivava quasi mai.
- **Ora:** `readAvailable()` legge a blocchi (1024 byte) tutto ciò che la porta ha già ricevuto e
  lo passa a un `PingParser` dell'app (`m_parser`, 4096 byte come quello interno di
  `PingDevice`; il default di 512 non basta per 1200 campioni). La porta non blocca: `read()`
  restituisce 0 quando il buffer è vuoto. Ogni messaggio completo va a `handleMessage()`.
  Protezione: al massimo ~1 MB per ciclo.

### 2. Porta distrutta alla fine di `OnStartUp()`
- **Prima:** `port` era uno `shared_ptr` locale di `OnStartUp()`; `Ping360` lo conserva **per
  riferimento** (`PingDevice(PingPort& port) : _port(port)`), quindi dopo `OnStartUp()` il
  dispositivo puntava a un oggetto distrutto (crash o comportamento imprevedibile alla prima
  lettura).
- **Ora:** la porta è un membro (`m_port`); il dispositivo è un `std::unique_ptr<Ping360>`
  (`m_device`, prima un `new` mai liberato). L'ordine dei membri fa sì che il dispositivo venga
  distrutto prima della porta. Se l'inizializzazione fallisce, `m_device` viene azzerato e
  `Iterate()` non fa nulla.

### 3. Campi dei messaggi letti come byte singoli
- **Prima:** `pload_data[2]`, `[6]`, `[10]`, `[12]`… prendevano solo il byte basso di campi a
  16 bit (`angle`, `sample_period`, `number_of_samples`, `data_length`, `start_angle`,
  `stop_angle`). Esempio: angolo 300 gradianti → 44; 1200 campioni → 176.
- **Ora:** `handleMessage()` usa le classi generate da ping-cpp (`ping360_device_data` per il
  2300, `ping360_auto_device_data` per il 2301, da `ping-message-ping360.h`) con i loro metodi
  (`angle()`, `data_length()`, `data()`, …). Le variabili pubblicate sono le stesse di prima.

### 4. Parametri dal MOOSDB troncati a 8 bit
- **Prima:** `static_cast<uint8_t>(msg.GetDouble())` in `OnNewMail()`: `TRANSMIT_DURATION` 500 →
  244, `TRANSMIT_FREQUENCY` 750 → 238, `STOP_ANGLE` 399 → 143, `SAMPLE_PERIOD` > 255 troncato.
- **Ora:** valore intero senza troncamento (i campi del protocollo sono a 16 bit).
- Insieme: `m_new_config` diventa vero **solo** per le variabili di configurazione del sonar
  (prima per ogni messaggio, anche `APPCAST_REQ`, e la configurazione veniva rimandata a ogni
  richiesta di report). `m_verbose_output` ora è inizializzato.

### Verifica
Con un finto Ping360 in Python su UDP (risponde a `protocol_version` e `device_information`,
poi dopo `auto_transmit` (2602) manda `auto_device_data` (2301) con 1200 campioni ed eco al
campione 800):
- connessione: `PING360_CONNECTED = 1`;
- comando inviato al sonar con i valori interi giusti: 500, 889, 750, 1200, 0, 399;
- 362 scansioni in ~11 s, angoli fino a 385 gradianti, `PING360_NUM_OF_SAMPLES` = 1200,
  `PING360_SAMPLE_PERIOD` = 889;
- `PING360_DATA`: 1200 valori, eco all'indice 800.
Non provato con il sonar vero né con BlueSim.

### Da sapere (non modificato)
- **ping-cpp va preparata a parte** (è in `.gitignore`): `git clone --recursive
  https://github.com/bluerobotics/ping-cpp`, poi generare i sorgenti del Ping360:
  `python3 src/generate/generate-message.py --output-dir src/message` e
  `python3 src/generate/generate-device.py --output-dir src/device`. Meglio come submodule.
- **Nome del processo:** lanciata con il percorso completo (`~/…/bin/iPing360App file.moos`) l'app
  cerca un blocco di configurazione con quel nome, non lo trova e usa i default (seriale).
  Lanciarla per nome o con pAntler.
- **Crash all'uscita se la connessione fallisce:** `std::future_error` dal distruttore del link
  di ping-cpp (il ciclo di eventi non era partito). È nella libreria.
- **Modalità manuale (`set_transducer`):** fa un ping a un solo angolo a ogni cambio di
  configurazione; per scansionare va fatto avanzare l'angolo a ogni ciclo.
- `buildReport()` e `Ping360App_Info.cpp` sono ancora quelli del modello.
