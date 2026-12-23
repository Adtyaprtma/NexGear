# Product Requirements Document (PRD): NexGear

**Versi:** 1.0  
**Nama Produk:** NexGear  
**Platform Target:** Windows 10 / 11 (64-bit)  
**Kategori:** Hardware Companion & Input Customization Utility  
**Ekosistem:** Bagian dari lini aplikasi *X-Series* (Xinistar, Nexo, Nexa)

---

## 1. Ringkasan Eksekutif
**NexGear** adalah aplikasi desktop ringan untuk Windows yang memungkinkan pengguna mengatur dan memaksimalkan mouse serta keyboard **tanpa software/driver resmi bawaan** (seperti *NYK Nemesis S30* dan perangkat USB/2.4GHz generik lainnya). 

Berbeda dengan software pabrikan yang terkunci pada satu merek, NexGear bekerja di **lapisan OS (Windows Raw Input & Low-Level Hooks)** sehingga mendukung hampir semua perangkat HID standar dengan kemampuan membedakan input antar perangkat secara spesifik.

---

## 2. Masalah yang Diselesaikan
1. **Perangkat tanpa software resmi:** Banyak mouse/keyboard terjangkau (termasuk wireless 2.4GHz generik) memiliki tombol ekstra (*Forward/Back*, tombol DPI, makro) tetapi tidak menyediakan aplikasi untuk mengkustomisasinya.
2. **Nama dongle generik:** Receiver wireless 2.4GHz sering terdeteksi sebagai *"2.4G Wireless Receiver"* tanpa merek spesifik, menyulitkan identifikasi otomatis.
3. **Konflik antar perangkat:** Remapping global sering ikut mengubah perilaku touchpad laptop atau keyboard bawaan.

---

## 3. Tujuan & Ruang Lingkup Produk

### Tujuan Utama (Goals)
* Menyediakan antarmuka modern yang ringan untuk remap tombol, makro, sensitivitas virtual, dan profil otomatis per aplikasi.
* Mengidentifikasi perangkat secara akurat menggunakan **VID/PID** dan **Device Handle** melalui fitur *Interactive Device Binding*.
* Memisahkan perilaku input per perangkat (contoh: hanya memodifikasi input dari *NYK Nemesis S30*, bukan touchpad).

### Di Luar Ruang Lingkup (Non-Goals / Batasan Hardware)
* Mengubah firmware internal, polling rate hardware (misal terkunci di 250Hz), atau register DPI fisik pada MCU yang terkunci.
* Membaca telemetri baterai akurat atau mengontrol RGB hardware jika dongle tidak mengekspos protokol vendor HID.
* Bypass sistem *anti-cheat* kernel-level pada game kompetitif.

---

## 4. Fitur Utama (Functional Requirements)

### 4.1. Device Discovery & Binding (`Core`)
* **Auto-Detect Connect/Disconnect:** Memantau event `WM_DEVICECHANGE` untuk mendeteksi saat dongle USB dicolok atau dicabut.
* **Interactive Pairing ("Detect Device"):** User mengklik tombol *Detect*, lalu menekan salah satu tombol mouse/keyboard. NexGear menangkap `VID`, `PID`, dan `Device Instance Path` via **Windows Raw Input API**, lalu membiarkan user memberi nama kustom (mis. *"NYK Nemesis S30"*).
* **Per-Device Isolation:** Aturan remap dan makro hanya dieksekusi jika `hDevice` pengirim input cocok dengan perangkat yang dipilih.

### 4.2. Button Remapping & Layering (`Core`)
* **Custom Mapping:** Ubah fungsi tombol mouse (Kiri, Kanan, Scroll Click, Back, Forward) dan tombol keyboard menjadi:
  * Shortcut keyboard (mis. `Ctrl+C`, `Alt+Tab`, `Win+Shift+S`).
  * Kontrol media (Volume Up/Down, Play/Pause, Mute).
  * Aksi sistem (Launch App, Switch Profile).
* **G-Shift / Layer Mode:** Tahan tombol *modifier* khusus untuk mengaktifkan layer fungsi kedua sementara (contoh: tahan tombol *Back* + putar *Scroll Wheel* = atur volume sistem).

### 4.3. Per-App Auto Profile (`Core`)
* Memantau jendela aplikasi aktif di foreground Windows (berdasarkan nama proses `.exe`).
* Otomatis mengganti profil tombol saat pengguna berpindah aplikasi (contoh: profil *Coding* untuk `Code.exe`, profil *Editing*, profil *Default* untuk desktop).

