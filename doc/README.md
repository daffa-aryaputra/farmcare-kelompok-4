# FarmCare — Sistem Pengelolaan Hasil Panen & Distribusi Pertanian

Aplikasi konsol bahasa C (C11) untuk mengelola komoditas tanaman, panen, stok, biaya produksi, harga jual, penjualan, distribusi, laporan laba proporsional, *Undo* (Stack LIFO), dan penyimpanan file lokal (*Project Based Learning* Konsep Pemrograman, Informatika UNS).

## 1. Struktur Folder
```text
farmcare/
├── src/               # main.c, utility.c, file_manager.c, tanaman_panen.c, transaksi_distribusi.c, laporan_riwayat.c
│   └── include/       # data.h, utility.h, file_manager.h, tanaman_panen.h, transaksi_distribusi.h, laporan_riwayat.h
├── test/              # 5 file data_*.txt (tanaman, panen, biaya, transaksi, distribusi) & log pengujian
├── doc/               # README.md & DOKUMEN_PENGUJIAN.md
└── test_farmcare.sh   # Skrip pengujian otomatis (end-to-end)
```

## 2. Cara Compile & Run
Jalankan dari folder root `farmcare/` dan pastikan folder `test/` tersedia:
```
gcc -std=c11 -Wall -Wextra src/*.c -o farmcare.exe   # Linux/macOS: -o farmcare
./farmcare.exe                                       # Linux/macOS: ./farmcare
```

## 3. Pemetaan Persyaratan Fungsional (F01–F15)
| Kode | Fitur | Menu | Fungsi Utama di Source Code |
| **F01–F03** | CRUD Tanaman & Validasi Relasi | Menu 2 | `tambahTanaman()`, `tampilkanDaftarTanaman()`, `ubahTanaman()`, `hapusTanaman()`, `cekRelasiTanaman()` |
| **F04–F05** | Catat Panen & Update Stok | Menu 3, 4 | `catatHasilPanen()`, `tampilkanRiwayatPanen()`, `tampilkanStok()`, `cekStokMinimum()` |
| **F06–F07** | Biaya Produksi & Total Biaya | Menu 5 | `tambahBiayaProduksi()`, `tampilkanRincianBiaya()`, `hitungTotalBiayaTanaman()` |
| **F08** | Pengaturan Harga Jual | Menu 6 | `tampilkanHargaJual()`, `aturHargaJual()` |
| **F09–F11** | Penjualan, Validasi Stok & Nilai | Menu 7 | `catatPenjualan()`, `tampilkanDaftarPenjualan()`, `cariTransaksiByID()` |
| **F12–F13** | Distribusi & Cegah Potong Ganda | Menu 8 | `catatDistribusi()`, `tampilkanDaftarDistribusi()`, `ubahStatusDistribusi()` |
| **F14–F15** | Laba Proporsional, Laporan & File | Menu 1, 9, 11 | `tampilkanDashboard()`, `tampilkanRekapPanenBulanan()`, `tampilkanEstimasiKeuntungan()`, `simpanSemuaData()`, `muatSemuaData()` |

## 4. Konsep Pemrograman C & Bukti Kode
| Konsep | Bukti Penerapan Singkat |
| **Kondisional** | `switch` 12 menu (`main.c`), validasi stok (`catatPenjualan()`), status `UNTUNG`/`IMPAS`/`RUGI`, dan tag `union`. |
| **Perulangan** | `while (berjalan)` (`main.c`), `do-while` submenu, traversal linked list, `while (1)` validasi (`utility.c`). |
| **Array** | `total_per_bulan[12]` & `frekuensi_per_bulan[12]` (indeks 0–11) di `tampilkanRekapPanenBulanan()`; `hari_per_bulan[12]`. |
| **Function** | >40 fungsi modular tersebar di 6 file `.c` (fungsi publik di `include/*.h` dan helper `static`). |
| **Pointer** | Parameter `SistemFarmCare *app` (`&app`), *out-pointer* di `hitungKeuntunganTanaman()`, return node `cariTanamanByID()`. |
| **Struct** | `Tanaman`, `DataPanen`, `BiayaProduksi`, `TransaksiPenjualan`, `Distribusi`, `NodeRiwayat`, `SistemFarmCare` (`data.h`). |
| **Union** | `NilaiBiaya` (`biaya_rupiah`, `jumlah_barang`, `jumlah_hari_kerja`) dengan tag `JenisBiaya jenis`. |
| **Linked List** | 5 *Singly Linked List* dinamis (`malloc()`/`free()`) untuk seluruh entitas, dibersihkan via `bebaskanSemuaMemori()`. |
| **Stack (LIFO)** | `top_riwayat` di `laporan_riwayat.c`: `pushRiwayat()` dan `undoAksiTerakhir()` (*pop* untuk Undo panen/harga). |
| **File Processing** | `fopen()`, `fprintf()`, `fgets()`, `fclose()` di `file_manager.c` untuk 5 file teks berpemisah `\|` di `test/`. |

