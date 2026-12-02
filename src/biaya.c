/* biaya.c — Modul Biaya Produksi FarmCare (F06, F07) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "farmcare.h"

#define JUMLAH_JENIS_BIAYA 4

static const char *namaJenis(JenisBiaya j)
{
    switch (j) {
    case BIAYA_BIBIT:        return "Bibit";
    case BIAYA_PUPUK:        return "Pupuk";
    case BIAYA_TENAGA_KERJA: return "Tenaga Kerja";
    case BIAYA_LAINNYA:      return "Lainnya";
    }
    return "?";
}

/* Format rupiah dengan pemisah ribuan titik: 1200000 -> "1.200.000" */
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

/* Ulangi sampai angka valid (> 0). Return 0 jika EOF. */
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

static int bacaPilihan(const char *prompt, int min, int max, int *out)
{
    char buf[32], *end;
    long v;
    for (;;) {
        if (!bacaBaris(prompt, buf, sizeof buf)) return 0;
        v = strtol(buf, &end, 10);
        if (end != buf && *end == '\0' && v >= min && v <= max) { *out = (int)v; return 1; }
        printf("Pilih angka %d-%d.\n", min, max);
    }
}

/* Periode "MM-YYYY": 7 karakter, bulan 01-12 */
static int periodeValid(const char *p)
{
    int i, bulan;
    if (!p || strlen(p) != 7 || p[2] != '-') return 0;
    for (i = 0; i < 7; i++)
        if (i != 2 && !isdigit((unsigned char)p[i])) return 0;
    bulan = (p[0] - '0') * 10 + (p[1] - '0');
    return bulan >= 1 && bulan <= 12;
}

/* Kombinasi jenis & tipe yang diizinkan. Hari kerja hanya untuk tenaga kerja. */
static int kombinasiValid(JenisBiaya j, TipeNilaiBiaya t)
{
    if (t == NILAI_RUPIAH) return 1;
    if (t == NILAI_HARI_KERJA) return j == BIAYA_TENAGA_KERJA;
    if (t == NILAI_JUMLAH_BARANG) return j != BIAYA_TENAGA_KERJA;
    return 0;
}

/* Konversi satu catatan ke rupiah. Anggota union dipilih HANYA oleh tipe_nilai. */
int hitungRupiahBiaya(const CatatanBiaya *b, double *hasil)
{
    if (!b || !hasil || !kombinasiValid(b->jenis, b->tipe_nilai)) return 0;
    switch (b->tipe_nilai) {
    case NILAI_RUPIAH:
        *hasil = (double)b->nilai.biaya_rupiah;
        return 1;
    case NILAI_HARI_KERJA:
        *hasil = (double)b->nilai.jumlah_hari_kerja * (double)b->tarif_satuan;
        return 1;
    case NILAI_JUMLAH_BARANG:
        *hasil = (double)b->nilai.jumlah_barang * (double)b->tarif_satuan;
        return 1;
    }
    return 0;
}

static int cocok(const CatatanBiaya *b, int id_tanaman, const char *periode)
{
    if (b->id_tanaman != id_tanaman) return 0;
    if (periode && periode[0] != '\0' && strcmp(b->periode, periode) != 0) return 0;
    return 1;
}

/* Total biaya per tanaman; periode NULL/"" = semua periode. API untuk laporan.c. */
double hitungTotalBiaya(const NodeBiaya *head, int id_tanaman, const char *periode)
{
    double total = 0, r;
    const NodeBiaya *n;
    for (n = head; n; n = n->next)
        if (cocok(&n->data, id_tanaman, periode) && hitungRupiahBiaya(&n->data, &r))
            total += r;
    return total;
}

static int idBiayaBerikut(const NodeBiaya *head)
{
    int mx = 0;
    for (; head; head = head->next)
        if (head->data.id_biaya > mx) mx = head->data.id_biaya;
    return mx + 1;
}

