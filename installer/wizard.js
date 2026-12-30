/* Installer web: collaudo guidato e configurazione via Web Serial.
   Protocollo: il dispositivo scrive "@HW {json}" e "@EVT {json}", la pagina invia "@CMD {json}". */
'use strict';

// ------------------------------------------------------------------ testi della pagina
const U = {
  en: {
    title: 'Install and set up in a few minutes',
    intro: 'Connect the CYD 2.8" board with USB, with your I2C sensors already plugged in. Use Chrome or Edge on a desktop computer.',
    s1: 'Install the firmware', s1d: '(skip if it is already installed)', install: 'Install firmware',
    variant: 'Version: ', v_std: 'Standard (sensors only)', v_net: 'With network sources (GoodWe SEMS+)',
    unsupported: 'Your browser does not support Web Serial. Use Chrome or Edge on a desktop computer.', https: 'This page must be opened over HTTPS.',
    s2: 'Guided setup and hardware check', start: 'Start guided setup',
    s2d: 'After installing, close the installer window and press the button: the board restarts and the setup begins.',
    serial_log: 'Serial log', footer: 'Open source project by Andrea Colma – Apache License 2.0',
    yes: 'Yes', no: 'No', skip: 'Skip', next: 'Continue', retry: 'Try again', back: 'Back',
    connecting: 'Connecting to the board…', no_hw: 'The board did not answer. Is the firmware installed? Try unplugging and plugging the USB cable, then press "Try again".',
    found_board: 'Board found', st_connect: 'Connection', st_display: 'Display', st_backlight: 'Backlight', st_touch: 'Touch', st_led: 'RGB LED',
    st_ldr: 'Light sensor', st_sensors: 'Sensors', st_preset: 'Settings', st_lang: 'Language', st_net: 'Network', st_done: 'Done',
    d_q: 'Does the display show the same picture?', d_hint: 'Four numbered corners (1 red top-left, 2 green top-right, 3 blue bottom-right, 4 yellow bottom-left), a white frame on the edge and the arrow pointing up.',
    d_which: 'Which one looks most like what you see on the board?', d_inv: 'Colours inverted', d_bgr: 'Red and blue swapped', d_rot180: 'Upside down', d_mirror: 'Mirrored',
    d_rot90: 'Rotated 90°', d_cut: 'Cut off, shifted or with noise', d_blank: 'White, black or only noise', d_fail: 'The display could not be configured. You can continue: the logger also works without it (headless).',
    d_none: 'No display found: headless mode. Display checks are skipped.',
    st_orient: 'Orientation', o_q: 'Hold the board the way you will use it (or as it will sit in its case). Rotate the picture until the arrow "UP" points up.',
    o_ok: 'This is the right way up', theme_q: 'Colour theme',
    bl_q: 'Did the screen dim and come back?', t_hint: 'Touch the target on the board screen with a fingertip or a stylus.', t_waiting: 'Waiting for touch',
    t_test: 'Now touch anywhere on the board: the dot here must follow your finger.', t_ok: 'Works', t_redo: 'Not precise, calibrate again',
    t_restart: 'Start over', t_raw: 'Raw touch readings', t_far: 'That touch was too close to a previous one. Touch exactly the target shown on the board.',
    t_bad: 'The four touches do not form a rectangle: probably one was not on the target. Let\'s start over.',
    led_q: 'Did the LED on the back show red, green and blue, in this order?', ldr_hint: 'Cover the small light sensor next to the display with a finger.',
    led_one: 'The LED on the back of the board should now be lit in this colour:', led_see: 'I see it', led_nosee: 'I don\'t see it', led_blink: 'Blink it',
    led_r: 'red', led_g: 'green', led_b: 'blue', led_res: 'Colours seen:',
    ldr_none: 'There is no light sensor', ldr_flat: 'The reading does not change: this board may have no light sensor.', ldr_absent: 'This board has no light sensor: step skipped.',
    ldr_ok: 'Light sensor works.', sens_scan: 'Searching for sensors on the I2C connector…', sens_none: 'No I2C devices found. Check the sensor cable (SDA on IO{sda}, SCL on IO{scl}, 3.3V, GND), or continue without sensors.',
    st_access: 'Access', acc_q: 'How will the device be used? Holding BOOT for 2 s shows QR codes on the display to reach it.',
    acc_field: 'In the field (closed)', acc_field_d: 'The QR codes give only the device network and the page address; the admin password is asked as usual. Safer where other people can reach the board. If you forget the password, it can be reset only over USB with this installer.',
    acc_lab: 'In the lab or at home (open)', acc_lab_d: 'The display also shows the admin password. Anyone holding the board gets full access in seconds: handy for you, your family or a lab; risky where others can press BOOT (they could change settings and export the stored passwords).',
    acc_change: 'You can change this later in the device settings.',
    wx_more: 'Other WiFi networks (optional): the device joins the strongest one available', wx_add: 'Add a network',
    ap_net: 'Device network (AP)', admin_user: 'Admin user', admin_pass: 'Admin password',
    sum_btn: 'Summary to print / save as PDF', sum_wifi: 'Print the WiFi password',
    sum_wifi_confirm: 'Print the WiFi password on the summary?\n\nAnyone who sees or photographs the sheet can join your network and reach the other devices on it, and the sheet travels with the device. Keep it in a safe place.',
    sum_title: 'Device summary', sum_warn: 'This sheet contains passwords: keep it in a safe place.',
    sum_dev: 'Device', sum_board: 'Board', sum_fw: 'Firmware', sum_date: 'Date', sum_net: 'Network', sum_access: 'BOOT access',
    sum_qr_ap: 'Join the device network', sum_qr_page: 'Open the device page', sum_sensors: 'Sensors found', sum_checks: 'Hardware check', sum_none: 'none',
    sum_wifi_hidden: 'not printed', sum_popup: 'Allow pop-ups for this page to open the summary.',
    pwr_title: 'Reset the admin password', pwr_go: 'Generate a new password', pwr_q: 'A new admin password will be generated. The old one stops working; settings and data are kept.',
    pwr_done: 'New admin password:', pwr_ap: 'Device network (AP):', pwr_fail: 'The board did not answer. Check the cable and try again.',
    pwr_old: 'This firmware cannot generate a new password: the current one is:',
    st_board: 'Board', b_q: 'Which board do you have? Look at the back.',
    b_cyd28: 'ESP32-2432S028R ("CYD"). Back: "ESP32-2432S028R" printed on a yellow board, connectors marked CN1 (I2C), P3, P1, SPEAK. Micro-USB (sometimes also USB-C), small light sensor next to the display.',
    b_e32r28t: 'LCDWiki E32R28T / E32R28T-1. Back: "2.8\" LCD Display ESP32-32E 240x320 Resistance Touch" printed on an orange board, connectors marked SPI, UART, BAT, SPEAKER and a 3-pin port "3.3V IO35 GND". USB-C only, no light sensor.',
    b_e32_note: 'On this board the sensors go on the SPI connector: SDA on IO27, SCL on IO18, 3.3V and GND from the 3-pin port (3.3V, IO35, GND). The microSD cannot be used: the log is kept in the internal flash only.',
    b_switch: 'Saving and restarting the board…', b_fail: 'The board did not come back after the restart. Unplug and plug the USB cable, then press "Try again".',
    log_est: 'With these settings the internal memory holds about {d} days of data; older data is overwritten.',
    sens_unknown: 'Unknown device', sens_use: 'Use these sensors', sens_rescan: 'Scan again', sens_live: 'Live values. Optional check: breathe on the humidity sensor, warm up the thermocouple or cover the light sensor.',
    sens_changed: 'reacts', p_title: 'Suggested settings', p_hint: 'Based on the sensors found. You can change everything later from the web page.',
    dev_name: 'Device name', sample_s: 'Sample every (s)', log_s: 'Log every (s)', ch_names: 'Channel names', apply: 'Apply',
    lang_q: 'Language of the display and of the web page on the device', net_wifi: 'Connect to my WiFi', net_ap: 'No network: the board creates its own WiFi (access point)',
    ssid: 'Network name (SSID)', wpass: 'WiFi password', static_ip: 'Static IP address', ip: 'IP address', gw: 'Gateway', mask: 'Subnet mask', dns: 'DNS',
    connect: 'Connect', net_trying: 'Connecting to the WiFi… (up to 20 s)', net_fail: 'Connection failed. Check name and password.', net_ok: 'Connected',
    done_title: 'Your logger is ready', open_page: 'Open the device page', open_hint: 'Or scan the QR code with your phone. The computer must be on the same network (guest networks often isolate devices).',
    ap_hint: 'Join this WiFi with your phone or computer, then open', pw_note: 'Device password (needed to change the settings):',
    report: 'Download the setup report', results: 'Hardware check', r_ok: 'OK', r_fail: 'problem', r_skip: 'skipped', disconnect: 'Disconnect',
    no_serial: 'Web Serial is not available. Use Chrome or Edge on a desktop computer.',
    s3: 'Forgot the admin password?', pwr_btn: 'Reset the admin password over USB', pwr_d: 'Connect the board to this computer with the USB cable. A new admin password is generated; settings and data are kept.',
    np_q: 'The board does not appear in the list?',
    np_1: 'Use a data USB cable: many cables only charge. If the board lights up but the list stays empty, try another cable.',
    np_2: 'Windows: the board uses a CH340 USB chip. Open Settings → Windows Update → Advanced options → Optional updates → Driver updates, select the "wch.cn" CH340 driver and install it. Then unplug and plug the board.',
    np_3: 'If it is not there, install the CH340 driver from the maker of the chip (WCH, wch-ic.com) and restart the computer.',
    np_4: 'macOS and Linux usually need nothing. Close other programs that may be using the port (Arduino IDE serial monitor, other browser tabs).'
  },
  it: {
    title: 'Installa e configura in pochi minuti',
    intro: 'Collega la scheda CYD 2.8" via USB, con i sensori I2C già collegati. Usa Chrome o Edge su un computer.',
    s1: 'Installa il firmware', s1d: '(salta se è già installato)', install: 'Installa il firmware',
    variant: 'Versione: ', v_std: 'Standard (solo sensori)', v_net: 'Con fonti di rete (GoodWe SEMS+)',
    unsupported: 'Il tuo browser non supporta Web Serial. Usa Chrome o Edge su un computer.', https: 'Questa pagina va aperta in HTTPS.',
    s2: 'Configurazione guidata e collaudo', start: 'Avvia la configurazione guidata',
    s2d: 'Dopo l\'installazione chiudi la finestra dell\'installer e premi il pulsante: la scheda si riavvia e parte la configurazione.',
    serial_log: 'Log seriale', footer: 'Progetto open source di Andrea Colma – Apache License 2.0',
    yes: 'Sì', no: 'No', skip: 'Salta', next: 'Continua', retry: 'Riprova', back: 'Indietro',
    connecting: 'Connessione alla scheda…', no_hw: 'La scheda non risponde. Il firmware è installato? Prova a staccare e riattaccare il cavo USB, poi premi "Riprova".',
    found_board: 'Scheda trovata', st_connect: 'Connessione', st_display: 'Display', st_backlight: 'Retroilluminazione', st_touch: 'Touch', st_led: 'LED RGB',
    st_ldr: 'Sensore di luce', st_sensors: 'Sensori', st_preset: 'Impostazioni', st_lang: 'Lingua', st_net: 'Rete', st_done: 'Fine',
    d_q: 'Il display mostra la stessa immagine?', d_hint: 'Quattro angoli numerati (1 rosso in alto a sinistra, 2 verde in alto a destra, 3 blu in basso a destra, 4 giallo in basso a sinistra), una cornice bianca sul bordo e la freccia verso l\'alto.',
    d_which: 'Quale somiglia di più a quello che vedi sulla scheda?', d_inv: 'Colori invertiti', d_bgr: 'Rosso e blu scambiati', d_rot180: 'Capovolta', d_mirror: 'Specchiata',
    d_rot90: 'Ruotata di 90°', d_cut: 'Tagliata, spostata o con rumore', d_blank: 'Bianca, nera o solo rumore', d_fail: 'Non è stato possibile configurare il display. Puoi continuare: il logger funziona anche senza (headless).',
    d_none: 'Nessun display trovato: modalità headless. I controlli del display vengono saltati.',
    st_orient: 'Orientamento', o_q: 'Tieni la scheda come la userai (o come starà nel contenitore). Ruota l\'immagine finché la freccia "UP" punta verso l\'alto.',
    o_ok: 'Il verso è giusto', theme_q: 'Tema colori',
    bl_q: 'Lo schermo si è abbassato e poi riacceso?', t_hint: 'Tocca il bersaglio sullo schermo della scheda con un dito o un pennino.', t_waiting: 'In attesa del tocco',
    t_test: 'Ora tocca un punto qualsiasi della scheda: il puntino qui deve seguire il dito.', t_ok: 'Funziona', t_redo: 'Non è preciso, ricalibra',
    t_restart: 'Ricomincia', t_raw: 'Letture grezze del touch', t_far: 'Il tocco era troppo vicino a uno precedente. Tocca esattamente il bersaglio mostrato sulla scheda.',
    t_bad: 'I quattro tocchi non formano un rettangolo: probabilmente uno non era sul bersaglio. Ricominciamo.',
    led_q: 'Il LED sul retro si è acceso rosso, verde e blu, in quest\'ordine?', ldr_hint: 'Copri con un dito il piccolo sensore di luce accanto al display.',
    led_one: 'Il LED sul retro della scheda ora dovrebbe essere acceso di questo colore:', led_see: 'Lo vedo', led_nosee: 'Non lo vedo', led_blink: 'Fallo lampeggiare',
    led_r: 'rosso', led_g: 'verde', led_b: 'blu', led_res: 'Colori visti:',
    ldr_none: 'Il sensore di luce non c\'è', ldr_flat: 'La lettura non cambia: questa scheda potrebbe non avere il sensore di luce.', ldr_absent: 'Questa scheda non ha il sensore di luce: passo saltato.',
    ldr_ok: 'Il sensore di luce funziona.', sens_scan: 'Ricerca dei sensori sul connettore I2C…', sens_none: 'Nessun dispositivo I2C trovato. Controlla il cavo dei sensori (SDA su IO{sda}, SCL su IO{scl}, 3,3 V, GND), oppure continua senza sensori.',
    st_access: 'Accesso', acc_q: 'Come verrà usato il dispositivo? Tenendo premuto BOOT per 2 s, il display mostra i QR per raggiungerlo.',
    acc_field: 'Sul campo (chiuso)', acc_field_d: 'I QR danno solo la rete della scheda e l\'indirizzo della pagina; la password di amministrazione viene chiesta come al solito. Più sicuro dove altre persone possono raggiungere la scheda. Se dimentichi la password, si reimposta solo via USB con questo installer.',
    acc_lab: 'In laboratorio o a casa (aperto)', acc_lab_d: 'Sul display compare anche la password di amministrazione. Chi ha la scheda in mano ottiene l\'accesso completo in pochi secondi: comodo per te, la famiglia o un laboratorio; rischioso dove altri possono premere BOOT (potrebbero cambiare le impostazioni ed esportare le password salvate).',
    acc_change: 'Puoi cambiarlo in seguito nelle impostazioni del dispositivo.',
    wx_more: 'Altre reti Wi-Fi (facoltative): il dispositivo si collega alla più forte disponibile', wx_add: 'Aggiungi una rete',
    ap_net: 'Rete della scheda (AP)', admin_user: 'Utente di amministrazione', admin_pass: 'Password di amministrazione',
    sum_btn: 'Riepilogo da stampare / salvare in PDF', sum_wifi: 'Stampa la password del Wi-Fi',
    sum_wifi_confirm: 'Stampare la password del Wi-Fi sul riepilogo?\n\nChi vede o fotografa il foglio può entrare nella tua rete e raggiungere gli altri dispositivi collegati, e il foglio viaggia insieme al dispositivo. Conservalo in un luogo sicuro.',
    sum_title: 'Riepilogo del dispositivo', sum_warn: 'Questo foglio contiene password: conservalo in un luogo sicuro.',
    sum_dev: 'Dispositivo', sum_board: 'Scheda', sum_fw: 'Firmware', sum_date: 'Data', sum_net: 'Rete', sum_access: 'Accesso da BOOT',
    sum_qr_ap: 'Collegati alla rete della scheda', sum_qr_page: 'Apri la pagina della scheda', sum_sensors: 'Sensori trovati', sum_checks: 'Collaudo', sum_none: 'nessuno',
    sum_wifi_hidden: 'non stampata', sum_popup: 'Consenti le finestre pop-up per questa pagina per aprire il riepilogo.',
    pwr_title: 'Reimposta la password di amministrazione', pwr_go: 'Genera una nuova password', pwr_q: 'Verrà generata una nuova password di amministrazione. La vecchia smette di funzionare; impostazioni e dati restano.',
    pwr_done: 'Nuova password di amministrazione:', pwr_ap: 'Rete della scheda (AP):', pwr_fail: 'La scheda non ha risposto. Controlla il cavo e riprova.',
    pwr_old: 'Questo firmware non può generare una nuova password: quella attuale è:',
    st_board: 'Scheda', b_q: 'Quale scheda hai? Guarda il retro.',
    b_cyd28: 'ESP32-2432S028R ("CYD"). Retro: scritta "ESP32-2432S028R" su scheda gialla, connettori marcati CN1 (I2C), P3, P1, SPEAK. Micro-USB (a volte anche USB-C), piccolo sensore di luce accanto al display.',
    b_e32r28t: 'LCDWiki E32R28T / E32R28T-1. Retro: scritta "2.8\" LCD Display ESP32-32E 240x320 Resistance Touch" su scheda arancione, connettori marcati SPI, UART, BAT, SPEAKER e porta a 3 pin "3.3V IO35 GND". Solo USB-C, niente sensore di luce.',
    b_e32_note: 'Su questa scheda i sensori vanno sul connettore SPI: SDA su IO27, SCL su IO18, 3,3 V e GND dalla porta a 3 pin (3.3V, IO35, GND). La microSD non si può usare: il log resta solo nella memoria flash interna.',
    b_switch: 'Salvo e riavvio la scheda…', b_fail: 'La scheda non ha risposto dopo il riavvio. Scollega e ricollega il cavo USB, poi premi "Riprova".',
    log_est: 'Con queste impostazioni la memoria interna contiene circa {d} giorni di dati; i più vecchi vengono sovrascritti.',
    sens_unknown: 'Dispositivo sconosciuto', sens_use: 'Usa questi sensori', sens_rescan: 'Cerca di nuovo', sens_live: 'Valori in tempo reale. Prova facoltativa: alita sul sensore di umidità, scalda la termocoppia o copri il sensore di luce.',
    sens_changed: 'reagisce', p_title: 'Impostazioni consigliate', p_hint: 'In base ai sensori trovati. Puoi cambiare tutto anche dopo, dalla pagina web.',
    dev_name: 'Nome del dispositivo', sample_s: 'Campione ogni (s)', log_s: 'Log ogni (s)', ch_names: 'Nomi dei canali', apply: 'Applica',
    lang_q: 'Lingua del display e della pagina web del dispositivo', net_wifi: 'Collegalo al mio WiFi', net_ap: 'Nessuna rete: la scheda crea un suo WiFi (access point)',
    ssid: 'Nome della rete (SSID)', wpass: 'Password WiFi', static_ip: 'Indirizzo IP statico', ip: 'Indirizzo IP', gw: 'Gateway', mask: 'Maschera di sottorete', dns: 'DNS',
    connect: 'Connetti', net_trying: 'Connessione al WiFi… (fino a 20 s)', net_fail: 'Connessione non riuscita. Controlla nome e password.', net_ok: 'Connesso',
    done_title: 'Il tuo logger è pronto', open_page: 'Apri la pagina del dispositivo', open_hint: 'Oppure inquadra il QR code col telefono. Il computer deve essere sulla stessa rete (le reti ospiti spesso isolano i dispositivi).',
    ap_hint: 'Collegati a questo WiFi col telefono o col computer, poi apri', pw_note: 'Password del dispositivo (serve per cambiare le impostazioni):',
    report: 'Scarica il report della configurazione', results: 'Collaudo', r_ok: 'OK', r_fail: 'problema', r_skip: 'saltato', disconnect: 'Disconnetti',
    no_serial: 'Web Serial non è disponibile. Usa Chrome o Edge su un computer.',
    s3: 'Hai dimenticato la password di amministrazione?', pwr_btn: 'Reimposta la password via USB', pwr_d: 'Collega la scheda a questo computer con il cavo USB. Viene generata una nuova password di amministrazione; impostazioni e dati restano.',
    np_q: 'La scheda non compare nell\'elenco?',
    np_1: 'Usa un cavo USB dati: molti cavi servono solo a caricare. Se la scheda si accende ma l\'elenco resta vuoto, prova un altro cavo.',
    np_2: 'Windows: la scheda usa il chip USB CH340. Apri Impostazioni → Windows Update → Opzioni avanzate → Aggiornamenti facoltativi → Aggiornamenti driver, seleziona il driver "wch.cn" CH340 e installalo. Poi scollega e ricollega la scheda.',
    np_3: 'Se non compare, installa il driver CH340 dal produttore del chip (WCH, wch-ic.com) e riavvia il computer.',
    np_4: 'Su macOS e Linux di solito non serve nulla. Chiudi altri programmi che potrebbero usare la porta (monitor seriale di Arduino IDE, altre schede del browser).'
  }
};
let ul = (navigator.language || 'en').toLowerCase().startsWith('it') ? 'it' : 'en';
const u = k => (U[ul] && U[ul][k]) || U.en[k] || k;
const $ = id => document.getElementById(id);
const sleep = ms => new Promise(r => setTimeout(r, ms));
const esc = s => String(s ?? '').replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));

