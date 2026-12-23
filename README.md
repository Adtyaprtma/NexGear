# NexGear

> **Universal Peripheral Companion** — Aplikasi desktop Windows ultra-ringan berbasis **C++20** untuk mengatur dan memaksimalkan mouse & keyboard generik tanpa software resmi bawaan (seperti *NYK Nemesis S30* dan perangkat USB/2.4GHz lainnya).

Bagian dari ekosistem aplikasi **X-Series** (*Xinistar, Nexo, Nexa*).

---

## Fitur Utama
* **Interactive Device Pairing:** Deteksi otomatis `VID`, `PID`, dan `Device Handle` melalui **Windows Raw Input API**—cocok untuk dongle wireless 2.4GHz generik.
* **Per-Device Isolation:** Remap tombol hanya berjalan pada perangkat target (contoh: hanya *NYK Nemesis S30*, tidak mengganggu touchpad laptop).
* **Button Remapping & Layer Mode (G-Shift):** Ubah tombol samping/tengah menjadi shortcut keyboard, kontrol media, atau layer fungsi kedua.
* **Per-App Auto Profile:** Ganti profil tombol otomatis berdasarkan aplikasi aktif di layar (`Code.exe`, browser, game, dll.).
* **Virtual Sensitivity & Sniper Mode:** Pengaturan sensitivitas kursor di level OS sebagai alternatif kontrol DPI hardware.
* **Macro Engine & Safeguards:** Perekam makro, *Double-Click Guard*, dan *Emergency Kill Switch* (`Ctrl + Alt + Esc`).
* **AMD Adrenalin-Inspired UI & OSD:** Tampilan modern dark-mode dengan **Dear ImGui (DirectX 11)** dan pop-up OSD transparan di sudut layar.

---

## Target Performa (Ryzen 5 3500U / RAM 8GB Friendly)
| Kondisi | Target RAM | Target CPU |
| :--- | :--- | :--- |
| UI Terbuka (Aktif) | 15 – 25 MB | < 2% (Render D3D11) |
| Background (System Tray) | **5 – 12 MB** | **~0%** (Render loop dihentikan) |

---

## Tech Stack
* **Bahasa:** C++20
* **Platform:** Windows 10 / 11 (64-bit)
* **Build System:** CMake 3.20+ & MSVC (Visual Studio 2022)
* **UI Framework:** Dear ImGui + DirectX 11
* **Windows API:** Raw Input API (`WM_INPUT`), `WM_DEVICECHANGE`, Low-Level Hooks (`SetWindowsHookEx`), `SendInput`
* **Config Storage:** JSON (`nlohmann/json`) disimpan di `%APPDATA%\NexGear\`

---

## Prasyarat Build
1. **Visual Studio 2022** dengan workload *Desktop development with C++*
2. **CMake** (versi 3.20 atau lebih baru)
3. **Git** (untuk mengambil submodule `imgui` & `nlohmann/json` jika diperlukan)

---

## Cara Build & Menjalankan
```bash
# 1. Clone repository
git clone https://github.com/username/nexgear.git
cd nexgear

# 2. Konfigurasi CMake
cmake -B build -G "Visual Studio 17 2022" -A x64

# 3. Compile (Mode Release untuk performa maksimal)
cmake --build build --config Release

# 4. Jalankan aplikasi
.\build\Release\NexGear.exe
```

---

## Emergency Kill Switch
Jika terjadi kesalahan mapping atau makro terjebak dalam *loop*, tekan kombinasi tombol berikut kapan saja:
> **`Ctrl` + `Alt` + `Esc`**

Perintah ini akan langsung mematikan semua makro aktif dan mengembalikan perilaku mouse/keyboard ke kondisi normal Windows.

---

## Lisensi
Didistribusikan di bawah lisensi **MIT**. Lihat file `LICENSE` untuk detail lebih lanjut.
---

## Input Tester
Di tab HOME. Merah = sedang ditekan, hijau = sudah berfungsi. Menampilkan input dari semua keyboard/mouse. Tombol `Fn` dan tombol DPI ditangani perangkat sendiri sehingga tidak terlihat.

## Batasan Versi Ini
* **Isolasi perangkat** memakai "mouse yang terakhir bergerak"; isolasi pasti membutuhkan driver (mis. Interception).
* **Sensitivitas/Sniper** memakai kecepatan pointer Windows, berlaku untuk semua mouse, dan tidak berpengaruh pada game yang membaca Raw Input.
* **Remap keyboard** hanya untuk keyboard USB/2.4GHz yang di-pair (Bluetooth belum). Pengenalan asal tombol menggabungkan Raw Input dan hook tanpa driver; kalau tidak dikenali, tombol berjalan normal. Esc, Ctrl, Alt, Shift tidak bisa di-remap.
* **Impor** menghapus aksi Jalankan aplikasi; tetap periksa makro dari orang lain.
* **Belum ada:** pemisahan proses UI dan hook, folder `profiles\\` terpisah (semua di `config.json`), dan HID vendor (Phase 4).
* PRD menyarankan C#/.NET 8; proyek ini mengikuti README dan struktur (C++20).
* Tidak memengaruhi aplikasi yang berjalan sebagai Administrator, kecuali NexGear juga dijalankan sebagai Administrator.
* Macro tersimpan sebagai teks biasa: jangan merekam password. Sebagian anti-cheat game melarang makro.
* Font memakai Segoe UI dan Consolas bawaan Windows.

## Tes
```bash
ctest --test-dir build -C Release
```
