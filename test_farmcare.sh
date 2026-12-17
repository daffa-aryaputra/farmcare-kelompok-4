#!/usr/bin/env bash
# ==============================================================================
# Skrip Pengujian Otomatis Aplikasi FarmCare (C11)
# Skenario Utama: Tomat 500 kg, Biaya Produksi Rp750.000, Jual 200 kg @ Rp6.000,
#                 Distribusi Rp50.000 -> Laba Proporsional Rp850.000, Sisa 300 kg
# Skenario Lanjutan: Persistensi File (Muat Ulang) & Validasi Negatif/Batas
# ==============================================================================

set -u

# Pastikan bekerja dari folder root proyek (yang memiliki folder src/)
if [ ! -f "src/main.c" ]; then
    if [ -f "../src/main.c" ]; then
        cd ..
    else
        echo "[ERROR] Jalankan skrip ini dari folder root proyek 'farmcare/' (yang berisi folder src/)."
        exit 1
    fi
fi

# Deteksi nama binary berdasarkan OS (Windows/MSYS2/Git Bash vs Linux/macOS)
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*)
        BIN="./farmcare.exe"
        ;;
    *)
        BIN="./farmcare"
        ;;
esac

PASS_COUNT=0
FAIL_COUNT=0

cek_output() {
    local deskripsi="$1"
    local pola="$2"
    local file_log="$3"

    if grep -Fq -- "$pola" "$file_log"; then
        echo "  [PASS] $deskripsi"
        PASS_COUNT=$((PASS_COUNT + 1))
    else
        echo "  [FAIL] $deskripsi"
        echo "         Diharapkan mengandung: '$pola'"
        FAIL_COUNT=$((FAIL_COUNT + 1))
    fi
}

echo "============================================================"
echo "  1. KOMPILASI PROYEK FARMCARE (-std=c11 -Wall -Wextra)"
echo "============================================================"
mkdir -p test