### 4.4. Software Sensitivity & Sniper Mode (`Enhancement`)
* **Virtual Sensitivity Multiplier:** Mengatur kecepatan kursor di level OS secara presisi sebagai alternatif kontrol DPI hardware.
* **Sniper Mode / Precision Hold:** Menurunkan sensitivitas kursor sementara saat tombol tertentu ditahan.

### 4.5. Macro Recorder & Input Safeguards (`Enhancement`)
* **Macro Engine:** Merekam urutan penekanan tombol dan *delay* (ms) dengan mode eksekusi: *Once*, *Hold to Repeat*, dan *Toggle*.
* **Double-Click Guard (Software Debounce):** Filter klik ganda tidak sengaja pada switch yang mulai menua.
* **Emergency Kill Switch:** Shortcut darurat (mis. `Ctrl+Alt+Esc`) untuk menghentikan seluruh makro yang sedang berjalan dan mengembalikan input ke kondisi normal.

### 4.6. HUD Overlay & System Tray (`UX`)
* **Minimalist OSD (On-Screen Display):** Pop-up transparan singkat di sudut layar saat profil, layer, atau mode sensitivitas berubah.
* **Background Tray Service:** Berjalan ringan di System Tray dengan opsi *Start with Windows* dan *Game Mode (Suspend Hooks)*.

---

## 5. Kebutuhan Non-Fungsional (NFR)
* **Performa & Latensi:** Overhead pemrosesan input harus `< 2 ms` agar tidak terasa delay saat digunakan.
* **Konsumsi Sumber Daya:** Penggunaan RAM idle target `< 60 MB`, CPU idle `< 1%`.
* **Keandalan:** Input service tidak boleh membuat Windows *freeze* jika UI aplikasi crash (disarankan pemisahan *UI process* dan *background hook worker*).
* **Privasi:** 100% lokal (offline-first). Tidak ada logging ketikan (keylogger behavior) yang disimpan atau dikirim ke server.

---

## 6. Rekomendasi Arsitektur Teknis
* **Stack Rekomendasi:** C# / .NET 8 (WinUI 3 atau WPF untuk UI modern) karena akses native Win32 API (`user32.dll`, `hid.dll`) yang sangat cepat dan minim overhead.
* **Lapisan Sistem:**
  1. **Device Manager Layer:** `RegisterRawInputDevices`, `WM_INPUT`, `WM_DEVICECHANGE`.
  2. **Hook & Injection Engine:** `SetWindowsHookEx` (`WH_MOUSE_LL`, `WH_KEYBOARD_LL`) + `SendInput` (atau opsi integrasi *Interception Driver* di versi lanjut).
  3. **Profile & Config Storage:** File JSON lokal di `%APPDATA%\NexGear\profiles\`.
  4. **Presentation Layer:** Dashboard konfigurasi bergaya gelap (*dark-mode minimalist*, selaras dengan identitas seri **Xinistar / Nexo / Nexa**) + overlay window transparan.

---

## 7. Roadmap Pengembangan

| Fase | Target | Deliverable |
| :--- | :--- | :--- |
| **Phase 1: MVP** | Fondasi Engine | Deteksi perangkat `VID/PID`, *Interactive Pairing*, Remapping tombol dasar (Back/Forward/Scroll), System Tray & Kill Switch. |
| **Phase 2: Smart Profiles** | Otomatisasi | Per-App Auto Profile, Layer Mode (G-Shift), Virtual Sensitivity / Sniper Mode, penyimpanan JSON. |
| **Phase 3: Polish & Extras** | Pengalaman Pengguna | Macro Recorder, Double-Click Guard, OSD HUD Overlay, ekspor/impor profil. |
| **Phase 4: Expansion** | Ekosistem | Dukungan opsional HID vendor commands untuk perangkat keyboard/mouse yang memiliki protokol terbuka. |

---

## 8. Indikator Keberhasilan (Success Metrics)
* Pengguna dapat mem-pairing perangkat generik (seperti *NYK Nemesis S30*) dalam waktu `< 15 detik`.
* Zero input-drop atau lag yang terasa pada penggunaan harian dan gaming kasual.
* Stabil berjalan di background selama `> 24 jam` tanpa *memory leak*.