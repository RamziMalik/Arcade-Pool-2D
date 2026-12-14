# Arcade Pool 2D

Pilih bahasa: [Bahasa Indonesia](#bahasa-indonesia), [English](#english)

---

## Bahasa Indonesia

Simulasi permainan biliar 2D arkade interaktif yang dibangun menggunakan C++11/14 dan SFML 2.4.2, dirancang dengan arsitektur Responsibility-Driven Design (RDD).

### Fitur Utama

- **Arena Proporsi Turnamen (2:1):** Bingkai kayu mahoni, area karpet hijau (`720 x 360 px`), garis *head string*, titik *head* dan *foot spot*, 12 penanda berlian (*diamond sights*), 4 bantalan karet elastis, dan 6 lubang sudut/tengah yang dirender langsung memakai bentuk primitif SFML.
- **16 Bola Biliar Lengkap:** Formasi segitiga standar berisi bola putih (*cue ball*), bola solid (1 sampai 8), dan bola stripe (9 sampai 15) dengan pita warna melengkung, bayangan, kilap cahaya, serta lencana nomor bola.
- **Pembidikan Real-Time & Trajectory Ghost Line:** Proyeksi *swept-circle raycast* menampilkan jalur bola putih, lingkaran bayangan kontak (*ghost ball*), arah pantulan bola target, defleksi bola putih, dan arah pantulan dinding.
- **Slingshot Power Meter:** Arahkan bidikan bebas dengan kursor, tekan dan tahan klik kiri untuk mengunci sudut tembakan, tarik mundur (`12` sampai `165 px`) untuk mengisi kecepatan luncur (`160` sampai `1.550 px/s`) dengan bar tenaga bergradasi hijau, kuning, hingga merah, dan klik kanan kapan saja untuk membatalkan.
- **Mesin Fisika Elastis 2D:** Simulasi 6x *sub-stepping* per frame mencegah *tunneling* pada kecepatan tinggi, dilengkapi koreksi penetrasi anti-overlap berbasis invers massa, tumbukan elastis antarbola (`e = 0,96`), pantulan bantalan (`e = 0,85`), serta model gesekan ganda (*viscous damping* dan *rolling drag*).
- **Deteksi Lubang Berbasis Observer & Score HUD:** Notifikasi bola masuk secara real-time memperbarui skor (`100 x kombo`), 5 bar indikator kombo, akurasi pukulan, baki 15 bola yang meredup saat masuk, pop-up memudar 1,8 detik, dan layar ringkasan kemenangan.
- **Penalti Ball-in-Hand 3 Lapis:** Jika bola putih masuk lubang (*scratch*), permainan masuk ke mode `BALL_IN_HAND` dengan cincin pratinjau hijau/merah yang memvalidasi batas area bermain, tumpang tindih bola lain, dan jarak dari bibir lubang.
- **Verifikasi Kontrak Otomatis:** Pemeriksaan `assert` saat aplikasi dimulai pada `src/main.cpp` memverifikasi sistem bidikan, fisika tumbukan, observer lubang, validasi penempatan, dan seluruh transisi status sebelum jendela permainan dibuka.

### Kontrol

| Input | Fungsi |
| :--- | :--- |
| `Gerak Mouse` | Mengarahkan stik dan garis prediksi (atau memindahkan posisi bola putih saat Ball-in-Hand) |
| `Klik Kiri + Tarik` | Mengunci sudut bidikan dan mengisi daya pukulan slingshot |
| `Lepas Klik Kiri` | Memukul bola putih sesuai daya yang diisi |
| `Klik Kiri` *(Ball-in-Hand)* | Meletakkan bola putih pada posisi sah (cincin hijau) |
| `Klik Kanan` | Membatalkan pengisian daya slingshot |
| `Spasi` | Tembakan cepat mengikuti arah bidikan saat ini dengan daya 60% |
| `R` | Mereset formasi bola dan skor ke kondisi awal |
| `ESC` | Menutup aplikasi |

### Arsitektur & Struktur Proyek

Kode sumber tersusun atas 8 komponen header mandiri pada direktori `include/`, dikoordinasikan menggunakan **State Pattern** (`PoolEngine`) dan **Observer Pattern** (`PocketSensor` menuju `ScoreHUD` dan `PoolEngine`):

```text
Arcade-Pool-2D/
├── assets/
│   └── font.ttf
├── include/
│   ├── AimingSystem.hpp
│   ├── ArenaBoard.hpp
│   ├── CushionRail.hpp
│   ├── PhysicsSolver.hpp
│   ├── PocketSensor.hpp
│   ├── PoolBall.hpp
│   ├── PoolEngine.hpp
│   └── ScoreHUD.hpp
├── src/
│   └── main.cpp
└── LICENSE
```

| Komponen | Peran | Tanggung Jawab |
| :--- | :--- | :--- |
| `PoolEngine` | System Coordinator & State Controller | Mengelola jendela SFML (`1000 x 650`, 60 FPS), game loop utama, formasi 16 bola, dan transisi antar-status `AIMING`, `SIMULATING`, `BALL_IN_HAND`, serta `VICTORY`. |
| `ArenaBoard` | Environment Container | Membangun geometri meja, menampung 4 `CushionRail` dan 6 `PocketSensor`, meneruskan observer lubang, dan menjalankan validasi Ball-in-Hand 3 lapis. |
| `CushionRail` | Boundary Deflector | Menyimpan batas kotak dinding, vektor normal ke dalam meja, koefisien restitusi (`0,85`), dan deteksi singgungan bola. |
| `PocketSensor` | Goal Detector / Subject | Mengevaluasi jarak Euclidean terhadap radius lubang (`23 px` sudut, `22 px` tengah), menonaktifkan bola masuk, dan mengirim event `(ballID, isCueBall)` via `std::function`. |
| `PoolBall` | Kinematic Entity | Menyimpan data bola (ID 0 sampai 15, posisi, kecepatan, radius, massa), integrasi gerak dan gesekan ganda, render visual solid/stripe, serta pemuatan font bersama. |
| `AimingSystem` | Interactive Controller & Predictor | Menangani pembidikan kursor, penguncian sudut, pengisian daya slingshot, penegakan kontrak tembakan, animasi tarik stik, dan render garis prediksi. |
| `PhysicsSolver` | Mechanics Calculator | Menjalankan simulasi 6x *sub-step* untuk tumbukan elastis 2D, pantulan dinding, penjagaan batas meja, cek berhenti penuh, dan *raycast* lintasan. |
| `ScoreHUD` | Information Display / Observer | Merender panel skor/status/kombo di bagian atas, bar tenaga bersegmen, baki 15 bola, pop-up notifikasi memudar, petunjuk kontrol, dan layar kemenangan. |

### Persyaratan

- Kompiler yang mendukung C++11 atau C++14 (MinGW/GCC, Clang, atau MSVC)
- [SFML 2.4.2](https://www.sfml-dev.org/download/sfml/2.4.2/) (`sfml-graphics`, `sfml-window`, `sfml-system`)

### Kompilasi & Menjalankan

Clone repositori ini:

```bash
git clone https://github.com/RamziMalik/Arcade-Pool-2D.git
cd Arcade-Pool-2D
```

Kompilasi melalui terminal (MinGW / GCC), ganti `/path/to/SFML-2.4.2` dengan lokasi instalasi SFML lokal:

```bash
g++ -std=c++14 -O2 -Iinclude -I/path/to/SFML-2.4.2/include src/main.cpp -L/path/to/SFML-2.4.2/lib -lsfml-graphics -lsfml-window -lsfml-system -o ArcadePool2D
```

Menjalankan aplikasi:

- Pada Windows, pastikan berkas `sfml-graphics-2.dll`, `sfml-window-2.dll`, dan `sfml-system-2.dll` (dari folder `bin/` milik SFML) berada di direktori yang sama dengan `ArcadePool2D.exe`.
- Jalankan executable dari direktori root proyek agar `assets/font.ttf` termuat dengan benar untuk label HUD dan nomor bola:

```bash
./ArcadePool2D
```

### Penulis

- **Ramzi Malik**, Gameplay Mechanics, UI, dan Visual Programming
- **Rifadli Fadillah**, Arsitektur Sistem dan 2D Physics Programming

### Lisensi

Proyek ini dirilis di bawah lisensi Apache License 2.0. Lihat [LICENSE](LICENSE) untuk informasi selengkapnya.

---

## English

An interactive 2D arcade billiards simulation built with C++11/14 and SFML 2.4.2, structured around Responsibility-Driven Design (RDD).

### Features

- **Tournament-Ratio Arena (2:1):** Procedurally rendered mahogany frame, felt play area (`720 x 360 px`), head string, head and foot spots, 12 diamond sights, 4 elastic cushion rails, and 6 corner/side pockets using SFML primitives.
- **16 Distinct Pool Balls:** Full triangle rack with a cue ball, solid balls (1 to 8), and curved-stripe balls (9 to 15), complete with drop shadows, specular highlights, and numbered badges.
- **Real-Time Aiming & Trajectory Ghost Line:** Swept-circle raycast previews the cue ball path, ghost ball contact circle, target ball rebound direction, cue ball deflection tangent, and rail reflection.
- **Slingshot Power Meter:** Aim freely with the mouse, press and hold left click to lock the shot angle, drag backward (`12` to `165 px`) to charge launch speed (`160` to `1,550 px/s`) with a green-to-yellow-to-red power bar, and right-click anytime to cancel.
- **2D Elastic Physics Solver:** 6x physics sub-stepping per frame prevents high-speed tunneling, paired with inverse-mass anti-overlap position correction, elastic ball collisions (`e = 0.96`), rail bounce (`e = 0.85`), and dual table friction (`viscous damping + rolling drag`).
- **Observer-Driven Pocket Detection & Score HUD:** Real-time pocket capture notifications update score (`100 x combo`), 5-segment combo meter, shot accuracy, a dimmed 15-ball pocket tray, 1.8-second fading pop-up banners, and a victory summary overlay.
- **3-Layer Ball-in-Hand Penalty:** Scratching the cue ball transitions into `BALL_IN_HAND` mode with a live green/red placement ring that validates table bounds, ball overlap, and pocket rim clearance.
- **Built-In Contract Verification:** Automatic startup assertions in `src/main.cpp` validate aiming, collision physics, pocket observers, placement constraints, and full state transitions before opening the game window.

### Controls

| Input | Action |
| :--- | :--- |
| `Mouse Move` | Aim cue stick and trajectory line (or position cue ball during Ball-in-Hand) |
| `Left Click + Drag` | Lock aim angle and charge slingshot shot power |
| `Left Click Release` | Strike cue ball with charged power |
| `Left Click` *(Ball-in-Hand)* | Place cue ball on a valid green-ring spot |
| `Right Click` | Cancel current slingshot charge |
| `Space` | Quick strike along current aim direction at 60% power |
| `R` | Reset rack formation and score |
| `ESC` | Exit application |

### Architecture

The codebase is organized into 8 autonomous header-only components inside `include/`, coordinated through the **State Pattern** (`PoolEngine`) and **Observer Pattern** (`PocketSensor` to `ScoreHUD` and `PoolEngine`):

| Component | Role | Responsibility |
| :--- | :--- | :--- |
| `PoolEngine` | System Coordinator & State Controller | Manages the SFML window (`1000 x 650`, 60 FPS), main game loop, 16-ball rack setup, and transitions across `AIMING`, `SIMULATING`, `BALL_IN_HAND`, and `VICTORY`. |
| `ArenaBoard` | Environment Container | Builds table geometry, owns 4 `CushionRail` and 6 `PocketSensor` instances, forwards pocket observers, and performs 3-layer Ball-in-Hand validation. |
| `CushionRail` | Boundary Deflector | Stores rail bounds, inward surface normal, restitution (`0.85`), and circle-rectangle overlap detection. |
| `PocketSensor` | Goal Detector / Subject | Evaluates Euclidean capture radius (`23 px` corner, `22 px` side), deactivates pocketed balls, and publishes `(ballID, isCueBall)` events via `std::function`. |
| `PoolBall` | Kinematic Entity | Stores ball state (ID 0 to 15, position, velocity, radius, mass), integrates motion and dual friction, renders solid/stripe visuals, and manages shared font loading. |
| `AimingSystem` | Interactive Controller & Predictor | Handles cursor aiming, angle locking, slingshot charging, strike contract enforcement, cue stick pullback animation, and trajectory rendering. |
| `PhysicsSolver` | Mechanics Calculator | Executes 6x sub-stepped 2D elastic ball collisions, rail bounces, play-area clamping, full-stop checks, and swept-circle trajectory raycasting. |
| `ScoreHUD` | Information Display / Observer | Renders top score/state/combo panels, segmented power bar, 15-ball tray, fading status pop-ups, contextual hints, and the victory overlay. |

### Requirements

- C++11 or C++14 compatible compiler (MinGW/GCC, Clang, or MSVC)
- [SFML 2.4.2](https://www.sfml-dev.org/download/sfml/2.4.2/) (`sfml-graphics`, `sfml-window`, `sfml-system`)

### Build & Run

Clone the repository:

```bash
git clone https://github.com/RamziMalik/Arcade-Pool-2D.git
cd Arcade-Pool-2D
```

Compile via command line (MinGW / GCC), replacing `/path/to/SFML-2.4.2` with your local SFML path:

```bash
g++ -std=c++14 -O2 -Iinclude -I/path/to/SFML-2.4.2/include src/main.cpp -L/path/to/SFML-2.4.2/lib -lsfml-graphics -lsfml-window -lsfml-system -o ArcadePool2D
```

Running the executable:

- On Windows, make sure `sfml-graphics-2.dll`, `sfml-window-2.dll`, and `sfml-system-2.dll` (from SFML's `bin/` directory) are placed next to `ArcadePool2D.exe`.
- Run the executable from the project root directory so `assets/font.ttf` loads cleanly for HUD labels and ball numbers:

```bash
./ArcadePool2D
```

### Authors

- **Ramzi Malik**, Gameplay Mechanics, UI, and Visual Programming
- **Rifadli Fadillah**, Architecture and 2D Physics Programming

### License

This project is licensed under the Apache License 2.0. See [LICENSE](LICENSE) for details.