function applyU() {
  document.documentElement.lang = ul;
  document.querySelectorAll('[data-u]').forEach(e => { e.textContent = u(e.dataset.u); });
  document.querySelectorAll('[data-ul]').forEach(b => b.classList.toggle('on', b.dataset.ul === ul));
  if (cur >= 0) render();
}
document.querySelectorAll('[data-ul]').forEach(b => b.onclick = () => { ul = b.dataset.ul; applyU(); });

// ------------------------------------------------------------------ seriale
let port = null, writer = null, readerAbort = null, hw = null;
const listeners = new Set();

function slog(s) {
  const p = $('slog');
  p.textContent += s + '\n';
  if (p.textContent.length > 60000) p.textContent = p.textContent.slice(-40000);
  p.scrollTop = p.scrollHeight;
}

function dispatch(m) { for (const l of [...listeners]) l(m); }

async function readLoop() {
  const dec = new TextDecoderStream();
  readerAbort = new AbortController();
  port.readable.pipeTo(dec.writable, { signal: readerAbort.signal }).catch(() => {});
  const reader = dec.readable.getReader();
  let buf = '';
  try {
    for (;;) {
      const { value, done } = await reader.read();
      if (done) break;
      buf += value;
      let i;
      while ((i = buf.indexOf('\n')) >= 0) {
        const line = buf.slice(0, i).replace(/\r$/, '');
        buf = buf.slice(i + 1);
        slog(line);
        try {
          if (line.startsWith('@HW ')) { hw = JSON.parse(line.slice(4)); dispatch({ t: 'hw', d: hw }); }
          else if (line.startsWith('@EVT ')) { const d = JSON.parse(line.slice(5)); dispatch({ t: 'evt', d }); }
        } catch (e) { /* riga non JSON: solo log */ }
      }
    }
  } catch (e) { slog('[read] ' + e); }
}

