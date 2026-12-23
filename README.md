# Time Grid – Multilayout ESP Wordclock

**[🇩🇪 Deutsch](#deutsch) · [🇬🇧 English](#english) · [🇹🇷 Türkçe](#türkçe)**

**Dokumentationsstand / Documentation version / Belge sürümü:** [5.3.6](https://github.com/casanovaiptv/Multilayout-ESP-Wordclock/releases/tag/v5.3.6)

---

## Deutsch

**Time Grid ist eine DIY-Wortuhr, die die Zeit in Worten zeigt.** Die Firmware steuert adressierbare LEDs und bietet eine Weboberfläche zur Einrichtung und Bedienung.

**[▶ Web-Installer öffnen](https://casanovaiptv.github.io/Multilayout-ESP-Wordclock/install/)** · [Aktuelle Firmware und Downloads](https://github.com/casanovaiptv/Multilayout-ESP-Wordclock/releases/latest)

![Weboberfläche der ESP Wordclock (frühere Version)](pics/wortuhr-webpage.png)

### Unterstützte Controller

| Controller | Firmware |
| --- | --- |
| ESP32 (NodeMCU / DevKit) | Standard-Firmware mit WLAN und MQTT |
| ESP32-S3 N16R8 (16 MB Flash, 8 MB PSRAM) | Firmware mit Matter über WLAN und MQTT |
| ESP32-C3 | Separater Entwicklungsbuild, nicht Teil des regulären Releases |

ESP8266 wird nicht mehr unterstützt. Die regulären Firmware-Downloads enthalten die ESP32- und ESP32-S3-Matter-Anwendungsimages. Für eine Erstinstallation oder nach vollständiger Flash-Löschung den Web-Installer verwenden. Die einzelnen BIN-Dateien sind Anwendungsimages für Adresse `0x10000` bei passender vorhandener Partitionierung.

### In drei Schritten zur Wortuhr

1. **ESP verbinden:** Schließe deinen ESP32 oder ESP32-S3 per USB-Datenkabel an den Computer an.
2. **Firmware installieren:** Öffne den [Web-Installer](https://casanovaiptv.github.io/Multilayout-ESP-Wordclock/install/) in Chrome oder Edge am Computer. Wähle dein Controller-Modell und klicke auf „USB verbinden & installieren“. Sichere bei einem Update deine Einstellungen und lasse **Erase device** ausgeschaltet, wenn WLAN-Daten und Einstellungen erhalten bleiben sollen. Falls der Port nicht erscheint, prüfe das USB-Datenkabel, schließe andere serielle Programme und installiere bei Bedarf den passenden USB-Seriell-Treiber (z. B. CH340 oder CP210x).
3. **WLAN einrichten:**
   - **WPS:** Drücke die WPS-Taste am Router und halte unmittelbar danach den WPS-Taster der Wortuhr etwa 3 Sekunden gedrückt. Die LEDs leuchten während der Verbindung blau und nach erfolgreichem Verbindungsaufbau kurz grün. Bei ESP32 und ESP32-S3 ist WPS nach Neuinstallation standardmäßig auf **GPIO 21** aktiviert.
   - **Manuell:** Verbinde dich mit dem WLAN `Connect_to_Wordclock`. Öffne bei Bedarf [192.168.4.1](http://192.168.4.1/) und gib deine WLAN-Zugangsdaten ein.

Anschließend erreichst du die Weboberfläche über die IP-Adresse der Uhr in deinem Heimnetz. Der Standard-Hostname bei einer Neuinstallation lautet `Wordclock`.

### Funktionen

- Ausschließlich 10 × 11-Frontlayouts, in mehreren Sprachen und regionalen Varianten. Verfügbare Layouts: [WordClockTypes](include/WordClockTypes).
- Wortuhr, Digitaluhr, Sekundenanzeige, Lauftext, Symbole, Regenbogen- und Feuer-Effekte.
- Responsive Weboberfläche mit Hell- und Dunkelmodus, Layout-Vorschau und Live-Vorschau der beleuchteten Matrix.
- RGB- und RGBW-LED-Streifen, einstellbare Helligkeit und automatische Helligkeitsregelung mit LDR oder BH1750.
- Optionaler Sekundenring mit konfigurierbarer LED-Anzahl, Nullpunkt, Laufrichtung und Kalibrierung.
- Konfigurierbare Strombegrenzung mit geschätztem LED-Strom und Reserve für den Controller.
- MQTT, Home Assistant Discovery sowie Matter über WLAN beim ESP32-S3-Matter-Build.

<p align="center">
  <img src="pics/ModeWordclock.png" alt="Wortuhr" width="220">
  <img src="pics/ModeDigitalClock.gif" alt="Digitaluhr" width="220">
  <img src="pics/SecondsInFrame.gif" alt="Sekunden im Rahmen" width="220">
</p>

### Grundeinstellungen ab 5.3.6

Im Menü **Grundeinstellungen** werden das Frontlayout, die Bauart, die LED-Verkabelung und Layoutvarianten, der Sekundenring sowie WPS konfiguriert.

| Verkabelung | Beschreibung |
| --- | --- |
| **Z-Type** (Standard) | Jede Reihe in derselben Datenrichtung, keine zusätzliche LED pro Reihe |
| **S-Type** | Schlangenförmige Datenrichtung, keine zusätzliche LED pro Reihe |
| **S-Type für Dummies (ohne Löten)** | Schlangenförmige Datenrichtung mit zusätzlicher LED pro Reihe |

Es gibt zwei Möglichkeiten zum Speichern:

- **Speichern:** Übernimmt die Einstellungen; der Menüpunkt bleibt verfügbar.
- **Grundeinstellungen dauerhaft festschreiben:** Nach ausdrücklicher Bestätigung werden die Grundeinstellungen in einem separaten, prüfsummengeschützten NVS-Profil gesichert. Nach erfolgreicher Speicherung wird der Menüpunkt ausgeblendet. Bei einem Werksreset wird dieses Profil automatisch wiederhergestellt.

**Achtung:** Dauerhaft festgeschriebene Grundeinstellungen können nicht mehr über die normale Weboberfläche geändert werden. Eine vollständige Flash-Löschung entfernt auch dieses Profil. Prüfe deshalb zuerst die Einstellungen und alle LEDs.

Strombegrenzung, LED-Typ, Hardware-Pins und Hostname befinden sich weiterhin unter **Einstellungen**; sie gehören nicht zum dauerhaft festgeschriebenen Grundeinstellungsprofil. Der Sekunden-Anzeigemodus auf der Hauptseite bleibt ebenfalls frei wählbar.

### Smart Home

**Matter über WLAN (ESP32-S3):** Öffne in der Weboberfläche **Smart Home → Matter · WLAN** und lasse dir den Kopplungscode anzeigen. Scanne in Apple Home unter „Gerät hinzufügen“ den QR-Code oder gib den Zahlencode ein. Matter nutzt WLAN, nicht Thread. Der Build verwendet Testzertifikate; für Home Assistant muss im Matter Server **Enable test-net DCL usage** aktiviert werden. Über Matter können die Hauptbeleuchtung und der konfigurierte Sekundenring gesteuert werden. Die Funktion „Matter-Kopplungen zurücksetzen“ löscht die Matter-Kopplungen, ohne WLAN und Uhreinstellungen zu löschen.

**MQTT und Home Assistant:** Aktiviere MQTT im Smart-Home-Menü und trage Broker und Basistopic ein. Home Assistant kann die Uhr über MQTT Discovery als Licht-Entität hinzufügen.

| Topic | Funktion |
| --- | --- |
| `<TOPIC>/cmd` | JSON-Befehle senden |
| `<TOPIC>/status` | Zustand empfangen |
| `<TOPIC>/availability` | Erreichbarkeit abrufen |

Beispiel für `<TOPIC>/cmd`:

```json
{"state":"ON","brightness":128,"color":{"h":120,"s":100},"effect":"Wordclock"}
```

Helligkeit: 0–255; Farbton `h`: 0–360; Sättigung `s`: 0–100. Beispiele für Effekte: `Wordclock`, `Seconds`, `Digitalclock`, `Scrollingtext`, `Rainbowcycle`, `Rainbow`, `Color` und `Symbol`. Text für `Scrollingtext` über `scrolling_text` setzen.

### Hardware und eigener Build

Benötigt werden ein ESP-Board, adressierbare LEDs (z. B. WS2812B RGB oder SK6812 RGBW), eine 10 × 11-Frontplatte und eine passende 5-V-Stromversorgung. Optional sind LDR/BH1750 und eine RTC wie die DS3231 möglich.

- Frontplatte, Diffusor, Lichtgitter und LED-Träger bilden die mechanischen Schichten. Das Lichtgitter verhindert Überstrahlung in benachbarte Felder.
- Datenpin an den ersten `DIN` anschließen; ESP und LEDs benötigen eine gemeinsame Masse. [Schaltplan](pics/Schematic.png).
- Bei einer normalen 10 × 11-Front beginnt der Sekundenring mit der physischen LED **115** (ab 1 gezählt); Standard: 60 LEDs, Offset 8. Einstellungen an den tatsächlichen Aufbau anpassen.
- Standardwerte eigener Builds: [Config.h](include/Config.h).

Installiere [PlatformIO](https://platformio.org/install) und [Node.js](https://nodejs.org/):

```sh
git clone https://github.com/casanovaiptv/Multilayout-ESP-Wordclock.git
cd Multilayout-ESP-Wordclock
pio run -e ESP32 -t upload
```

Weitere Umgebungen: `ESP32S3Matter`, `ESP32S3` und `ESP32C3` (Entwicklungsbuild) in [platformio.ini](platformio.ini). Für einen reinen Build `-t upload` weglassen. Node.js und npm werden für den Weboberflächen-Build benötigt.

### Herkunft und Lizenz

Time Grid basiert auf [ESPWortuhr/Multilayout-ESP-Wordclock](https://github.com/ESPWortuhr/Multilayout-ESP-Wordclock) und steht unter der BSD-3-Clause-Lizenz. Mitwirkende: [package.json](package.json).

[↑ Sprachauswahl](#time-grid--multilayout-esp-wordclock)

---

## English

**Time Grid is a DIY word clock that tells the time in words.** Its firmware controls addressable LEDs and offers a web interface for setup and everyday use.

**[▶ Open web installer](https://casanovaiptv.github.io/Multilayout-ESP-Wordclock/install/)** · [Latest firmware and downloads](https://github.com/casanovaiptv/Multilayout-ESP-Wordclock/releases/latest)

### Supported controllers

| Controller | Firmware |
| --- | --- |
| ESP32 (NodeMCU / DevKit) | Standard Wi-Fi and MQTT firmware |
| ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM) | Matter over Wi-Fi and MQTT firmware |
| ESP32-C3 | Separate development build, not part of the regular release |

ESP8266 is no longer supported. Regular releases provide ESP32 and ESP32-S3 Matter application images. Use the web installer for a first installation or after a full flash erase. The individual BIN files are application images for address `0x10000` and require a compatible existing partition layout.

### Get started in three steps

1. **Connect your ESP:** Connect your ESP32 or ESP32-S3 to your computer with a USB data cable.
2. **Install the firmware:** Open the [web installer](https://casanovaiptv.github.io/Multilayout-ESP-Wordclock/install/) in Chrome or Edge on a computer. Select your controller and connect its serial port. Back up your settings before updating; leave **Erase device** unchecked if you want to retain Wi-Fi credentials and settings. If no port appears, check the USB data cable, close other serial applications and install the appropriate USB-to-serial driver if necessary (e.g. CH340 or CP210x).
3. **Set up Wi-Fi:**
   - **WPS:** Press the WPS button on your router, then immediately hold the word clock's WPS button for about 3 seconds. The LEDs turn blue while connecting and briefly green once connected. On a fresh installation, WPS is enabled on **GPIO 21** for both ESP32 and ESP32-S3.
   - **Manual setup:** Connect to `Connect_to_Wordclock`. Open [192.168.4.1](http://192.168.4.1/) if needed and enter your Wi-Fi credentials.

Access the web interface using the clock's IP address on your local network. The default hostname for new installations is `Wordclock`.

### Features

- Exclusively 10 × 11 front layouts, with several languages and regional variants. See [WordClockTypes](include/WordClockTypes).
- Word clock, digital clock, seconds display, scrolling text, symbols, rainbow and fire effects.
- Responsive web interface, light and dark modes, layout preview and live matrix preview.
- RGB and RGBW LED strips, brightness control and automatic brightness adjustment using an LDR or BH1750.
- Optional seconds ring with configurable LED count, zero-point offset, direction and calibration.
- Configurable current limit with estimated LED current and a reserve for the controller.
- MQTT, Home Assistant Discovery and Matter over Wi-Fi on the ESP32-S3 Matter build.

### Basic settings as of 5.3.6

The **Basic settings** menu contains the front layout, construction type, wiring and layout variants, seconds ring, and WPS.

| Wiring | Description |
| --- | --- |
| **Z-Type** (default) | Each row runs in the same data direction, without an extra LED per row |
| **S-Type** | Serpentine wiring, without an extra LED per row |
| **S-Type for beginners (no soldering)** | Serpentine wiring, with an extra LED per row |

Two save options are available:

- **Save:** Applies the settings and keeps the menu accessible.
- **Permanently lock basic settings:** After explicit confirmation, stores the basic settings in a separate checksummed NVS profile. The menu is hidden after successful storage. The profile is automatically restored after a factory reset.

**Warning:** Locked basic settings can no longer be changed through the normal web interface. A full flash erase also removes this profile. Verify the settings and all LEDs before locking them.

The current limit, LED type, hardware pins and hostname remain under **Settings** and are not part of the permanently locked basic settings profile. The seconds display mode on the main page remains adjustable.

### Smart home

**Matter over Wi-Fi (ESP32-S3):** Open **Smart Home → Matter · Wi-Fi** in the web interface and display the pairing code. In Apple Home, choose Add Accessory and scan the QR code or enter the numeric code. Matter uses Wi-Fi, not Thread. The build uses test certificates; for Home Assistant, enable **Enable test-net DCL usage** in the Matter Server. Matter can control the main light and the configured seconds ring. Resetting Matter pairings removes the pairings without erasing Wi-Fi or clock settings.

**MQTT and Home Assistant:** Enable MQTT in the Smart Home menu and configure your broker and base topic. Home Assistant can discover the clock as a light entity via MQTT Discovery.

| Topic | Purpose |
| --- | --- |
| `<TOPIC>/cmd` | Send JSON commands |
| `<TOPIC>/status` | Receive the state |
| `<TOPIC>/availability` | Check availability |

Example for `<TOPIC>/cmd`:

```json
{"state":"ON","brightness":128,"color":{"h":120,"s":100},"effect":"Wordclock"}
```

Brightness: 0–255; hue `h`: 0–360; saturation `s`: 0–100. Example effects: `Wordclock`, `Seconds`, `Digitalclock`, `Scrollingtext`, `Rainbowcycle`, `Rainbow`, `Color` and `Symbol`. Set the text for `Scrollingtext` with `scrolling_text`.

### Hardware and custom builds

You need an ESP board, addressable LEDs (e.g. WS2812B RGB or SK6812 RGBW), a 10 × 11 front plate and a suitable 5 V power supply. An LDR/BH1750 and an RTC such as the DS3231 are optional.

- The mechanical layers are the front plate, diffuser, light grid and LED carrier. The light grid prevents light bleeding between cells.
- Connect the data pin to the first `DIN`; the ESP and LEDs need a common ground. [Schematic](pics/Schematic.png).
- With a standard 10 × 11 front, the seconds ring starts at physical LED **115** (1-based); defaults: 60 LEDs, offset 8. Adjust these values to match your hardware.
- Custom-build defaults: [Config.h](include/Config.h).

Install [PlatformIO](https://platformio.org/install) and [Node.js](https://nodejs.org/):

```sh
git clone https://github.com/casanovaiptv/Multilayout-ESP-Wordclock.git
cd Multilayout-ESP-Wordclock
pio run -e ESP32 -t upload
```

Additional environments: `ESP32S3Matter`, `ESP32S3` and `ESP32C3` (development build) in [platformio.ini](platformio.ini). Omit `-t upload` to build without flashing. Node.js and npm are required for building the web interface.

### Credits and license

Time Grid is based on [ESPWortuhr/Multilayout-ESP-Wordclock](https://github.com/ESPWortuhr/Multilayout-ESP-Wordclock) and licensed under BSD-3-Clause. Contributors: [package.json](package.json).

[↑ Language selection](#time-grid--multilayout-esp-wordclock)

---

## Türkçe

**Time Grid, saati kelimelerle gösteren, kendin yap (DIY) bir kelime saatidir.** Yazılım, adreslenebilir LED'leri kontrol eder ve kurulum ile günlük kullanım için bir web arayüzü sunar.

**[▶ Web yükleyicisini aç](https://casanovaiptv.github.io/Multilayout-ESP-Wordclock/install/)** · [Güncel yazılım ve indirmeler](https://github.com/casanovaiptv/Multilayout-ESP-Wordclock/releases/latest)

### Desteklenen kontrol kartları

| Kontrol kartı | Yazılım |
| --- | --- |
| ESP32 (NodeMCU / DevKit) | Wi-Fi ve MQTT destekli standart yazılım |
| ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM) | Wi-Fi üzerinden Matter ve MQTT destekli yazılım |
| ESP32-C3 | Ayrı geliştirme derlemesi; normal sürüme dahil değildir |

ESP8266 artık desteklenmemektedir. Normal sürümlerde ESP32 ve ESP32-S3 Matter uygulama dosyaları bulunur. İlk kurulumda veya flash belleğin tamamı silindikten sonra web yükleyicisini kullanın. Ayrı BIN dosyaları, uyumlu bir mevcut bölüm düzeninde `0x10000` adresine yazılan uygulama dosyalarıdır.

### Üç adımda kurulum

1. **ESP kartını bağlayın:** ESP32 veya ESP32-S3 kartınızı USB veri kablosuyla bilgisayarınıza bağlayın.
2. **Yazılımı yükleyin:** Bilgisayarda Chrome veya Edge ile [web yükleyicisini](https://casanovaiptv.github.io/Multilayout-ESP-Wordclock/install/) açın. Kart modelinizi ve seri bağlantı noktasını seçin. Güncellemeden önce ayarlarınızı yedekleyin. Wi-Fi bilgileri ve ayarlar korunsun istiyorsanız **Erase device** seçeneğini işaretlemeyin. Bağlantı noktası görünmüyorsa USB veri kablosunu kontrol edin, diğer seri bağlantı programlarını kapatın ve gerekiyorsa uygun sürücüyü (ör. CH340 veya CP210x) yükleyin.
3. **Wi-Fi bağlantısını kurun:**
   - **WPS:** Yönlendiricinizdeki WPS düğmesine basın ve hemen ardından kelime saatinin WPS düğmesini yaklaşık 3 saniye basılı tutun. Bağlantı kurulurken LED'ler mavi, bağlantı başarılı olduğunda kısa süreliğine yeşil yanar. Yeni kurulumlarda ESP32 ve ESP32-S3 için WPS varsayılan olarak **GPIO 21** üzerinde etkindir.
   - **Manuel kurulum:** `Connect_to_Wordclock` ağına bağlanın. Gerekirse [192.168.4.1](http://192.168.4.1/) adresini açarak Wi-Fi bilgilerinizi girin.

Daha sonra yerel ağınızda saatin IP adresi üzerinden web arayüzüne erişebilirsiniz. Yeni kurulumlarda varsayılan cihaz adı (hostname) `Wordclock` olur.

### Özellikler

- Yalnızca 10 × 11 ön panel düzenleri; farklı diller ve bölgesel seçenekler. Mevcut düzenler: [WordClockTypes](include/WordClockTypes).
- Kelime saati, dijital saat, saniye göstergesi, kayan yazı, semboller, gökkuşağı ve ateş efektleri.
- Mobil uyumlu web arayüzü, açık ve koyu tema, panel düzeni önizlemesi ve canlı LED matrisi önizlemesi.
- RGB ve RGBW LED şeritleri, parlaklık ayarı ve LDR veya BH1750 ile otomatik parlaklık kontrolü.
- LED sayısı, sıfır noktası ve yönü ayarlanabilen, kalibre edilebilir isteğe bağlı saniye halkası.
- Tahmini LED akımını ve kontrol kartına ayrılan akım payını gösteren ayarlanabilir akım sınırı.
- MQTT, Home Assistant Discovery ve ESP32-S3 Matter yazılımında Wi-Fi üzerinden Matter.

### 5.3.6 sürümünden itibaren temel ayarlar

**Temel ayarlar (Basic settings / Grundeinstellungen)** menüsünde ön panel düzeni, yapım türü, LED kablolaması ve düzen seçenekleri, saniye halkası ve WPS yapılandırılır.

| Kablolama | Açıklama |
| --- | --- |
| **Z-Type** (varsayılan) | Her satırda aynı veri yönü, satır başına ek LED yok |
| **S-Type** | Yılan şeklinde kablolama, satır başına ek LED yok |
| **S-Type (lehim yapmadan)** | Yılan şeklinde kablolama, satır başına bir ek LED |

İki kaydetme seçeneği vardır:

- **Kaydet:** Ayarları uygular; menü kullanılabilir durumda kalır.
- **Temel ayarları kalıcı olarak kilitle:** Açık onaydan sonra ayarları ayrı, sağlama toplamı ile korunan bir NVS profiline kaydeder. Başarılı kayıt tamamlanınca menü gizlenir. Fabrika ayarlarına dönüldüğünde bu profil otomatik olarak geri yüklenir.

**Dikkat:** Kalıcı olarak kilitlenen temel ayarlar normal web arayüzü üzerinden artık değiştirilemez. Flash belleğin tamamen silinmesi bu profili de kaldırır. Bu nedenle kilitlemeden önce ayarları ve tüm LED'leri kontrol edin.

Akım sınırı, LED türü, donanım pinleri ve cihaz adı **Ayarlar (Settings)** menüsünde kalır; kalıcı olarak kilitlenen temel ayarlar profiline dahil değildir. Ana sayfadaki saniye gösterim modu da değiştirilebilir.

### Akıllı ev

**Wi-Fi üzerinden Matter (ESP32-S3):** Web arayüzünde **Smart Home → Matter · Wi-Fi** bölümünü açın ve eşleştirme kodunu görüntüleyin. Apple Home'da aksesuar ekleme seçeneğiyle QR kodunu tarayın veya sayısal kodu girin. Matter, Thread yerine Wi-Fi kullanır. Bu yazılım test sertifikaları kullanır; Home Assistant ile eşleştirmek için Matter Server'da **Enable test-net DCL usage** seçeneği etkinleştirilmelidir. Matter üzerinden ana aydınlatma ve yapılandırılmış saniye halkası kontrol edilebilir. Matter eşleştirmelerini sıfırlamak, Wi-Fi bilgilerini ve saat ayarlarını silmeden eşleştirmeleri kaldırır.

**MQTT ve Home Assistant:** Smart Home menüsünde MQTT'yi etkinleştirip broker ve temel topic bilgilerini girin. Home Assistant, MQTT Discovery aracılığıyla saati bir ışık varlığı (light entity) olarak algılayabilir.

| Topic | İşlev |
| --- | --- |
| `<TOPIC>/cmd` | JSON komutları gönderir |
| `<TOPIC>/status` | Durum bilgisini alır |
| `<TOPIC>/availability` | Erişilebilirliği kontrol eder |

`<TOPIC>/cmd` için örnek:

```json
{"state":"ON","brightness":128,"color":{"h":120,"s":100},"effect":"Wordclock"}
```

Parlaklık: 0–255; renk tonu `h`: 0–360; doygunluk `s`: 0–100. Efekt örnekleri: `Wordclock`, `Seconds`, `Digitalclock`, `Scrollingtext`, `Rainbowcycle`, `Rainbow`, `Color` ve `Symbol`. Kayan yazı metni `scrolling_text` ile belirlenir.

### Donanım ve kendi yazılımınızı derleme

Bir ESP kartı, adreslenebilir LED'ler (ör. WS2812B RGB veya SK6812 RGBW), 10 × 11 ön panel ve uygun bir 5 V güç kaynağı gerekir. LDR/BH1750 ve DS3231 gibi bir gerçek zamanlı saat (RTC) isteğe bağlıdır.

- Ön panel, ışık dağıtıcı (difüzör), ışık ızgarası ve LED taşıyıcı mekanik katmanları oluşturur. Işık ızgarası, ışığın komşu hücrelere sızmasını önler.
- Veri pinini ilk `DIN` girişine bağlayın; ESP ve LED'ler ortak toprak (GND) kullanmalıdır. [Bağlantı şeması](pics/Schematic.png).
- Standart 10 × 11 ön panelde saniye halkası fiziksel **115. LED** ile başlar; varsayılan değerler: 60 LED, ofset 8. Bu değerleri kendi donanımınıza göre ayarlayın.
- Kendi derlemeleriniz için varsayılan ayarlar: [Config.h](include/Config.h).

[PlatformIO](https://platformio.org/install) ve [Node.js](https://nodejs.org/) kurun:

```sh
git clone https://github.com/casanovaiptv/Multilayout-ESP-Wordclock.git
cd Multilayout-ESP-Wordclock
pio run -e ESP32 -t upload
```

[platformio.ini](platformio.ini) dosyasındaki diğer ortamlar: `ESP32S3Matter`, `ESP32S3` ve `ESP32C3` (geliştirme derlemesi). Yalnızca derlemek için `-t upload` parametresini kaldırın. Web arayüzünü derlemek için Node.js ve npm gereklidir.

### Kaynak ve lisans

Time Grid, [ESPWortuhr/Multilayout-ESP-Wordclock](https://github.com/ESPWortuhr/Multilayout-ESP-Wordclock) projesini temel alır ve BSD-3-Clause lisansı altında sunulur. Katkıda bulunanlar: [package.json](package.json).

[↑ Dil seçimi](#time-grid--multilayout-esp-wordclock)
