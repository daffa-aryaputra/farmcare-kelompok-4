/* penjualan.c — Modul Harga Jual & Penjualan FarmCare (F08–F11, F13) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "farmcare.h"

static void formatRupiah(double v, char *out, size_t n)
{
    char raw[32], tmp[48];
    int len, i, j = 0, neg = (v < 0);
    snprintf(raw, sizeof raw, "%.0f", neg ? -v : v);
    len = (int)strlen(raw);
    for (i = 0; i < len && j < (int)sizeof tmp - 2; i++) {
        if (i > 0 && (len - i) % 3 == 0) tmp[j++] = '.';
        tmp[j++] = raw[i];
    }
    tmp[j] = '\0';
    snprintf(out, n, "%sRp %s", neg ? "-" : "", tmp);
}

static int bacaBaris(const char *prompt, char *buf, size_t n)
{
    printf("%s", prompt);
    if (!fgets(buf, (int)n, stdin)) return 0;
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

static int bacaAngkaPositif(const char *prompt, double *out)
{
    char buf[64], *end;
    double v;
    for (;;) {
        if (!bacaBaris(prompt, buf, sizeof buf)) return 0;
        v = strtod(buf, &end);
        if (end != buf && *end == '\0' && v > 0) { *out = v; return 1; }
        printf("Input tidak valid, harus angka lebih dari 0.\n");
    }
}

static int bacaIdTanaman(int *out)
{
    char buf[32], *end;
    long v;
    for (;;) {
        if (!bacaBaris("ID Tanaman : ", buf, sizeof buf)) return 0;
        v = strtol(buf, &end, 10);
        if (end != buf && *end == '\0' && v > 0 && v <= 2147483647L) { *out = (int)v; return 1; }
        printf("ID harus bilangan bulat positif.\n");
    }
}

/* Tanggal DD-MM-YYYY, termasuk kabisat */
static int tanggalValid(const char *s)
{
    static const int hari[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int i, d, m, y, maks;
    if (!s || strlen(s) != 10 || s[2] != '-' || s[5] != '-') return 0;
    for (i = 0; i < 10; i++)
        if (i != 2 && i != 5 && !isdigit((unsigned char)s[i])) return 0;
    d = (s[0]-'0')*10 + (s[1]-'0');
    m = (s[3]-'0')*10 + (s[4]-'0');
    y = (s[6]-'0')*1000 + (s[7]-'0')*100 + (s[8]-'0')*10 + (s[9]-'0');
    if (m < 1 || m > 12 || y < 1) return 0;
    maks = hari[m-1];
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) maks = 29;
    return d >= 1 && d <= maks;
}

/* Total penjualan = jumlah x harga satuan (double agar rupiah tidak cepat kehilangan presisi) */
double hitungTotalPenjualan(float jumlah, float harga_satuan)
{
    return (double)jumlah * (double)harga_satuan;
}

void tampilkanHargaJual(const NodeTanaman *tanaman)
{
    const NodeTanaman *t;
    char rp[40];
    printf("\n%-6s %-20s %-10s %s\n", "ID", "Nama", "Satuan", "Harga Jual");
    if (!tanaman) { printf("Belum ada tanaman.\n"); return; }
    for (t = tanaman; t; t = t->next) {
        if (t->data.harga_jual > 0) {
            formatRupiah(t->data.harga_jual, rp, sizeof rp);
            printf("%-6d %-20s %-10s %s/%s\n", t->data.id, t->data.nama, t->data.satuan, rp, t->data.satuan);
        } else
            printf("%-6d %-20s %-10s (belum diatur)\n", t->data.id, t->data.nama, t->data.satuan);
    }
}

void aturHargaJual(NodeTanaman *tanaman)
{
    int id;
    double harga;
    NodeTanaman *t;
    char rp[40];

    if (!bacaIdTanaman(&id)) return;
    t = cariTanaman(tanaman, id);
    if (!t) { printf("Tanaman ID %d tidak ditemukan.\n", id); return; }
    if (!bacaAngkaPositif("Harga jual baru (Rp per satuan): ", &harga)) return;
    t->data.harga_jual = (float)harga;
    formatRupiah(t->data.harga_jual, rp, sizeof rp);
    printf("Harga jual %s diperbarui: %s/%s\n", t->data.nama, rp, t->data.satuan);
}

static int idTransaksiBerikut(const NodeTransaksi *head)
{
    int mx = 0;
    for (; head; head = head->next)
        if (head->data.id_transaksi > mx) mx = head->data.id_transaksi;
    return mx + 1;
}