async function send(obj) {
  const s = '@CMD ' + JSON.stringify(obj) + '\n';
  slog('> ' + s.trim().slice(0, 200));
  await writer.write(s);
}

function waitFor(pred, timeout = 5000) {
  return new Promise((res, rej) => {
    const l = m => { if (pred(m)) { listeners.delete(l); clearTimeout(to); res(m.d); } };
    const to = setTimeout(() => { listeners.delete(l); rej(new Error('timeout')); }, timeout);
    listeners.add(l);
  });
}
const evt = (name, extra) => m => m.t === 'evt' && m.d.evt === name && (!extra || extra(m.d));
async function cmd(obj, pred, timeout) {
  const p = waitFor(pred || evt('ack', d => d.cmd === obj.cmd), timeout);
  await send(obj);
  return p;
}

async function openPort() {
  if (!('serial' in navigator)) throw new Error(u('no_serial'));
  if (!port) {
    const ports = await navigator.serial.getPorts();
    port = ports.length === 1 ? ports[0] : await navigator.serial.requestPort();
  }
  if (!port.readable) await port.open({ baudRate: 115200, bufferSize: 65536 });
  const enc = new TextEncoderStream();
  enc.readable.pipeTo(port.writable).catch(() => {});
  writer = enc.writable.getWriter();
  readLoop();
}

async function resetBoard() {
  // EN basso e poi alto con IO0 alto: riavvio normale (non in bootloader)
  try {
    await port.setSignals({ dataTerminalReady: false, requestToSend: true });
    await sleep(120);
    await port.setSignals({ dataTerminalReady: false, requestToSend: false });
  } catch (e) { slog('[reset] ' + e); }
}

// ------------------------------------------------------------------ immagini di test (uguali a quelle del firmware)
function drawPattern(ctx, w, h) {
  ctx.fillStyle = '#000'; ctx.fillRect(0, 0, w, h);
  const bw = Math.floor(w / 3), top = 40, bh = h - 80;
  ctx.fillStyle = '#f00'; ctx.fillRect(0, top, bw, bh);
  ctx.fillStyle = '#0f0'; ctx.fillRect(bw, top, bw, bh);
  ctx.fillStyle = '#00f'; ctx.fillRect(2 * bw, top, w - 2 * bw, bh);
  ctx.strokeStyle = '#fff'; ctx.lineWidth = 1; ctx.strokeRect(0.5, 0.5, w - 1, h - 1);
  const corner = (x, y, col, n) => {
    ctx.fillStyle = col; ctx.fillRect(x, y, 34, 34);
    ctx.fillStyle = '#000'; ctx.font = 'bold 22px sans-serif'; ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
    ctx.fillText(n, x + 17, y + 18);
  };
  corner(1, 1, '#f00', '1'); corner(w - 35, 1, '#0f0', '2'); corner(w - 35, h - 35, '#00f', '3'); corner(1, h - 35, '#ff0', '4');
  ctx.strokeStyle = '#fff'; ctx.beginPath(); ctx.moveTo(w / 2 - 20, h / 2); ctx.lineTo(w / 2 + 20, h / 2);
  ctx.moveTo(w / 2, h / 2 - 20); ctx.lineTo(w / 2, h / 2 + 20); ctx.stroke();
  ctx.fillStyle = '#fff'; ctx.beginPath(); ctx.moveTo(w / 2, 6); ctx.lineTo(w / 2 - 12, 26); ctx.lineTo(w / 2 + 12, 26); ctx.fill();
  ctx.font = '13px sans-serif'; ctx.textBaseline = 'top'; ctx.fillText('UP', w / 2, 28);
}

function patternCanvas(w, h) {
  const c = document.createElement('canvas'); c.width = w; c.height = h;
  drawPattern(c.getContext('2d'), w, h);
  return c;
}

