/* ===== STUB UJI LOKAL — BUKAN farmcare.h FINAL TIM =====
 * Bagian bertanda [PDF] disalin dari Bagian 7 PDF tugas.
 * Bagian bertanda [ASUMSI] harus dicocokkan dengan farmcare.h tim. */
#ifndef FARMCARE_H
#define FARMCARE_H

/* [PDF] */
typedef enum { BIAYA_BIBIT, BIAYA_PUPUK, BIAYA_TENAGA_KERJA, BIAYA_LAINNYA } JenisBiaya;
typedef union { float biaya_rupiah; int jumlah_hari_kerja; float jumlah_barang; } NilaiBiaya;
typedef struct { int id; char nama[50]; char kategori[30]; char satuan[15]; float harga_jual; float stok; } Tanaman;
typedef struct { int id_transaksi; int id_tanaman; char nama_pembeli[50]; char tanggal[11];
                 float jumlah; float harga_satuan; float total_penjualan; } TransaksiPenjualan;
typedef struct NodeTanaman { Tanaman data; struct NodeTanaman *next; } NodeTanaman;

/* [ASUMSI] tag kedua untuk union: jenis biaya saja tidak cukup menentukan anggota aktif */
typedef enum { NILAI_RUPIAH, NILAI_HARI_KERJA, NILAI_JUMLAH_BARANG } TipeNilaiBiaya;
/* [ASUMSI] record biaya */
typedef struct {
    int id_biaya; int id_tanaman; char periode[8]; /* MM-YYYY */
    JenisBiaya jenis; TipeNilaiBiaya tipe_nilai; NilaiBiaya nilai;
    float tarif_satuan; /* Rp/hari kerja atau Rp/unit barang; 0 jika NILAI_RUPIAH */
    char keterangan[50];
} CatatanBiaya;
typedef struct NodeBiaya { CatatanBiaya data; struct NodeBiaya *next; } NodeBiaya;
typedef struct NodeTransaksi { TransaksiPenjualan data; struct NodeTransaksi *next; } NodeTransaksi;

/* [ASUMSI] milik modul lain */
NodeTanaman *cariTanaman(NodeTanaman *head, int id);
int kurangiStok(NodeTanaman *head, int id_tanaman, float jumlah); /* 1=berhasil, 0=gagal; SUDAH mengurangi stok */

/* Milik kita (biaya.c) */
int  hitungRupiahBiaya(const CatatanBiaya *b, double *hasil);
double hitungTotalBiaya(const NodeBiaya *head, int id_tanaman, const char *periode);
void tambahBiaya(NodeBiaya **head, NodeTanaman *tanaman);
void tampilkanRincianBiaya(const NodeBiaya *head, int id_tanaman, const char *periode);
void tampilkanRekapBiaya(const NodeBiaya *head, const NodeTanaman *tanaman);
void bebaskanDaftarBiaya(NodeBiaya **head);
/* Milik kita (penjualan.c) */
double hitungTotalPenjualan(float jumlah, float harga_satuan);
void tampilkanHargaJual(const NodeTanaman *tanaman);
void aturHargaJual(NodeTanaman *tanaman);
int  catatPenjualan(NodeTanaman *tanaman, NodeTransaksi **head);
void tampilkanRiwayatTransaksi(const NodeTransaksi *head);
void bebaskanDaftarTransaksi(NodeTransaksi **head);
#endif