if gcc -std=c11 -Wall -Wextra src/*.c -o "$BIN"; then
    echo "  [PASS] Kompilasi berhasil tanpa error ($BIN)"
    PASS_COUNT=$((PASS_COUNT + 1))
else
    echo "  [FAIL] Kompilasi gagal. Perbaiki error kompilasi terlebih dahulu."
    exit 1
fi

echo ""
echo "============================================================"
echo "  2. PERSIAPAN DATA BERSIH DI FOLDER test/"
echo "============================================================"
rm -f test/data_tanaman.txt \
      test/data_panen.txt \
      test/data_biaya.txt \
      test/data_transaksi.txt \
      test/data_distribusi.txt \
      test/output_skenario1.log \
      test/output_skenario2.log
echo "  [INFO] Data lama di folder test/ telah dibersihkan."

echo ""
echo "============================================================"
echo "  3. SKENARIO 1: ALUR UTAMA TOMAT (500 KG -> LABA Rp850.000)"
echo "============================================================"

# Urutan input disesuaikan persis dengan prompt tiap menu & jedaLayar()
"$BIN" <<'EOF' > test/output_skenario1.log 2>&1
2
1
101
Tomat
Sayuran
kg
6000
2
0

3
1
101
10-12-2026
500
A
Lahan Utara
y
2
0

5
1
101
1
01-12-2026
200000
1
101
2
03-12-2026
50
5000
1
101
3
05-12-2026
3
100000
2
0

7
1
101
Pasar Induk
11-12-2026
200
2
0

8
1
1
200
Pasar Induk Kota
Budi Santoso
11-12-2026
50000
2
0

4
1
0

1

9
1
2026
2
0

11
1

12
EOF

EXIT_CODE_1=$?
if [ "$EXIT_CODE_1" -eq 0 ]; then
    echo "  [PASS] Program berjalan hingga selesai tanpa crash (exit code 0)"
    PASS_COUNT=$((PASS_COUNT + 1))
else
    echo "  [FAIL] Program berhenti tidak normal (exit code $EXIT_CODE_1)"
    FAIL_COUNT=$((FAIL_COUNT + 1))
fi

# Verifikasi Tambah Tanaman & Panen
cek_output "Tanaman Tomat berhasil ditambahkan (ID 101)" \
    "Tanaman berhasil ditambahkan dengan ID 101" test/output_skenario1.log
cek_output "Panen 500 kg tercatat & stok menjadi 500.00 kg" \
    "Stok Tomat sekarang: 500.00 kg" test/output_skenario1.log

# Verifikasi 3 Jenis Biaya Produksi (Bibit + Pupuk + Tenaga Kerja = Rp750.000)
cek_output "Biaya Bibit tercatat Rp 200.000" \
    "Biaya produksi berhasil dicatat (ID 1). Total: Rp 200.000" test/output_skenario1.log
cek_output "Biaya Pupuk (50 x Rp5.000) tercatat Rp 250.000" \
    "Biaya produksi berhasil dicatat (ID 2). Total: Rp 250.000" test/output_skenario1.log
cek_output "Biaya Tenaga Kerja (3 hari x Rp100.000) tercatat Rp 300.000" \
    "Biaya produksi berhasil dicatat (ID 3). Total: Rp 300.000" test/output_skenario1.log

# Verifikasi Penjualan 200 kg @ Rp6.000 = Rp1.200.000 & Sisa Stok 300 kg
cek_output "Nilai penjualan 200 x Rp 6.000 = Rp 1.200.000" \
    "Penjualan berhasil (ID 1). 200.00 x Rp 6.000 = Rp 1.200.000" test/output_skenario1.log
cek_output "Sisa stok setelah penjualan = 300.00 kg" \
    "Sisa stok Tomat: 300.00 kg" test/output_skenario1.log

# Verifikasi Distribusi Terkait Transaksi (Stok tidak dipotong 2x)
cek_output "Distribusi tercatat dengan status Diproses" \
    "Distribusi berhasil dicatat (ID 1, status: Diproses)." test/output_skenario1.log
cek_output "Konfirmasi stok tidak dipotong 2x saat distribusi terkait transaksi" \
    "Stok tidak dipotong lagi karena sudah dipotong saat penjualan." test/output_skenario1.log

# Verifikasi Menu 1 Dashboard Ringkasan
cek_output "Dashboard: Jumlah Komoditas = 1 jenis" \
    "Jumlah Komoditas    : 1 jenis" test/output_skenario1.log
cek_output "Dashboard: Total Panen = 500.00 unit" \
    "Total Panen         : 500.00 unit" test/output_skenario1.log
cek_output "Dashboard: Stok Tersedia = 300.00 unit" \
    "Stok Tersedia       : 300.00 unit" test/output_skenario1.log
cek_output "Dashboard: Nilai Penjualan = Rp 1.200.000" \
    "Nilai Penjualan     : Rp 1.200.000" test/output_skenario1.log
cek_output "Dashboard: Estimasi Keuntungan = Rp 850.000" \
    "Estimasi Keuntungan : Rp 850.000" test/output_skenario1.log

# Verifikasi Menu 9 Laporan Estimasi Keuntungan Proporsional
cek_output "Laporan: Terjual / Sisa Stok = 200.00 / 300.00 kg" \
    "200.00 / 300.00 kg" test/output_skenario1.log
cek_output "Laporan: Biaya Prod. Keseluruhan = Rp 750.000" \
    "Rp 750.000" test/output_skenario1.log
cek_output "Laporan: Biaya Prod. Proporsional (200/500 x 750rb) = Rp 300.000" \
    "Rp 300.000" test/output_skenario1.log
cek_output "Laporan: Biaya Distribusi = Rp 50.000" \
    "Rp 50.000" test/output_skenario1.log
cek_output "Laporan: Estimasi Laba/Rugi = Rp 850.000 [UNTUNG]" \
    "Rp 850.000 [UNTUNG]" test/output_skenario1.log

# Verifikasi Simpan 5 File ke folder test/
cek_output "Simpan 5 file data ke folder test/ berhasil" \
    "Seluruh data (5 file) berhasil disimpan ke disk." test/output_skenario1.log

for f in test/data_tanaman.txt test/data_panen.txt test/data_biaya.txt test/data_transaksi.txt test/data_distribusi.txt; do
    if [ -s "$f" ]; then
        echo "  [PASS] File $f terbentuk dan berisi data"
        PASS_COUNT=$((PASS_COUNT + 1))
    else
        echo "  [FAIL] File $f tidak ditemukan atau kosong"
        FAIL_COUNT=$((FAIL_COUNT + 1))
    fi
done

echo ""
echo "============================================================"
echo "  4. SKENARIO 2: MUAT ULANG FILE & VALIDASI NEGATIF"
echo "============================================================"

"$BIN" <<'EOF' > test/output_skenario2.log 2>&1
1

7
1
101
Pembeli Uji
12-12-2026
350
0

8
1
1
3
1
2
3
1
1
0

2
1
101
4
101
0

12
n
EOF

EXIT_CODE_2=$?
if [ "$EXIT_CODE_2" -eq 0 ]; then
    echo "  [PASS] Skenario 2 berjalan tanpa crash (exit code 0)"
    PASS_COUNT=$((PASS_COUNT + 1))
else
    echo "  [FAIL] Skenario 2 berhenti tidak normal (exit code $EXIT_CODE_2)"
    FAIL_COUNT=$((FAIL_COUNT + 1))
fi

cek_output "Startup memuat ulang 5 file (1 tanaman, 1 panen, 3 biaya, 1 trx, 1 dist)" \
    "Tanaman: 1, Panen: 1, Biaya: 3, Transaksi: 1, Distribusi: 1" test/output_skenario2.log
cek_output "Dashboard setelah muat ulang tetap menampilkan Estimasi Keuntungan Rp 850.000" \
    "Estimasi Keuntungan : Rp 850.000" test/output_skenario2.log
cek_output "Penjualan melebihi stok (350 > 300) ditolak" \
    "Penjualan ditolak: jumlah (350.00) melebihi stok (300.00)." test/output_skenario2.log
cek_output "Distribusi ganda pada Transaksi ID 1 ditolak" \
    "Transaksi ID 1 sudah pernah didistribusikan." test/output_skenario2.log
cek_output "Status distribusi maju Diproses -> Dikirim berhasil" \
    "Status distribusi ID 1 diubah menjadi Dikirim" test/output_skenario2.log
cek_output "Status distribusi mundur Dikirim -> Diproses ditolak" \
    "Status baru harus lebih lanjut dari status saat ini." test/output_skenario2.log
cek_output "Tambah tanaman dengan ID duplikat (101) ditolak" \
    "Gagal: tanaman dengan ID 101 sudah terdaftar." test/output_skenario2.log
cek_output "Hapus tanaman yang masih punya relasi data ditolak" \
    "masih dipakai di data panen/biaya/penjualan/distribusi." test/output_skenario2.log

echo ""
echo "============================================================"
echo "  RINGKASAN HASIL PENGUJIAN OTOMATIS"
echo "============================================================"
echo "  LULUS (PASS) : $PASS_COUNT"
echo "  GAGAL (FAIL) : $FAIL_COUNT"
echo "  Log lengkap  : test/output_skenario1.log & test/output_skenario2.log"
echo "============================================================"

if [ "$FAIL_COUNT" -gt 0 ]; then
    exit 1
fi
exit 0