// varianti "cosa vedi?" generate dall'immagine giusta
function variant(kind, w, h) {
  const src = patternCanvas(w, h);
  const c = document.createElement('canvas');
  const x = c.getContext('2d');
  c.width = w; c.height = h;
  x.fillStyle = '#000'; x.fillRect(0, 0, w, h);
  switch (kind) {
    case 'inv': x.filter = 'invert(1)'; x.drawImage(src, 0, 0); break;
    case 'bgr': {
      x.drawImage(src, 0, 0);
      const d = x.getImageData(0, 0, w, h);
      for (let i = 0; i < d.data.length; i += 4) { const r = d.data[i]; d.data[i] = d.data[i + 2]; d.data[i + 2] = r; }
      x.putImageData(d, 0, 0); break;
    }
    case 'rot180': x.translate(w, h); x.rotate(Math.PI); x.drawImage(src, 0, 0); break;
    case 'mirror': x.translate(w, 0); x.scale(-1, 1); x.drawImage(src, 0, 0); break;
    case 'rot90': {
      const s = Math.min(w / h, h / w);
      x.translate(w / 2, h / 2); x.rotate(Math.PI / 2); x.scale(s, s); x.drawImage(src, -w / 2, -h / 2); break;
    }
    case 'cut': {
      x.drawImage(src, w * 0.22, h * 0.12);
      const d = x.getImageData(0, 0, Math.floor(w * 0.22), h);
      for (let i = 0; i < d.data.length; i += 4) { const v = Math.random() * 255; d.data[i] = v; d.data[i + 1] = Math.random() * 255; d.data[i + 2] = v; d.data[i + 3] = 255; }
      x.putImageData(d, 0, 0); break;
    }
    case 'blank': {
      const d = x.getImageData(0, 0, w, h);
      for (let i = 0; i < d.data.length; i += 4) { const v = Math.random() < 0.5 ? 255 : Math.random() * 90; d.data[i] = d.data[i + 1] = d.data[i + 2] = v; d.data[i + 3] = 255; }
      x.putImageData(d, 0, 0); break;
    }
  }
  return c;
}

// ------------------------------------------------------------------ passi
const results = {};
let steps = [], cur = -1, scanFound = [], channels = [], presets = [], langs = [], netInfo = null, finalPass = '';
let disp = { ctrl: 'ili9341', inv: 0, bgr: 0, rot: 1, w: 320, h: 240, tries: 0, ctrlSwitches: 0 };

const STEP_DEFS = [
  { id: 'connect', title: 'st_connect' },
  { id: 'board', title: 'st_board' },
  { id: 'display', title: 'st_display', needs: () => hw && hw.display },
  { id: 'orient', title: 'st_orient', needs: () => hw && hw.display && results.display !== 'fail' },
  { id: 'backlight', title: 'st_backlight', needs: () => hw && hw.display && results.display !== 'fail' },
  { id: 'touch', title: 'st_touch', needs: () => hw && hw.display && results.display !== 'fail' },
  { id: 'led', title: 'st_led' },
  { id: 'ldr', title: 'st_ldr', needs: () => !hw || hw.has_ldr !== false },
  { id: 'sensors', title: 'st_sensors' },
  { id: 'preset', title: 'st_preset' },
  { id: 'lang', title: 'st_lang' },
  { id: 'net', title: 'st_net' },
  { id: 'access', title: 'st_access' },
  { id: 'done', title: 'st_done' }
];

function progress() {
  $('prog').innerHTML = STEP_DEFS.map((s, i) => {
    const r = results[s.id];
    const cls = i === cur ? 'cur' : r === 'skip' ? 'skip' : r ? 'done' : '';
    return `<div class="${cls}" title="${esc(u(s.title))}"></div>`;
  }).join('');
}

function card(title, body, buttons = '') {
  $('step').innerHTML = `<div class="card"><h2>${esc(u(title))}</h2>${body}<div class="btns">${buttons}</div></div>`;
}
const btn = (id, label, sec) => `<button class="btn${sec ? ' sec' : ''}" id="${id}">${esc(u(label))}</button>`;
function on(id, fn) { const e = $(id); if (e) e.onclick = fn; }

function goto(i) {
  listeners.clear();
  if (i >= STEP_DEFS.length) return;
  const d = STEP_DEFS[i];
  if (d.needs && !d.needs()) { if (!results[d.id]) results[d.id] = 'skip'; return goto(i + 1); }
  cur = i; progress(); render();
}
function next(res) { if (res) results[STEP_DEFS[cur].id] = res; goto(cur + 1); }
function skipBtn() { return btn('skip', 'skip', true); }
function bindSkip() { on('skip', () => next('skip')); }

function render() {
  const id = STEP_DEFS[cur].id;
  ({ connect: stConnect, board: stBoard, display: stDisplay, orient: stOrient, backlight: stBacklight, touch: stTouch, led: stLed, ldr: stLdr,
     sensors: stSensors, preset: stPreset, lang: stLang, net: stNet, access: stAccess, done: stDone })[id]();
}

// --- connessione
async function stConnect() {
  card('st_connect', `<p>${esc(u('connecting'))}</p>`);
  try {
    if (!writer) await openPort();
    const got = waitFor(m => m.t === 'hw', 10000);
    await resetBoard();
    setTimeout(() => send({ cmd: 'hw' }).catch(() => {}), 2500);
    await got;
    await send({ cmd: 'time', epoch: Math.floor(Date.now() / 1000) });
    if (hw.display) {
      disp.ctrl = hw.display.ctrl.toLowerCase(); disp.inv = hw.display.inv; disp.bgr = hw.display.bgr; disp.rot = hw.display.rot;
      disp.w = hw.display.w; disp.h = hw.display.h;
    }
    $('ver').textContent = `${hw.product} ${hw.fw}`;
    const d = hw.display ? `${hw.display.ctrl} ${hw.display.w}×${hw.display.h} (${hw.display.method})` : '—';
    card('found_board', `<table>
      <tr><td>Chip</td><td>${esc(hw.chip)} rev ${esc(hw.rev)}, flash ${esc(hw.flash_mb)} MB${hw.psram ? ', PSRAM' : ''}</td></tr>
      <tr><td>${esc(u('st_display'))}</td><td>${esc(d)}</td></tr>
      <tr><td>${esc(u('st_touch'))}</td><td>${esc(hw.touch || '—')}</td></tr>
      <tr><td>I2C</td><td>SDA ${hw.i2c.sda}, SCL ${hw.i2c.scl}, ${hw.i2c.khz} kHz</td></tr>
      <tr><td>Firmware</td><td>${esc(hw.product)} ${esc(hw.fw)} · ID ${esc(hw.id)}</td></tr></table>`, btn('go', 'next'));
    on('go', () => next('ok'));
  } catch (e) {
    const help = ['np_1', 'np_2', 'np_3', 'np_4'].map(k => `<li>${esc(u(k))}</li>`).join('');
    card('st_connect', `<p class="bad">${esc(e.message === 'timeout' ? u('no_hw') : e.message)}</p><p class="mut"><b>${esc(u('np_q'))}</b></p><ol class="mut">${help}</ol>`, btn('re', 'retry'));
    on('re', async () => { try { if (port) { readerAbort && readerAbort.abort(); writer && writer.releaseLock(); await port.close(); } } catch (x) {} writer = null; stConnect(); });
  }
}

// --- scheda: il profilo dei pin non si puo' riconoscere con certezza, lo sceglie l'utente
async function stBoard() {
  const list = (hw.boards && hw.boards.length) ? hw.boards : ['cyd28'];
  let sel = hw.board || 'cyd28';
  const draw = () => {
    card('st_board', `<p><b>${esc(u('b_q'))}</b></p>
      <div id="bl">${list.map(b => `<div class="preset${b === sel ? ' on' : ''}" data-b="${esc(b)}">${esc(u('b_' + b))}</div>`).join('')}</div>
      ${sel === 'e32r28t' ? `<p class="mut">${esc(u('b_e32_note'))}</p>` : ''}`, btn('go', 'next'));
    document.querySelectorAll('[data-b]').forEach(e => e.onclick = () => { sel = e.dataset.b; draw(); });
    on('go', async () => {
      if (sel === hw.board || !hw.boards) return next('ok');
      card('st_board', `<p>${esc(u('b_switch'))}</p>`);
      try {
        await cmd({ cmd: 'config_set', cfg: { hw: { board: sel } } });
        const got = waitFor(m => m.t === 'hw' && m.d.board === sel, 15000);
        await send({ cmd: 'reboot' });
        setTimeout(() => send({ cmd: 'hw' }).catch(() => {}), 4000);
        await got;
        next('ok');
      } catch (e) {
        card('st_board', `<p class="bad">${esc(u('b_fail'))}</p>`, btn('re', 'retry'));
        on('re', async () => { try { const g = waitFor(m => m.t === 'hw', 8000); await send({ cmd: 'hw' }); await g; } catch (x) {} stBoard(); });
      }
    });
  };
  draw();
}

