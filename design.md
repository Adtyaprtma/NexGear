# Design System: NexGear (AMD Adrenalin Edition Style)

Dokumen ini mendefinisikan panduan visual, warna, tipografi, dan tata letak UI **NexGear** yang dibangun dengan **Dear ImGui (DirectX 11)** dengan inspirasi estetika **AMD Software: Adrenalin Edition**—tegas, gelap, rapi, dan fokus pada kontrol perangkat keras secara cepat.

---

## 1. Filosofi Desain
* **Dark & High-Contrast:** Menggunakan latar hitam pekat (*obsidian*) dengan panel abu-abu arang (*charcoal*) agar nyaman di mata saat gaming atau bekerja malam.
* **Tactile Accent:** Aksen merah-oranye khas Adrenalin dipakai secara hemat **hanya** untuk status aktif, tombol primer, garis indikator tab, dan highlight perangkat terhubung.
* **Card-Based Modular Layout:** Setiap fitur (profil aktif, remap tombol, sensitivitas, makro) dikelompokkan dalam kartu datar (*flat cards*) dengan sudut membulat tipis dan border halus.
* **Zero-Clutter Performance:** Tidak ada animasi berat; saat window diminimize ke System Tray, loop render GPU dihentikan sepenuhnya.

---

## 2. Palet Warna (ImGui / Hex)

| Peran Warna | Nama | Hex | ImVec4 (RGBA) |
| :--- | :--- | :--- | :--- |
| Background Utama | Deep Obsidian | `#0D0E11` | `(0.05f, 0.05f, 0.07f, 1.00f)` |
| Surface / Card | Charcoal Panel | `#15171C` | `(0.08f, 0.09f, 0.11f, 1.00f)` |
| Surface Hover / Header | Slate Dark | `#1E2128` | `(0.12f, 0.13f, 0.16f, 1.00f)` |
| Border / Divider | Gunmetal Line | `#2A2E37` | `(0.16f, 0.18f, 0.22f, 1.00f)` |
| **Primary Accent** | **Adrenalin Red** | `#ED1C24` | `(0.93f, 0.11f, 0.14f, 1.00f)` |
| Accent Hover | Crimson Bright | `#FF3B42` | `(1.00f, 0.23f, 0.26f, 1.00f)` |
| Accent Subtle (Bg) | Ember Tint | `#331215` | `(0.20f, 0.07f, 0.08f, 1.00f)` |
| Status Connected | Signal Green | `#22C55E` | `(0.13f, 0.77f, 0.37f, 1.00f)` |
| Teks Utama | Pure Ice | `#F3F4F6` | `(0.95f, 0.96f, 0.96f, 1.00f)` |
| Teks Sekunder | Cool Gray | `#9CA3AF` | `(0.61f, 0.64f, 0.69f, 1.00f)` |

---

## 3. Tipografi
* **Font Utama (UI):** `Inter` atau `Segoe UI` (Regular `15px`, SemiBold `17px`, Title `22px`).
* **Font Teknis (VID/PID, Delay ms, Key Codes):** `JetBrains Mono` atau `Consolas` (`14px`).
* **Hirarki:**
  * Judul Halaman: `22px` SemiBold, `#F3F4F6`
  * Judul Kartu: `14px` Uppercase SemiBold, letter-spacing lebar, `#9CA3AF`
  * Nilai Metrik (mis. `100%`, `250 Hz`): `20px` Bold, `#F3F4F6`

---

## 4. Tata Letak Navigasi (Adrenalin Top-Bar Layout)

```text
+-----------------------------------------------------------------------+
| [N] NEXGEAR     HOME   DEVICES   PROFILES   MACROS        [●] [⚙] [X] |
|                 ----                                                  |
+-----------------------------------------------------------------------+
|  [CARD: ACTIVE DEVICE]              [CARD: QUICK TOGGLES]             |
|  NYK Nemesis S30                    [x] Per-App Auto Profile          |
|  Status: ● Connected                [x] Double-Click Guard            |
|  VID: 0xXXXX  PID: 0xYYYY           [ ] Game Mode (Suspend Hooks)     |
+-----------------------------------------------------------------------+
|  [CARD: BUTTON MAPPING OVERVIEW]    [CARD: VIRTUAL SENSITIVITY]       |
|  Left Click  -> Default             Multiplier: [=====|----] 1.0x     |
|  Back Button -> Ctrl + C            Sniper Key: [Hold Back]           |
|  Forward Btn -> Ctrl + V            Sniper Sens: 0.45x                |
+-----------------------------------------------------------------------+
|  Status: Engine Running | Active Profile: Default | Kill: Ctrl+Alt+Esc|
+-----------------------------------------------------------------------+
```

### Komponen Utama
1. **Top Navigation Bar:** Tinggi `52px`, berisi logo **NexGear**, menu tab horizontal (`HOME`, `DEVICES`, `PROFILES`, `MACROS`), indikator status engine, ikon Settings, dan tombol Minimize to Tray / Close. Tab aktif ditandai garis bawah tebal berwarna `#ED1C24`.
2. **Hero / Status Card:** Menampilkan nama perangkat yang sedang aktif (contoh: *NYK Nemesis S30*), status koneksi hijau/merah, dan identitas `VID/PID`.
3. **Interactive Toggle Switches:** Pengganti checkbox kaku—gunakan custom toggle pill berwarna `#ED1C24` saat aktif.
4. **OSD Overlay (Pojok Kanan Atas):**
   * Panel semi-transparan `#0D0E11` (opacity `88%`) dengan garis aksen kiri `3px` berwarna `#ED1C24`.
   * Muncul `1.5 – 2 detik` saat profil atau mode sensitivitas berubah, lalu *fade-out*.

---

## 5. Parameter `ImGuiStyle` Dasar (Referensi Implementasi)
```cpp
ImGuiStyle& style = ImGui::GetStyle();
style.WindowRounding    = 6.0f;
style.ChildRounding     = 6.0f;
style.FrameRounding     = 4.0f;
style.GrabRounding      = 4.0f;
style.WindowBorderSize  = 1.0f;
style.FrameBorderSize   = 0.0f;
style.ItemSpacing       = ImVec2(10.0f, 8.0f);
style.WindowPadding     = ImVec2(16.0f, 16.0f);
```