#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include "include/utility.h"

/* =========================================================
 * 1. PEMFORMATAN MATA UANG RUPIAH
 * ========================================================= */
void formatRupiah(double nilai, char *buffer, size_t ukuran_buffer) {
    if (buffer == NULL || ukuran_buffer == 0) {
        return;
    }

    int negatif = (nilai < 0);
    double nilai_absolut = negatif ? -nilai : nilai;

    /* Pembulatan ke bilangan bulat terdekat tanpa perlu math.h */
    unsigned long long angka = (unsigned long long)(nilai_absolut + 0.5);

    /* Ubah angka ke string digit polos terlebih dahulu */
    char digit[32];
    snprintf(digit, sizeof(digit), "%llu", angka);

    /* Sisipkan titik pemisah ribuan setiap 3 digit dari kanan */
    char hasil_titik[48];
    size_t panjang = strlen(digit);
    size_t idx = 0;

    for (size_t i = 0; i < panjang; i++) {
        hasil_titik[idx++] = digit[i];
        size_t sisa = panjang - 1 - i;
        if (sisa > 0 && sisa % 3 == 0) {
            hasil_titik[idx++] = '.';
        }
    }
    hasil_titik[idx] = '\0';

    /* Gabungkan prefiks tanda minus (jika ada) dan "Rp " */
    if (negatif && angka > 0) {
        snprintf(buffer, ukuran_buffer, "-Rp %s", hasil_titik);
    } else {
        snprintf(buffer, ukuran_buffer, "Rp %s", hasil_titik);
    }
}

/* =========================================================
 * 2. PEMBACAAN INPUT AMAN & SANITASI TEKS
 * ========================================================= */
void bersihkanBufferInput(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        /* Membuang sisa karakter pada baris sebelumnya */
    }
}

int bacaBaris(char *buffer, size_t ukuran_buffer) {
    if (buffer == NULL || ukuran_buffer == 0) {
        return 0;
    }

    if (fgets(buffer, (int)ukuran_buffer, stdin) == NULL) {
        buffer[0] = '\0';
        return 0;
    }

    /* Cek apakah newline '\n' ikut terbaca */
    char *pos_newline = strchr(buffer, '\n');
    if (pos_newline != NULL) {
        *pos_newline = '\0';
    } else {
        /* Input melebihi ukuran buffer: buang sisanya di stdin */
        bersihkanBufferInput();
    }

    /* Hapus '\r' di akhir jika program membaca file uji berformat Windows (CRLF) */
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\r') {
        buffer[len - 1] = '\0';
    }

    return 1;
}

void sanitasiTeks(char *teks) {
    if (teks == NULL) {
        return;
    }

    /* 1. Lewati spasi di awal string */
    char *awal = teks;
    while (*awal != '\0' && isspace((unsigned char)*awal)) {
        awal++;
    }

    /* Jika seluruh isi hanya spasi, jadikan string kosong */
    if (*awal == '\0') {
        teks[0] = '\0';
        return;
    }

    /* Geser isi string ke indeks 0 jika ada spasi di depan */
    if (awal != teks) {
        memmove(teks, awal, strlen(awal) + 1);
    }

    /* 2. Hapus spasi di akhir string */
    size_t len = strlen(teks);
    while (len > 0 && isspace((unsigned char)teks[len - 1])) {
        teks[len - 1] = '\0';
        len--;
    }

    /* 3. Ganti delimiter '|' menjadi '/' agar aman untuk file CSV/pipe-delimited */
    for (size_t i = 0; i < len; i++) {
        if (teks[i] == '|') {
            teks[i] = '/';
        }
    }
}

/* =========================================================
 * 3. VALIDASI INPUT TEKS, ANGKA, & KONFIRMASI
 * ========================================================= */
void inputTeksWajib(const char *prompt, char *buffer, size_t ukuran_buffer) {
    while (1) {
        printf("%s", prompt);
        if (!bacaBaris(buffer, ukuran_buffer)) {
            printf("Terjadi kesalahan saat membaca input. Silakan coba lagi.\n");
            continue;
        }

        sanitasiTeks(buffer);
        if (strlen(buffer) == 0) {
            printf("Input tidak boleh kosong. Silakan isi kembali.\n");
            continue;
        }

        return;
    }
}