// --- display
async function showPattern() {
  const a = await cmd({ cmd: 'pattern', p: 'corners' });
  if (a.w) { disp.w = a.w; disp.h = a.h; }
}
async function stDisplay() {
  await showPattern();
  const c = patternCanvas(disp.w, disp.h); c.className = 'scr';
  card('st_display', `<p><b>${esc(u('d_q'))}</b></p><p class="mut">${esc(u('d_hint'))}</p><div id="exp"></div>`,
    btn('dy', 'yes') + btn('dn', 'no', true) + skipBtn());
  $('exp').appendChild(c);
  on('dy', async () => {
    await cmd({ cmd: 'config_set', cfg: { display: { ctrl: disp.ctrl, inv: disp.inv, bgr: disp.bgr, rot: disp.rot, verified: true } } });
    next('ok');
  });
  on('dn', () => displayWhich());
  bindSkip();
}
function displayWhich() {
  const kinds = ['inv', 'bgr', 'rot180', 'mirror', 'rot90', 'cut', 'blank'];
  card('st_display', `<p><b>${esc(u('d_which'))}</b></p><div class="opts" id="opts"></div>`, btn('bk', 'back', true));
  const box = $('opts');
  kinds.forEach(k => {
    const o = document.createElement('div'); o.className = 'opt';
    o.appendChild(variant(k, disp.w, disp.h));
    o.appendChild(document.createTextNode(u('d_' + k)));
    o.onclick = () => fixDisplay(k);
    box.appendChild(o);
  });
  on('bk', () => stDisplay());
}
async function fixDisplay(k) {
  disp.tries++;
  if (k === 'inv') disp.inv ^= 1;
  if (k === 'bgr') disp.bgr ^= 1;
  if (k === 'rot180') disp.rot = (disp.rot & 4) | ((disp.rot + 2) & 3);
  if (k === 'mirror') disp.rot ^= 4;
  if (k === 'rot90') disp.rot = (disp.rot & 4) | ((disp.rot + 1) & 3);
  if (k === 'cut' || k === 'blank') { disp.ctrl = disp.ctrl === 'ili9341' ? 'st7789' : 'ili9341'; disp.ctrlSwitches++; }
  if (disp.tries > 8 || disp.ctrlSwitches > 2) {
    card('st_display', `<p class="bad">${esc(u('d_fail'))}</p>`, btn('go', 'next'));
    on('go', () => next('fail'));
    return;
  }
  await cmd({ cmd: 'display', ctrl: disp.ctrl, inv: disp.inv, bgr: disp.bgr, rot: disp.rot }, null, 8000);
  stDisplay();
}

// --- orientamento: 0/90/180/270 gradi rispetto all'orizzontale di default (rotazione LovyanGFX 1)
async function stOrient() {
  const deg = ((disp.rot - 1) & 3) * 90;
  const b = [0, 90, 180, 270].map(d => `<button class="btn${d === deg ? '' : ' sec'}" data-deg="${d}">${d}°</button>`).join('');
  card('st_orient', `<p>${esc(u('o_q'))}</p><div class="btns">${b}</div>`, btn('ok', 'o_ok') + skipBtn());
  document.querySelectorAll('[data-deg]').forEach(e => e.onclick = async () => {
    disp.rot = (disp.rot & 4) | (((+e.dataset.deg / 90) + 1) & 3);
    await cmd({ cmd: 'display', ctrl: disp.ctrl, inv: disp.inv, bgr: disp.bgr, rot: disp.rot }, null, 8000);
    await showPattern();
    stOrient();
  });
  on('ok', async () => { await cmd({ cmd: 'config_set', cfg: { display: { rot: disp.rot } } }); next('ok'); });
  on('skip', () => next('skip'));
}

// --- retroilluminazione
async function stBacklight() {
  card('st_backlight', `<p><b>${esc(u('bl_q'))}</b></p>`, btn('by', 'yes') + btn('bn', 'no', true) + btn('br', 'retry', true));
  const run = () => cmd({ cmd: 'backlight' }, null, 6000).catch(() => {});
  run();
  on('by', () => next('ok')); on('bn', () => next('fail')); on('br', run);
}

// --- touch: calibrazione a 4 punti e prova libera.
// Ogni tocco viene controllato; la calibrazione si salva solo dopo che la prova libera e' confermata.
async function stTouch() {
  const m = 20, W = disp.w, H = disp.h;
  const targets = [[m, m], [W - m, m], [W - m, H - m], [m, H - m]];
  let raw = [], aborted = false;
  const quit = async res => {
    aborted = true; listeners.clear();
    await send({ cmd: 'touch', on: false }); await send({ cmd: 'pattern', p: 'none' }); next(res);
  };
  // una calibrazione rimasta in memoria non deve influire: si riparte da zero
  await cmd({ cmd: 'config_set', cfg: { touch: { ok: false } } });
  await cmd({ cmd: 'touch', on: true });
  let warn = '', lastTapMs = 0, lastBad = null;
  for (let i = 0; i < targets.length; i++) {
    const diag = raw.length || lastBad ? `<p class="mut" style="font-size:.85em">${esc(u('t_raw'))}: ${raw.map((p, k) => `${k + 1}: ${p.x},${p.y}`).join(' · ')}${lastBad ? ` · ✗ ${lastBad.x},${lastBad.y}` : ''}</p>` : '';
    card('st_touch', `<p>${esc(u('t_hint'))}</p><p class="big">${i + 1} / 4</p>${warn ? `<p class="bad">${esc(warn)}</p>` : ''}<p class="mut">${esc(u('t_waiting'))}…</p>${diag}`,
      btn('trs', 't_restart', true) + skipBtn());
    warn = '';
    let restart = false;
    on('skip', () => quit('skip'));
    on('trs', () => { restart = true; listeners.clear(); stTouch(); });
    await cmd({ cmd: 'pattern', p: 'target', x: targets[i][0], y: targets[i][1] });
    let t;
    // un rimbalzo del tocco precedente (stesso punto, subito dopo) si ignora in silenzio
    for (;;) {
      try { t = await waitFor(evt('touch'), 60000); } catch (e) { if (!aborted && !restart) quit('skip'); return; }
      if (aborted || restart) return;
      const prev = raw[raw.length - 1];
      if (prev && Date.now() - lastTapMs < 1500 && Math.hypot(prev.x - t.x, prev.y - t.y) < 400) continue;
      break;
    }
    // ogni bersaglio e' lontano dagli altri: un tocco vicino a uno precedente e' sicuramente sbagliato
    if (raw.some(p => Math.hypot(p.x - t.x, p.y - t.y) < 400)) { warn = u('t_far'); lastBad = t; lastTapMs = Date.now(); i--; continue; }
    raw.push(t); lastBad = null; lastTapMs = Date.now();
  }
  // i quattro punti devono formare un rettangolo: lati 0-1 e 3-2 lungo un asse, 0-3 e 1-2 lungo l'altro, con lo stesso verso
  const d = (a, b) => ({ x: raw[b].x - raw[a].x, y: raw[b].y - raw[a].y });
  const top = d(0, 1), bot = d(3, 2), lef = d(0, 3), rig = d(1, 2);
  const swap = Math.abs(top.y) > Math.abs(top.x);
  const main = v => swap ? v.y : v.x, cross = v => swap ? v.x : v.y;
  const okRect =
    Math.abs(main(top)) > 3 * Math.abs(cross(top)) && Math.abs(main(bot)) > 3 * Math.abs(cross(bot)) &&
    Math.abs(cross(lef)) > 3 * Math.abs(main(lef)) && Math.abs(cross(rig)) > 3 * Math.abs(main(rig)) &&
    Math.sign(main(top)) === Math.sign(main(bot)) && Math.sign(cross(lef)) === Math.sign(cross(rig)) &&
    Math.abs(main(top)) > 800 && Math.abs(cross(lef)) > 800;
  if (!okRect) {
    card('st_touch', `<p class="bad">${esc(u('t_bad'))}</p>`, btn('trs', 't_restart') + skipBtn());
    on('trs', () => stTouch()); on('skip', () => quit('skip'));
    return;
  }
  const lin = (rA, rB, sA, sB, size) => { const b = (rB - rA) / (sB - sA); const a = rA - b * sA; return [Math.round(a), Math.round(a + b * (size - 1))]; };
  const avg = (p, q, k) => (raw[p][k] + raw[q][k]) / 2;
  let x0, x1, y0, y1;
  if (!swap) {
    [x0, x1] = lin(avg(0, 3, 'x'), avg(1, 2, 'x'), m, W - m, W);
    [y0, y1] = lin(avg(0, 1, 'y'), avg(3, 2, 'y'), m, H - m, H);
  } else {
    [y0, y1] = lin(avg(0, 3, 'y'), avg(1, 2, 'y'), m, W - m, W);
    [x0, x1] = lin(avg(0, 1, 'x'), avg(3, 2, 'x'), m, H - m, H);
  }
  // prova libera: le coordinate le calcola la pagina con la calibrazione nuova (stessa formula del firmware)
  const toScreen = (rx, ry) => {
    let fx = (rx - x0) / (x1 - x0), fy = (ry - y0) / (y1 - y0);
    if (swap) [fx, fy] = [fy, fx];
    return [fx * (W - 1), fy * (H - 1)];
  };
  await cmd({ cmd: 'pattern', p: 'black' });
  const c = document.createElement('canvas'); c.width = W; c.height = H; c.className = 'scr';
  const x = c.getContext('2d'); x.fillStyle = '#000'; x.fillRect(0, 0, W, H);
  card('st_touch', `<p>${esc(u('t_test'))}</p><div id="tc"></div>`, btn('ty', 't_ok') + btn('tr', 't_redo', true) + skipBtn());
  $('tc').appendChild(c);
  const l = m2 => {
    if (m2.t === 'evt' && m2.d.evt === 'touch') {
      const [sx, sy] = toScreen(m2.d.x, m2.d.y);
      x.fillStyle = 'rgba(0,0,0,.25)'; x.fillRect(0, 0, W, H);
      x.fillStyle = '#f0a030'; x.beginPath(); x.arc(sx, sy, 7, 0, 7); x.fill();
    }
  };
  listeners.add(l);
  on('ty', async () => {
    listeners.delete(l);
    await cmd({ cmd: 'config_set', cfg: { touch: { x0, x1, y0, y1, swap, ok: true, rot: disp.rot } } });
    await send({ cmd: 'touch', on: false }); await send({ cmd: 'pattern', p: 'none' }); next('ok');
  });
  on('tr', () => { listeners.delete(l); stTouch(); });
  on('skip', () => quit('skip'));
}

