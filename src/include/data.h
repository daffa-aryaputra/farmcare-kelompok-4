#ifndef DATA_H
#define DATA_H

/* --- ENUM & UNION UNTUK BIAYA PRODUKSI --- */
typedef enum {
    BIAYA_BIBIT = 1,
    BIAYA_PUPUK,
    BIAYA_TENAGA_KERJA,
    BIAYA_LAINNYA
} JenisBiaya;

typedef union {
    float biaya_rupiah;      /* Aktif jika BIAYA_BIBIT / BIAYA_LAINNYA */
    float jumlah_barang;     /* Aktif jika BIAYA_PUPUK (misal kg/liter) */
    int jumlah_hari_kerja;   /* Aktif jika BIAYA_TENAGA_KERJA */
} NilaiBiaya;

/* --- STRUCT ENTITAS UTAMA --- */
typedef struct {
    int id;
    char nama[50];
    char kategori[30];
    char satuan[15];         /* Disarankan seragam, misal "kg" */
    float harga_jual;
    float stok;
} Tanaman;

typedef struct {
    int id_panen;
    int id_tanaman;
    char tanggal[11];        /* Format: DD-MM-YYYY */
    float jumlah_panen;
    char kualitas[20];
    char lokasi[50];
} DataPanen;

typedef struct {
    int id_biaya;
    int id_tanaman;
    char tanggal[11];
    JenisBiaya jenis;        /* Penanda (tag) anggota union yang aktif */
    NilaiBiaya nilai;
    float tarif_satuan;      /* 1.0 jika input langsung rupiah */
    float total_rupiah;      /* Hasil konversi ke rupiah untuk laporan */
} BiayaProduksi;

typedef struct {
    int id_transaksi;
    int id_tanaman;
    char nama_pembeli[50];
    char tanggal[11];
    float jumlah;
    float harga_satuan;
    float total_penjualan;
} TransaksiPenjualan;

typedef struct {
    int id_distribusi;
    int id_transaksi;        /* Relasi ke transaksi penjualan agar stok tidak terpotong 2x */
    int id_tanaman;
    char tujuan[50];
    char penerima[50];
    char tanggal[11];
    float jumlah;
    float biaya_distribusi;
    char status[20];         /* Misal: "Diproses", "Dikirim", "Selesai" */
} Distribusi;

/* --- NODE LINKED LIST --- */
typedef struct NodeTanaman {
    Tanaman data;
    struct NodeTanaman *next;
} NodeTanaman;

typedef struct NodePanen {
    DataPanen data;
    struct NodePanen *next;
} NodePanen;

typedef struct NodeBiaya {
    BiayaProduksi data;
    struct NodeBiaya *next;
} NodeBiaya;

typedef struct NodeTransaksi {
    TransaksiPenjualan data;
    struct NodeTransaksi *next;
} NodeTransaksi;

typedef struct NodeDistribusi {
    Distribusi data;
    struct NodeDistribusi *next;
} NodeDistribusi;

/* --- NODE STACK UNTUK RIWAYAT / UNDO --- */
typedef enum {
    AKSI_TAMBAH_PANEN = 1,
    AKSI_UBAH_HARGA
} JenisAksi;

typedef struct NodeRiwayat {
    char deskripsi[100];
    JenisAksi jenis_aksi;
    int id_tanaman;
    float nilai_lama;        /* Menyimpan harga/stok sebelum diubah untuk proses Undo */
    struct NodeRiwayat *next;
} NodeRiwayat;

/* --- PEMBUNGKUS SELURUH DATA APLIKASI --- */
typedef struct {
    NodeTanaman *head_tanaman;
    NodePanen *head_panen;
    NodeBiaya *head_biaya;
    NodeTransaksi *head_transaksi;
    NodeDistribusi *head_distribusi;
    NodeRiwayat *top_riwayat;
} SistemFarmCare;

#endif