## 5. Penggunaan `union` & Fungsi Setiap Field
* **Alasan `union NilaiBiaya`:** Input biaya produksi bersifat saling eksklusif (`biaya_rupiah` untuk Bibit/Lainnya, `jumlah_barang` untuk Pupuk, `jumlah_hari_kerja` untuk Tenaga Kerja). `union` menghemat memori dengan berbagi ruang penyimpanan dan selalu dikawal *tag* `JenisBiaya jenis` (`switch`) agar hanya field aktif yang diakses.
* **Fungsi Field Utama (`src/include/data.h`):**
  * `Tanaman`: `id` (ID unik manual), `nama`, `kategori`, `satuan`, `harga_jual`, `stok`.
  * `DataPanen`: `id_panen`, `id_tanaman`, `tanggal` (`DD-MM-YYYY`), `jumlah_panen`, `kualitas`, `lokasi`.
  * `BiayaProduksi`: `id_biaya`, `id_tanaman`, `tanggal`, `jenis` (tag), `nilai` (union), `tarif_satuan`, `total_rupiah`.
  * `TransaksiPenjualan`: `id_transaksi`, `id_tanaman`, `nama_pembeli`, `tanggal`, `jumlah`, `harga_satuan`, `total_penjualan`.
  * `Distribusi`: `id_distribusi`, `id_transaksi` (`>0` terkait penjualan; `0` mandiri), `id_tanaman`, `tujuan`, `penerima`, `tanggal`, `jumlah`, `biaya_distribusi`, `status` (`Diproses` $\rightarrow$ `Dikirim` $\rightarrow$ `Selesai`).
  * `NodeRiwayat` & `SistemFarmCare`: `deskripsi`, `jenis_aksi`, `id_tanaman`, `nilai_lama` (snapshot Undo); pembungkus 5 `head_*` Linked List dan `top_riwayat` Stack.

## 6. Rumus & Aturan Perhitungan
* **Nilai Penjualan:** $\text{jumlah terjual} \times \text{harga jual per satuan}$
* **Stok Akhir:** $\text{stok awal} + \text{panen} - \text{penjualan} - \text{distribusi mandiri}$ *(distribusi dengan `id_transaksi > 0` tidak memotong stok 2x)*
* **Biaya Proporsional:** $\left(\frac{\text{total terjual}}{\text{total terjual} + \text{sisa stok}}\right) \times \text{total biaya produksi}$
* **Estimasi Laba:** $\text{total penjualan} - \text{biaya proporsional} - \text{total biaya distribusi}$
* **Contoh (Tomat):** Panen $500\text{ kg}$, biaya $\text{Rp}750.000$, jual $200\text{ kg} \times \text{Rp}6.000 = \text{Rp}1.200.000$ (sisa $300\text{ kg}$), distribusi $\text{Rp}50.000 \Rightarrow$ biaya proporsional $\frac{200}{500} \times \text{Rp}750.000 = \text{Rp}300.000$; **Laba** $= \text{Rp}1.200.000 - \text{Rp}300.000 - \text{Rp}50.000 = \mathbf{\text{Rp}850.000}$.

## 7. Pengujian Program
Pengujian *black-box* otomatis dilakukan lewat **`test_farmcare.sh`** (rincian di `doc/DOKUMEN_PENGUJIAN.md`) dalam 4 tahap: **(1)** CRUD tanaman, panen, & 4 jenis `union` biaya; **(2)** harga, penjualan, distribusi Jalur A/B, status, & stok (`AMAN`/`MENIPIS`/`HABIS`); **(3)** Dashboard, rekap 12 bulan, laba (`UNTUNG`/`RUGI`/`IMPAS`), simpan 5 file, Undo LIFO, & muat ulang; **(4)** validasi negatif (input ilegal, duplikat, relasi hapus, sanitasi `|`, tanggal kabisat, *over-sell*, distribusi ganda).
```bash
chmod +x test_farmcare.sh && ./test_farmcare.sh
```