// --- LED RGB: un colore alla volta, si salva quali colori si vedono
const extra = {};
async function stLed() {
  const cols = ['r', 'g', 'b'], css = { r: '#e33', g: '#3c3', b: '#36f' };
  let mask = 0, k = 0;
  const ask = async () => {
    if (k >= cols.length) {
      await send({ cmd: 'led', c: 'off' });
      extra.led_ok = mask;
      try { await cmd({ cmd: 'config_set', cfg: { hw: { led_ok: mask } } }); } catch (e) {}
      return next(mask === 7 ? 'ok' : 'fail');
    }
    const c = cols[k];
    await send({ cmd: 'led', c });
    const seen = cols.slice(0, k).map(x => `${u('led_' + x)} ${mask & (1 << cols.indexOf(x)) ? '✓' : '✗'}`).join(' · ');
    card('st_led', `<p>${esc(u('led_one'))}</p><p class="big"><span style="color:${css[c]}">●</span> ${esc(u('led_' + c))}</p>${seen ? `<p class="mut">${esc(u('led_res'))} ${esc(seen)}</p>` : ''}`,
      btn('ly', 'led_see') + btn('ln', 'led_nosee', true) + btn('lb', 'led_blink', true) + skipBtn());
    on('ly', () => { mask |= 1 << k; k++; ask(); });
    on('ln', () => { k++; ask(); });
    on('lb', async () => { for (let i = 0; i < 4; i++) { await send({ cmd: 'led', c: 'off' }); await sleep(300); await send({ cmd: 'led', c }); await sleep(300); } });
    on('skip', async () => { await send({ cmd: 'led', c: 'off' }); next('skip'); });
  };
  ask();
}

// --- sensore di luce
async function stLdr() {
  card('st_ldr', `<p>${esc(u('ldr_hint'))}</p><div class="meter"><div id="lm" style="width:0"></div></div><p id="lres" class="mut"></p>`, btn('lno', 'ldr_none', true) + skipBtn());
  const vals = [];
  let base = 0, done = false;
  const l = m => {
    if (!(m.t === 'evt' && m.d.evt === 'ldr') || done) return;
    const v = m.d.v;
    if (v < 0) { done = true; listeners.delete(l); send({ cmd: 'ldr', on: false }); $('lres').textContent = u('ldr_absent'); return; }
    vals.push(v);
    // circa 3 s di letture tutte uguali o ferme a un estremo: probabilmente il sensore non c'e'
    if (vals.length === 15) {
      const mx = Math.max(...vals), mn = Math.min(...vals);
      if (mx - mn < 12 || mx < 30 || mn > 4065) $('lres').innerHTML = `<span class="bad">${esc(u('ldr_flat'))}</span>`;
    }
    const lm = $('lm'); if (lm) lm.style.width = Math.min(100, v / 40.95) + '%';
    if (vals.length === 6) base = vals.slice(1).reduce((a, b) => a + b, 0) / 5;
    if (base > 80 && v < base * 0.6) {
      done = true; listeners.delete(l); send({ cmd: 'ldr', on: false });
      $('lres').innerHTML = `<span class="ok">✓ ${esc(u('ldr_ok'))}</span>`;
      $('step').querySelector('.btns').innerHTML = btn('go', 'next');
      on('go', () => next('ok'));
    }
  };
  listeners.add(l);
  await send({ cmd: 'ldr', on: true });
  on('skip', async () => { listeners.delete(l); await send({ cmd: 'ldr', on: false }); next('skip'); });
  on('lno', async () => {
    listeners.delete(l); await send({ cmd: 'ldr', on: false });
    extra.ldr_ok = false;
    try { await cmd({ cmd: 'config_set', cfg: { hw: { ldr_ok: false } } }); } catch (e) {}
    next('skip');
  });
}

// --- sensori I2C
const KIND = ['th', 'tc', 'light', 'power', 'adc'];
async function stSensors() {
  card('st_sensors', `<p>${esc(u('sens_scan'))}</p>`);
  let r;
  try { r = await cmd({ cmd: 'scan' }, evt('scan'), 15000); } catch (e) { r = { found: [] }; }
  scanFound = r.found;
  const known = scanFound.filter(f => f.model);
  const rows = scanFound.map(f => `<tr><td>0x${f.addr.toString(16).padStart(2, '0')}</td><td>${f.model ? `<b>${esc(f.model)}</b>` : `<span class="mut">${esc(u('sens_unknown'))}</span>`}</td><td class="mut">${esc(f.desc || '')}</td></tr>`).join('');
  card('st_sensors', scanFound.length ? `<table>${rows}</table>` : `<p class="bad">${esc(u('sens_none').replace('{sda}', hw.i2c.sda).replace('{scl}', hw.i2c.scl))}</p>`,
    (known.length ? btn('use', 'sens_use') : '') + btn('rs', 'sens_rescan', true) + btn('nx', 'next', true));
  on('rs', stSensors);
  on('nx', () => next(known.length ? 'ok' : 'skip'));
  on('use', async () => {
    const ch = await cmd({ cmd: 'sensors', sensors: known.map(f => ({ model: f.model, addr: f.addr })), auto: false }, evt('channels'), 10000);
    channels = ch.ch;
    sensorsLive();
  });
}
async function sensorsLive() {
  const first = {};
  card('st_sensors', `<p class="mut">${esc(u('sens_live'))}</p><table id="lv"></table>`, btn('go', 'next'));
  const l = m => {
    if (!(m.t === 'evt' && m.d.evt === 'live')) return;
    const tb = $('lv'); if (!tb) return;
    tb.innerHTML = m.d.ch.map(c => {
      const v = c.v === null ? null : parseFloat(c.v);
      if (v !== null && first[c.id] === undefined) first[c.id] = v;
      const f = first[c.id];
      const th = c.unit === '%' ? 3 : c.unit === 'C' ? 1 : c.unit === 'lx' ? Math.max(5, Math.abs(f) * 0.3) : Infinity;
      const ch = v !== null && f !== undefined && Math.abs(v - f) >= th;
      return `<tr><td>${esc(c.name)}</td><td class="big" style="font-size:1.2em">${v === null ? '--' : esc(c.v)} <span class="mut">${esc(c.unit)}</span></td><td>${ch ? `<span class="ok">✓ ${esc(u('sens_changed'))}</span>` : ''}</td></tr>`;
    }).join('');
  };
  listeners.add(l);
  await send({ cmd: 'live', on: true });
  on('go', async () => { listeners.delete(l); await send({ cmd: 'live', on: false }); next('ok'); });
}

// --- impostazioni consigliate
async function stPreset() {
  if (!presets.length) presets = await (await fetch('presets.json')).json();
  const kinds = new Set(scanFound.filter(f => f.model).map(f => KIND[f.kind]));
  let best = presets[presets.length - 1], bestScore = 0;
  presets.forEach(p => { const s = p.match.filter(k => kinds.has(k)).length; if (s > bestScore) { bestScore = s; best = p; } });
  let sel = best, theme = (hw && hw.theme) || 'prezioso';
  const THEMES = [['prezioso', 'Prezioso'], ['ambra', 'Ambra'], ['platino', 'Platino'], ['rame', 'Rame'], ['mono', ul === 'it' ? 'Monocromo' : 'Mono']];
  const L = p => p.name[ul] || p.name.en, D = p => p.desc[ul] || p.desc.en;
  const draw = () => {
    card('p_title', `<p class="mut">${esc(u('p_hint'))}</p>
      <div id="pl">${presets.map(p => `<div class="preset${p === sel ? ' on' : ''}" data-id="${p.id}"><b>${esc(L(p))}</b><br><span class="mut">${esc(D(p))}</span></div>`).join('')}</div>
      <div class="row"><div><label>${esc(u('dev_name'))}</label><input id="pn" value="${esc(hw.name)}"></div><div></div>
      <div><label>${esc(u('sample_s'))}</label><input id="ps" type="number" min="1" value="${sel.sample_s}"></div>
      <div><label>${esc(u('log_s'))}</label><input id="pg" type="number" min="1" value="${sel.log_s}"></div>
      <div><label>${esc(u('theme_q'))}</label><select id="pt">${THEMES.map(t => `<option value="${t[0]}"${t[0] === theme ? ' selected' : ''}>${t[1]}</option>`).join('')}</select></div></div>
      <p class="mut" id="lest"></p>
      ${channels.length ? `<label>${esc(u('ch_names'))}</label><table>${channels.map(c => `<tr><td class="mut">${esc(c.id)}</td><td><input data-ch="${esc(c.id)}" placeholder="${esc(c.name)}"></td></tr>`).join('')}</table>` : ''}`,
      btn('ap', 'apply') + skipBtn());
    document.querySelectorAll('.preset').forEach(e => e.onclick = () => { theme = $('pt').value; sel = presets.find(p => p.id === e.dataset.id); draw(); });
    // stima della durata del log nella flash: il file ruota al 45% e si tiene anche il precedente
    const est = () => {
      const e = $('lest'); if (!e || !hw.fs_kb) return;
      const line = 22 + 8 * Math.max(1, channels.length), logS = +$('pg').value || sel.log_s;
      const days = hw.fs_kb * 1024 * 0.9 / line * logS / 86400;
      e.textContent = u('log_est').replace('{d}', days >= 10 ? Math.round(days) : days.toFixed(1));
    };
    $('pg').oninput = est; est();
    on('ap', async () => {
      const ch = {};
      document.querySelectorAll('[data-ch]').forEach(i => { if (i.value.trim()) ch[i.dataset.ch] = { name: i.value.trim() }; });
      const cfg = { name: $('pn').value.trim() || hw.name, sample_s: +$('ps').value || sel.sample_s, log_s: +$('pg').value || sel.log_s, display: { page_s: sel.page_s }, theme: $('pt').value };
      if (Object.keys(ch).length) cfg.ch = ch;
      await cmd({ cmd: 'config_set', cfg });
      hw.name = cfg.name;
      next('ok');
    });
    bindSkip();
  };
  draw();
}