void tambahBiaya(NodeBiaya **head, NodeTanaman *tanaman)
{
    CatatanBiaya c;
    NodeBiaya *node, *t;
    double v, tarif = 0, rupiah;
    int id, jenis, mode;
    char buf[64], rp[40];

    if (!head) return;
    memset(&c, 0, sizeof c);

    if (!bacaPilihan("ID Tanaman : ", 1, 2147483647, &id)) return;
    if (!cariTanaman(tanaman, id)) { printf("Tanaman ID %d tidak ditemukan. Biaya dibatalkan.\n", id); return; }
    c.id_tanaman = id;

    do {
        if (!bacaBaris("Periode panen (MM-YYYY): ", buf, sizeof buf)) return;
        if (!periodeValid(buf)) printf("Format periode salah.\n");
    } while (!periodeValid(buf));
    strcpy(c.periode, buf);

    printf("Jenis biaya: 1.Bibit 2.Pupuk 3.Tenaga Kerja 4.Lainnya\n");
    if (!bacaPilihan("Pilih jenis: ", 1, 4, &jenis)) return;
    c.jenis = (JenisBiaya)(jenis - 1);

    if (c.jenis == BIAYA_TENAGA_KERJA)
        printf("Dasar hitung: 1.Rupiah langsung 2.Hari kerja x upah/hari\n");
    else
        printf("Dasar hitung: 1.Rupiah langsung 2.Jumlah barang x harga/unit\n");
    if (!bacaPilihan("Pilih dasar: ", 1, 2, &mode)) return;

    if (mode == 1) {
        c.tipe_nilai = NILAI_RUPIAH;
        if (!bacaAngkaPositif("Biaya (Rp): ", &v)) return;
        c.nilai.biaya_rupiah = (float)v;           /* anggota aktif: biaya_rupiah */
    } else if (c.jenis == BIAYA_TENAGA_KERJA) {
        c.tipe_nilai = NILAI_HARI_KERJA;
        if (!bacaAngkaPositif("Jumlah hari kerja (bulat): ", &v)) return;
        if (v != (double)(int)v) { printf("Hari kerja harus bilangan bulat. Dibatalkan.\n"); return; }
        c.nilai.jumlah_hari_kerja = (int)v;        /* anggota aktif: jumlah_hari_kerja */
        if (!bacaAngkaPositif("Upah per hari (Rp): ", &tarif)) return;
        c.tarif_satuan = (float)tarif;
    } else {
        c.tipe_nilai = NILAI_JUMLAH_BARANG;
        if (!bacaAngkaPositif("Jumlah barang: ", &v)) return;
        c.nilai.jumlah_barang = (float)v;          /* anggota aktif: jumlah_barang */
        if (!bacaAngkaPositif("Harga per unit (Rp): ", &tarif)) return;
        c.tarif_satuan = (float)tarif;
    }

    if (!bacaBaris("Keterangan: ", buf, sizeof buf)) return;
    strncpy(c.keterangan, buf, sizeof c.keterangan - 1);

    if (!hitungRupiahBiaya(&c, &rupiah)) { printf("Data biaya tidak konsisten. Dibatalkan.\n"); return; }

    node = (NodeBiaya *)malloc(sizeof *node);
    if (!node) { printf("Memori tidak cukup.\n"); return; }
    c.id_biaya = idBiayaBerikut(*head);
    node->data = c;
    node->next = NULL;
    if (!*head) *head = node;
    else { for (t = *head; t->next; t = t->next) ; t->next = node; }

    formatRupiah(rupiah, rp, sizeof rp);
    printf("Biaya berhasil dicatat (ID %d), nilai %s.\n", c.id_biaya, rp);
}

void tampilkanRincianBiaya(const NodeBiaya *head, int id_tanaman, const char *periode)
{
    const NodeBiaya *n;
    double sub[JUMLAH_JENIS_BIAYA] = {0}, r, total = 0;
    int ada = 0, i;
    char rp[40];

    printf("\n--- Rincian Biaya Tanaman %d%s%s ---\n", id_tanaman,
           (periode && periode[0]) ? " periode " : "", (periode && periode[0]) ? periode : "");
    for (n = head; n; n = n->next) {
        const CatatanBiaya *b = &n->data;
        if (!cocok(b, id_tanaman, periode)) continue;
        if (!hitungRupiahBiaya(b, &r)) { printf("#%d data tidak konsisten, dilewati.\n", b->id_biaya); continue; }
        ada = 1;
        sub[b->jenis] += r;
        total += r;
        formatRupiah(r, rp, sizeof rp);
        printf("#%-3d %-8s %-13s %-20s ", b->id_biaya, b->periode, namaJenis(b->jenis), b->keterangan);
        switch (b->tipe_nilai) {          /* baca anggota union sesuai tag */
        case NILAI_RUPIAH:        printf("langsung"); break;
        case NILAI_HARI_KERJA:    printf("%d hari x %.0f", b->nilai.jumlah_hari_kerja, b->tarif_satuan); break;
        case NILAI_JUMLAH_BARANG: printf("%.2f x %.0f", b->nilai.jumlah_barang, b->tarif_satuan); break;
        }
        printf(" = %s\n", rp);
    }
    if (!ada) { printf("Belum ada data biaya.\n"); return; }
    for (i = 0; i < JUMLAH_JENIS_BIAYA; i++) {
        formatRupiah(sub[i], rp, sizeof rp);
        printf("Subtotal %-13s: %s\n", namaJenis((JenisBiaya)i), rp);
    }
    formatRupiah(total, rp, sizeof rp);
    printf("TOTAL BIAYA PRODUKSI    : %s\n", rp);
}

void tampilkanRekapBiaya(const NodeBiaya *head, const NodeTanaman *tanaman)
{
    const NodeTanaman *t;
    const NodeBiaya *n;
    double sub[JUMLAH_JENIS_BIAYA], r, total, grand = 0;
    int i;
    char rp[40];

    printf("\n===== REKAP BIAYA PRODUKSI =====\n");
    for (t = tanaman; t; t = t->next) {
        for (i = 0; i < JUMLAH_JENIS_BIAYA; i++) sub[i] = 0;
        total = 0;
        for (n = head; n; n = n->next)
            if (n->data.id_tanaman == t->data.id && hitungRupiahBiaya(&n->data, &r)) {
                sub[n->data.jenis] += r;
                total += r;
            }
        printf("[%d] %s\n", t->data.id, t->data.nama);
        for (i = 0; i < JUMLAH_JENIS_BIAYA; i++) {
            formatRupiah(sub[i], rp, sizeof rp);
            printf("   %-13s: %s\n", namaJenis((JenisBiaya)i), rp);
        }
        formatRupiah(total, rp, sizeof rp);
        printf("   %-13s: %s\n", "TOTAL", rp);
        grand += total;
    }
    formatRupiah(grand, rp, sizeof rp);
    printf("TOTAL SEMUA TANAMAN: %s\n", rp);
}

void bebaskanDaftarBiaya(NodeBiaya **head)
{
    NodeBiaya *n, *next;
    if (!head) return;
    for (n = *head; n; n = next) { next = n->next; free(n); }
    *head = NULL;
}