/* Return 1 jika transaksi tercatat, 0 jika ditolak/gagal. Stok TIDAK berubah pada kasus 0. */
int catatPenjualan(NodeTanaman *tanaman, NodeTransaksi **head)
{
    TransaksiPenjualan tr;
    NodeTransaksi *node, *t;
    NodeTanaman *tan;
    double jumlah, total, stok_sebelum;
    int id;
    char buf[64], rp[40];

    if (!head) return 0;
    memset(&tr, 0, sizeof tr);

    /* 1. Validasi tanaman */
    if (!bacaIdTanaman(&id)) return 0;
    tan = cariTanaman(tanaman, id);
    if (!tan) { printf("Status: GAGAL - tanaman ID %d tidak tersedia.\n", id); return 0; }
    if (tan->data.harga_jual <= 0) {
        printf("Status: GAGAL - harga jual %s belum diatur (menu Harga Jual).\n", tan->data.nama);
        return 0;
    }

    /* 2. Input dan validasi data transaksi */
    if (!bacaBaris("Pembeli : ", buf, sizeof buf)) return 0;
    if (buf[0] == '\0') { printf("Status: GAGAL - nama pembeli kosong.\n"); return 0; }
    strncpy(tr.nama_pembeli, buf, sizeof tr.nama_pembeli - 1);

    do {
        if (!bacaBaris("Tanggal (DD-MM-YYYY): ", buf, sizeof buf)) return 0;
        if (!tanggalValid(buf)) printf("Tanggal tidak valid.\n");
    } while (!tanggalValid(buf));
    strcpy(tr.tanggal, buf);

    if (!bacaAngkaPositif("Jumlah terjual : ", &jumlah)) return 0;

    /* 3. Validasi stok SEBELUM apa pun diubah */
    stok_sebelum = tan->data.stok;
    if (jumlah > stok_sebelum) {
        printf("Status: GAGAL - stok tidak cukup (diminta %.2f, tersedia %.2f %s).\n",
               jumlah, stok_sebelum, tan->data.satuan);
        return 0;
    }

    /* 4. Siapkan semua data & memori dulu, supaya tidak ada kegagalan sesudah stok berubah */
    node = (NodeTransaksi *)malloc(sizeof *node);
    if (!node) { printf("Status: GAGAL - memori tidak cukup.\n"); return 0; }

    tr.id_tanaman = id;
    tr.jumlah = (float)jumlah;
    tr.harga_satuan = tan->data.harga_jual;
    total = hitungTotalPenjualan(tr.jumlah, tr.harga_satuan);
    tr.total_penjualan = (float)total;
    tr.id_transaksi = idTransaksiBerikut(*head);

    /* 5. Kurangi stok TEPAT SATU KALI lewat persediaan.c. Jika gagal, stok tidak disentuh lagi. */
    if (!kurangiStok(tanaman, id, tr.jumlah)) {
        free(node);
        printf("Status: GAGAL - pengurangan stok ditolak oleh modul persediaan.\n");
        return 0;
    }

    /* 6. Commit: masukkan ke daftar transaksi */
    node->data = tr;
    node->next = NULL;
    if (!*head) *head = node;
    else { for (t = *head; t->next; t = t->next) ; t->next = node; }

    formatRupiah(total, rp, sizeof rp);
    printf("\nNilai penjualan : %s\n", rp);
    printf("Stok sebelum    : %.2f %s\n", stok_sebelum, tan->data.satuan);
    printf("Stok sesudah    : %.2f %s\n", tan->data.stok, tan->data.satuan);
    printf("Status          : Transaksi berhasil (ID %d)\n", tr.id_transaksi);
    return 1;
}

void tampilkanRiwayatTransaksi(const NodeTransaksi *head)
{
    const NodeTransaksi *n;
    double total = 0;
    char rp1[40], rp2[40];

    printf("\n%-5s %-11s %-6s %-20s %-10s %-14s %s\n",
           "ID", "Tanggal", "Tnmn", "Pembeli", "Jumlah", "Harga Satuan", "Total");
    if (!head) { printf("Belum ada transaksi.\n"); return; }
    for (n = head; n; n = n->next) {
        const TransaksiPenjualan *t = &n->data;
        formatRupiah(t->harga_satuan, rp1, sizeof rp1);
        formatRupiah(t->total_penjualan, rp2, sizeof rp2);
        printf("%-5d %-11s %-6d %-20s %-10.2f %-14s %s\n",
               t->id_transaksi, t->tanggal, t->id_tanaman, t->nama_pembeli, t->jumlah, rp1, rp2);
        total += t->total_penjualan;
    }
    formatRupiah(total, rp1, sizeof rp1);
    printf("Total nilai penjualan: %s\n", rp1);
}

void bebaskanDaftarTransaksi(NodeTransaksi **head)
{
    NodeTransaksi *n, *next;
    if (!head) return;
    for (n = *head; n; n = next) { next = n->next; free(n); }
    *head = NULL;
}