// --- lingua
async function stLang() {
  if (!langs.length) langs = await (await fetch('lang/index.json')).json();
  card('st_lang', `<label>${esc(u('lang_q'))}</label><select id="ls">${langs.map(l => `<option value="${l.code}"${l.code === ul ? ' selected' : ''}>${esc(l.name)}</option>`).join('')}</select>`, btn('go', 'apply') + skipBtn());
  on('go', async () => {
    const l = langs.find(x => x.code === $('ls').value);
    if (!l.file) await cmd({ cmd: 'lang_reset' });
    else { const j = await (await fetch(l.file)).json(); await cmd({ cmd: 'lang_set', lang: j }, null, 10000); }
    next('ok');
  });
  bindSkip();
}

// --- rete
function stNet() {
  card('st_net', `
    <label><input type="radio" name="nm" value="wifi" checked> ${esc(u('net_wifi'))}</label>
    <label><input type="radio" name="nm" value="ap"> ${esc(u('net_ap'))}</label>
    <div id="wf"><div class="row"><div><label>${esc(u('ssid'))}</label><input id="ws" autocomplete="off"></div>
      <div><label>${esc(u('wpass'))}</label><input id="wp" type="password" autocomplete="new-password"></div></div>
      <label><input type="checkbox" id="wst"> ${esc(u('static_ip'))}</label>
      <div class="row" id="wsi" hidden><div><label>${esc(u('ip'))}</label><input id="wi"></div><div><label>${esc(u('gw'))}</label><input id="wg"></div>
      <div><label>${esc(u('mask'))}</label><input id="wm" value="255.255.255.0"></div><div><label>${esc(u('dns'))}</label><input id="wd"></div></div>
      <p class="mut">${esc(u('wx_more'))}</p><div id="wx"></div><button class="btn sec" id="wxa">${esc(u('wx_add'))}</button></div>
    <p id="wr"></p>`, btn('go', 'connect') + skipBtn());
  const addX = () => {
    if ($('wx').children.length >= 3) return;
    const d = document.createElement('div'); d.className = 'row wxr';
    d.innerHTML = `<div><label>${esc(u('ssid'))}</label><input class="wxs" autocomplete="off"></div><div><label>${esc(u('wpass'))}</label><input class="wxp" type="password" autocomplete="new-password"></div>`;
    $('wx').appendChild(d);
    if ($('wx').children.length >= 3) $('wxa').hidden = true;
  };
  $('wxa').onclick = addX;
  document.querySelectorAll('[name=nm]').forEach(r => r.onchange = () => { $('wf').hidden = r.value === 'ap' && r.checked; });
  $('wst').onchange = () => { $('wsi').hidden = !$('wst').checked; };
  on('go', async () => {
    const mode = document.querySelector('[name=nm]:checked').value;
    if (mode === 'ap') {
      const a = await cmd({ cmd: 'ap' });
      netInfo = { mode: 'ap', ap: a.ap, pass: a.ap_pass || a.pass };
      return next('ok');
    }
    $('wr').innerHTML = `<span class="mut">${esc(u('net_trying'))}</span>`;
    $('go').disabled = true;
    const c = { cmd: 'wifi', ssid: $('ws').value, pass: $('wp').value };
    if ($('wst').checked) Object.assign(c, { static: true, ip: $('wi').value, gw: $('wg').value, mask: $('wm').value, dns: $('wd').value });
    try {
      const r = await cmd(c, evt('wifi'), 30000);
      if (r.ok) {
        netInfo = Object.assign({ mode: 'sta', ssid: c.ssid }, r);
        wifiCreds = { ssid: c.ssid, pass: c.pass };
        const extra = [...document.querySelectorAll('.wxr')].map(e => ({ ssid: e.querySelector('.wxs').value.trim(), pass: e.querySelector('.wxp').value })).filter(n => n.ssid);
        if (extra.length) { try { await cmd({ cmd: 'config_set', cfg: { wifi: { extra } } }); netInfo.extra = extra.map(n => n.ssid); } catch (e) {} }
        $('wr').innerHTML = `<span class="ok">✓ ${esc(u('net_ok'))}: ${esc(r.ip)}</span>`; await sleep(800); next('ok');
      }
      else { $('wr').innerHTML = `<span class="bad">${esc(u('net_fail'))}</span>`; $('go').disabled = false; }
    } catch (e) { $('wr').innerHTML = `<span class="bad">${esc(u('net_fail'))}</span>`; $('go').disabled = false; }
  });
  bindSkip();
}

// --- accesso dal tasto BOOT: campo (chiuso, predefinito) o laboratorio (aperto)
let accessOpen = false, wifiCreds = null, apInfo = null;
function stAccess() {
  let open = accessOpen;
  const draw = () => {
    card('st_access', `<p><b>${esc(u('acc_q'))}</b></p>
      <div class="preset${!open ? ' on' : ''}" data-a="0"><b>${esc(u('acc_field'))}</b><br><span class="mut">${esc(u('acc_field_d'))}</span></div>
      <div class="preset${open ? ' on' : ''}" data-a="1"><b>${esc(u('acc_lab'))}</b><br><span class="mut">${esc(u('acc_lab_d'))}</span></div>
      <p class="mut">${esc(u('acc_change'))}</p>`, btn('go', 'next'));
    document.querySelectorAll('[data-a]').forEach(e => e.onclick = () => { open = e.dataset.a === '1'; draw(); });
    on('go', async () => {
      accessOpen = open;
      try { await cmd({ cmd: 'config_set', cfg: { access: { qr_open: open } } }); } catch (e) {}
      next('ok');
    });
  };
  draw();
}