int inputInt(const char *prompt, int min, int max) {
    char buffer[64];

    while (1) {
        printf("%s", prompt);
        if (!bacaBaris(buffer, sizeof(buffer))) {
            continue;
        }

        sanitasiTeks(buffer);
        if (strlen(buffer) == 0) {
            printf("Input tidak boleh kosong. Masukkan angka bulat.\n");
            continue;
        }

        char *endptr = NULL;
        errno = 0;
        long nilai = strtol(buffer, &endptr, 10);

        /* Pastikan seluruh karakter adalah angka valid dan tidak overflow */
        if (endptr == buffer || *endptr != '\0' || errno == ERANGE) {
            printf("Input tidak valid. Harap masukkan angka bulat saja.\n");
            continue;
        }

        if (nilai < min || nilai > max) {
            printf("Nilai harus berada di antara %d sampai %d.\n", min, max);
            continue;
        }

        return (int)nilai;
    }
}

float inputFloat(const char *prompt, float min, float max) {
    char buffer[64];

    while (1) {
        printf("%s", prompt);
        if (!bacaBaris(buffer, sizeof(buffer))) {
            continue;
        }

        sanitasiTeks(buffer);
        if (strlen(buffer) == 0) {
            printf("Input tidak boleh kosong. Masukkan angka.\n");
            continue;
        }

        char *endptr = NULL;
        errno = 0;
        float nilai = strtof(buffer, &endptr);

        /* Validasi format angka desimal (gunakan titik, misal 12.5) */
        if (endptr == buffer || *endptr != '\0' || errno == ERANGE) {
            printf("Input tidak valid. Masukkan angka (gunakan titik untuk desimal, misal 12.5).\n");
            continue;
        }

        if (!(nilai >= min && nilai <= max)) {
            printf("Nilai harus berada di antara %.2f sampai %.2f.\n", min, max);
            continue;
        }

        return nilai;
    }
}

int inputKonfirmasi(const char *prompt) {
    char buffer[16];

    while (1) {
        printf("%s (y/n): ", prompt);
        if (!bacaBaris(buffer, sizeof(buffer))) {
            continue;
        }

        sanitasiTeks(buffer);
        if (strlen(buffer) == 1) {
            char jawab = (char)tolower((unsigned char)buffer[0]);
            if (jawab == 'y') {
                return 1;
            }
            if (jawab == 'n') {
                return 0;
            }
        }

        printf("Pilihan tidak valid. Ketik 'y' untuk Ya atau 'n' untuk Tidak.\n");
    }
}

/* =========================================================
 * 4. VALIDASI TANGGAL & TAHUN KABISAT (DD-MM-YYYY)
 * ========================================================= */
int isTahunKabisat(int tahun) {
    return (tahun % 4 == 0 && tahun % 100 != 0) || (tahun % 400 == 0);
}

int validasiTanggal(const char *tanggal) {
    if (tanggal == NULL || strlen(tanggal) != 10) {
        return 0;
    }

    /* Cek pemisah tanda strip pada posisi indeks 2 dan 5 */
    if (tanggal[2] != '-' || tanggal[5] != '-') {
        return 0;
    }

    /* Cek semua posisi angka harus berupa digit 0-9 */
    int indeks_digit[8] = {0, 1, 3, 4, 6, 7, 8, 9};
    for (int i = 0; i < 8; i++) {
        if (!isdigit((unsigned char)tanggal[indeks_digit[i]])) {
            return 0;
        }
    }

    /* Ekstrak nilai hari, bulan, dan tahun */
    int hari  = (tanggal[0] - '0') * 10 + (tanggal[1] - '0');
    int bulan = (tanggal[3] - '0') * 10 + (tanggal[4] - '0');
    int tahun = (tanggal[6] - '0') * 1000 +
                (tanggal[7] - '0') * 100 +
                (tanggal[8] - '0') * 10 +
                (tanggal[9] - '0');

    if (tahun < TAHUN_MIN || tahun > TAHUN_MAX) {
        return 0;
    }
    if (bulan < 1 || bulan > 12) {
        return 0;
    }

    const int hari_per_bulan[12] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    int max_hari = hari_per_bulan[bulan - 1];
    if (bulan == 2 && isTahunKabisat(tahun)) {
        max_hari = 29;
    }

    return (hari >= 1 && hari <= max_hari);
}

void inputTanggal(const char *prompt, char *buffer, size_t ukuran_buffer) {
    if (buffer == NULL || ukuran_buffer < 11) {
        return;
    }

    while (1) {
        printf("%s", prompt);
        if (!bacaBaris(buffer, ukuran_buffer)) {
            continue;
        }

        sanitasiTeks(buffer);
        if (validasiTanggal(buffer)) {
            return;
        }

        printf("Tanggal tidak valid. Gunakan format DD-MM-YYYY (tahun %d-%d) yang benar secara kalender.\n",
               TAHUN_MIN, TAHUN_MAX);
    }
}