// --- fine
function qrImg(text) {
  if (typeof qrcode === 'undefined') return '';
  const q = qrcode(0, 'M'); q.addData(text); q.make();
  return q.createImgTag(5, 0);
}
// --- riepilogo da stampare: costruito nella pagina, niente viene inviato a nessuno
function printSummary(withWifi) {
  const qrBig = t => { if (typeof qrcode === 'undefined') return ''; const q = qrcode(0, 'M'); q.addData(t); q.make(); return q.createSvgTag({ cellSize: 4, margin: 2 }); };
  const wesc = v => String(v || '').replace(/([\\;,:"])/g, '\\$1');
  const row = (k, v) => `<tr><th>${esc(k)}</th><td>${v}</td></tr>`;
  const b = x => `<b>${esc(x)}</b>`;
  const date = new Date().toLocaleString(ul === 'it' ? 'it-IT' : 'en-GB');
  let netRows = '';
  if (netInfo && netInfo.mode === 'sta') {
    netRows += row('WiFi', b(netInfo.ssid || '') + (withWifi && wifiCreds ? ` · ${esc(u('wpass'))}: ${b(wifiCreds.pass)}` : ` · ${esc(u('wpass'))}: <i>${esc(u('sum_wifi_hidden'))}</i>`));
    if (netInfo.extra && netInfo.extra.length) netRows += row('WiFi +', esc(netInfo.extra.join(', ')));
    netRows += row('IP', b(netInfo.ip) + ` · http://${esc(netInfo.host)}.local/`);
  }
  if (apInfo && apInfo.pass) netRows += row(u('ap_net'), b(apInfo.ap) + ` · ${esc(u('wpass'))}: ${b(apInfo.pass)}`);
  const qrs = [];
  if (apInfo && apInfo.pass) qrs.push([u('sum_qr_ap'), `WIFI:T:WPA;S:${wesc(apInfo.ap)};P:${wesc(apInfo.pass)};;`, apInfo.ap]);
  const pageUrl = netInfo && netInfo.mode === 'sta' ? `http://${netInfo.ip}/` : 'http://192.168.4.1/';
  qrs.push([u('sum_qr_page'), pageUrl, pageUrl]);
  const checks = STEP_DEFS.filter(s => !['done', 'connect'].includes(s.id))
    .map(s => `${esc(u(s.title))}: ${esc(u('r_' + (results[s.id] || 'skip')))}`).join(' · ');
  const sens = (scanFound && scanFound.length) ? esc(scanFound.map(x => `${x.model || '?'} (0x${Number(x.addr).toString(16).padStart(2, '0')})`).join(', ')) : esc(u('sum_none'));
  const html = `<!DOCTYPE html><html lang="${ul}"><head><meta charset="utf-8"><title>${esc(hw.name || 'Sensorium')} – ${esc(u('sum_title'))}</title>
<style>
 @page{size:A4;margin:16mm}
 body{font-family:system-ui,-apple-system,"Segoe UI",Roboto,Arial,sans-serif;color:#111;margin:0;font-size:11pt}
 header{display:flex;align-items:center;gap:14px;border-bottom:2px solid #111;padding-bottom:10px;margin-bottom:12px}
 header img{height:46px;filter:brightness(0)}
 h1{font-size:18pt;margin:0} .sub{color:#444;font-size:10pt}
 .warn{border:2px solid #111;padding:8px 12px;font-weight:700;margin:10px 0 14px}
 table{border-collapse:collapse;width:100%;margin-bottom:12px} th,td{text-align:left;padding:5px 6px;border-bottom:1px solid #bbb;vertical-align:top} th{width:34%;font-weight:600;color:#333}
 .qrs{display:flex;gap:24px;flex-wrap:wrap;margin:6px 0 12px} .qr{text-align:center;font-size:10pt;max-width:230px} .qr svg{width:180px;height:180px}
 h2{font-size:12pt;margin:14px 0 6px} .mut{color:#444;font-size:9.5pt}
 @media screen{body{max-width:190mm;margin:20px auto;padding:0 12px}}
</style></head><body>
<header><img src="${new URL('logo.svg', location.href)}" alt="Sensorium"><div><h1>${esc(hw.name || 'Sensorium')}</h1><div class="sub">Sensorium · ${esc(u('sum_title'))} · ${esc(date)}</div></div></header>
<div class="warn">⚠ ${esc(u('sum_warn'))}</div>
<table>
 ${row(u('sum_board'), esc(hw.board_name || hw.board || ''))}
 ${row(u('sum_fw'), esc(`${hw.product || 'Sensorium'} ${hw.fw || ''}${hw.variant ? ' (' + hw.variant + ')' : ''} · ID ${hw.id || ''}`))}
 ${row(u('admin_user'), b('admin'))}
 ${row(u('admin_pass'), b(finalPass))}
 ${netRows}
 ${row(u('sum_access'), esc(accessOpen ? u('acc_lab') : u('acc_field')))}
</table>
<div class="qrs">${qrs.map(([t, q, cap]) => `<div class="qr">${qrBig(q)}<div><b>${esc(t)}</b><br>${esc(cap)}</div></div>`).join('')}</div>
<h2>${esc(u('sum_sensors'))}</h2><p>${sens}</p>
<h2>${esc(u('sum_checks'))}</h2><p class="mut">${checks}</p>
<p class="mut">${esc(accessOpen ? u('acc_lab_d') : u('acc_field_d'))}</p>
<script>window.onload=()=>setTimeout(()=>window.print(),300)<\/script>
</body></html>`;
  const w = window.open('', '_blank');
  if (!w) { alert(u('sum_popup')); return; }
  w.document.open(); w.document.write(html); w.document.close();
}

// --- reimpostazione della password di amministrazione via USB (pagina iniziale)
async function pwReset() {
  if (!('serial' in navigator)) { alert(u('no_serial')); return; }
  $('intro').hidden = true; $('wiz').hidden = false;
  $('prog').innerHTML = '';
  card('pwr_title', `<p>${esc(u('connecting'))}</p>`);
  try {
    if (!writer) await openPort();
    const got = waitFor(m => m.t === 'hw', 10000);
    await resetBoard();
    setTimeout(() => send({ cmd: 'hw' }).catch(() => {}), 2500);
    await got;
    card('pwr_title', `<p>${esc(u('pwr_q'))}</p><p class="mut">${esc(hw.name || '')} · ${esc(hw.product || '')} ${esc(hw.fw || '')}</p>`, btn('go', 'pwr_go') + btn('dc', 'disconnect', true));
    on('go', async () => {
      let r = null;
      try { r = await cmd({ cmd: 'password_new' }); } catch (e) {}
      let msg;
      if (r && r.ok && r.pass) msg = `<p>${esc(u('pwr_done'))} <b class="big">${esc(r.pass)}</b></p>`;
      else { let o = null; try { o = await cmd({ cmd: 'password' }); } catch (e) {} msg = o && o.pass ? `<p>${esc(u('pwr_old'))} <b class="big">${esc(o.pass)}</b></p>` : `<p class="bad">${esc(u('pwr_fail'))}</p>`; r = o || r; }
      if (r && r.ap_pass) msg += `<p class="mut">${esc(u('pwr_ap'))} <b>${esc(r.ap)}</b> · ${esc(u('wpass'))}: <b>${esc(r.ap_pass)}</b></p>`;
      card('pwr_title', msg, btn('dc', 'disconnect', true));
      on('dc', disconnectHome);
    });
    on('dc', disconnectHome);
  } catch (e) {
    const help = ['np_1', 'np_2', 'np_3', 'np_4'].map(k => `<li>${esc(u(k))}</li>`).join('');
    card('pwr_title', `<p class="bad">${esc(e.message === 'timeout' ? u('no_hw') : e.message)}</p><ol class="mut">${help}</ol>`, btn('dc', 'disconnect', true));
    on('dc', disconnectHome);
  }
}

async function disconnectHome() {
  try { readerAbort && readerAbort.abort(); writer && writer.releaseLock(); await port.close(); } catch (e) {}
  writer = null; port = null;
  $('wiz').hidden = true; $('intro').hidden = false; window.scrollTo(0, 0);
}

async function stDone() {
  let a = {};
  try { a = await cmd({ cmd: 'done' }); } catch (e) {}
  finalPass = a.pass || '';
  apInfo = { ap: a.ap || (netInfo && netInfo.ap) || '', pass: a.ap_pass || '' };
  results.done = 'ok'; progress();
  let net = '';
  if (netInfo && netInfo.mode === 'sta') {
    const url = `http://${netInfo.ip}/`;
    net = `<div class="qr"><div>${qrImg(url)}</div><div><p><a class="btn" href="${url}" target="_blank" rel="noopener">${esc(u('open_page'))}</a></p>
      <p><a href="${url}" target="_blank" rel="noopener">${esc(url)}</a><br><a href="http://${esc(netInfo.host)}.local/" target="_blank" rel="noopener">http://${esc(netInfo.host)}.local/</a></p>
      <p class="mut">${esc(u('open_hint'))}</p></div></div>`;
  } else if (netInfo && netInfo.mode === 'ap') {
    const wifiQr = `WIFI:T:WPA;S:${netInfo.ap};P:${netInfo.pass};;`;
    net = `<div class="qr"><div>${qrImg(wifiQr)}</div><div><p>${esc(u('ap_hint'))} <b>http://192.168.4.1</b></p>
      <p>SSID: <b>${esc(netInfo.ap)}</b><br>Password: <b>${esc(netInfo.pass)}</b></p></div></div>`;
  }
  const rows = STEP_DEFS.filter(s => s.id !== 'done').map(s => {
    const r = results[s.id] || 'skip';
    return `<tr><td>${esc(u(s.title))}</td><td class="${r === 'ok' ? 'ok' : r === 'fail' ? 'bad' : 'mut'}">${esc(u('r_' + r))}</td></tr>`;
  }).join('');
  const apLine = apInfo.pass ? `<p class="mut">${esc(u('ap_net'))}: <b>${esc(apInfo.ap)}</b> · ${esc(u('wpass'))}: <b>${esc(apInfo.pass)}</b></p>` : '';
  card('done_title', `${net}<p>${esc(u('pw_note'))} <b>${esc(finalPass)}</b></p>${apLine}
    <p><label><input type="checkbox" id="sumw"> ${esc(u('sum_wifi'))}</label></p>
    <h3>${esc(u('results'))}</h3><table>${rows}</table>`,
    btn('sum', 'sum_btn') + btn('rep', 'report', true) + btn('dc', 'disconnect', true));
  $('sumw').hidden = $('sumw').parentElement.hidden = !wifiCreds;
  $('sumw').onchange = () => { if ($('sumw').checked && !confirm(u('sum_wifi_confirm'))) $('sumw').checked = false; };
  on('sum', () => printSummary($('sumw').checked));
  on('rep', () => {
    const rep = { date: new Date().toISOString(), hw, results, checks: extra, display: disp, sensors: scanFound, network: netInfo && { mode: netInfo.mode, ip: netInfo.ip, host: netInfo.host } };
    const b = new Blob([JSON.stringify(rep, null, 2)], { type: 'application/json' });
    const el = document.createElement('a'); el.href = URL.createObjectURL(b); el.download = `${hw.name || 'logger'}_setup.json`; el.click();
  });
  on('dc', disconnectHome);       // si torna alla pagina iniziale, pronta per un'altra scheda
}

// ------------------------------------------------------------------ avvio
$('pwreset').onclick = pwReset;
$('start').onclick = () => {
  if (!('serial' in navigator)) { alert(u('no_serial')); return; }
  $('intro').hidden = true; $('wiz').hidden = false;
  goto(0);
};
// manifest sempre fresco: evita che una cache del browser o del server faccia installare una versione vecchia.
// Due varianti del firmware: standard (manifest.json) e con fonti di rete (manifest-net.json).
(() => {
  const b = document.querySelector('esp-web-install-button');
  const sel = $('variant');
  const set = () => {
    const u = 'manifest' + (sel ? sel.value : '') + '.json?t=' + Date.now();
    if (b) b.setAttribute('manifest', u);
    fetch(u, { cache: 'no-store' }).then(r => r.json()).then(m => { $('ver').textContent = m.version; }).catch(() => {});
  };
  if (sel) sel.onchange = set;
  set();
})();
applyU();
