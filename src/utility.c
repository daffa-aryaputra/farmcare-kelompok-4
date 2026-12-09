#include "include/utility.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Mengubah nilai numerik menjadi format mata uang Rupiah, misal "Rp 1.200.000" */
void formatRupiah(double nilai, char *buffer, size_t ukuran_buffer) {
    if (buffer == NULL || ukuran_buffer == 0) {
        return;
    }

    int negatif = 0;
    double nilai_absolut = nilai;

    if (nilai_absolut < 0.0) {
        negatif = 1;
        nilai_absolut = -nilai_absolut;
    }

    /* Bulatkan ke bilangan bulat terdekat tanpa memerlukan library <math.h> */
    unsigned long long bulat = (unsigned long long)(nilai_absolut + 0.5);
    if (bulat == 0) {
        negatif = 0; /* Hindari tampilan "-Rp 0" */
    }

    char angka_mentah[32];
    char angka_format[48];
    snprintf(angka_mentah, sizeof(angka_mentah), "%llu", bulat);

    size_t panjang = strlen(angka_mentah);
    size_t idx_tulis = 0;

    /* Sisipkan titik pemisah ribuan setiap 3 digit dari kanan */
    for (size_t i = 0; i < panjang; i++) {
        if (i > 0 && (panjang - i) % 3 == 0) {
            angka_format[idx_tulis++] = '.';
        }
        angka_format[idx_tulis++] = angka_mentah[i];
    }
    angka_format[idx_tulis] = '\0';

    if (negatif) {
        snprintf(buffer, ukuran_buffer, "-Rp %s", angka_format);
    } else {
        snprintf(buffer, ukuran_buffer, "Rp %s", angka_format);
    }
}

/* Membuang sisa karakter pada stream stdin hingga newline atau EOF */
void bersihkanBufferInput(void) {
    int karakter;
    while ((karakter = getchar()) != '\n' && karakter != EOF) {
        /* Sengaja dikosongkan untuk menguras sisa buffer */
    }
}

/* Membaca satu baris input secara aman; mengembalikan 1 jika berhasil, 0 jika gagal/EOF */
int bacaBaris(char *buffer, size_t ukuran_buffer) {
    if (buffer == NULL || ukuran_buffer == 0) {
        return 0;
    }

    if (fgets(buffer, (int)ukuran_buffer, stdin) == NULL) {
        buffer[0] = '\0';
        return 0;
    }

    size_t panjang = strlen(buffer);
    if (panjang > 0 && buffer[panjang - 1] == '\n') {
        buffer[panjang - 1] = '\0';
        /* Hapus '\r' jika input berasal dari Windows (CRLF) */
        if (panjang >= 2 && buffer[panjang - 2] == '\r') {
            buffer[panjang - 2] = '\0';
        }
    } else if (!feof(stdin)) {
        /* Input melebihi kapasitas buffer, buang sisa karakter agar tidak bocor ke input berikutnya */
        bersihkanBufferInput();
    }

    return 1;
}

/* Menghapus spasi di awal/akhir teks dan mengganti '|' menjadi '/' */
void sanitasiTeks(char *teks) {
    if (teks == NULL) {
        return;
    }

    /* Cari posisi karakter pertama yang bukan spasi/tab */
    size_t awal = 0;
    while (teks[awal] != '\0' && isspace((unsigned char)teks[awal])) {
        awal++;
    }

    /* Geser isi string ke indeks 0 jika terdapat spasi di depan */
    size_t panjang = strlen(teks + awal);
    if (awal > 0) {
        memmove(teks, teks + awal, panjang + 1);
    }

    /* Hapus spasi/tab di belakang string */
    while (panjang > 0 && isspace((unsigned char)teks[panjang - 1])) {
        teks[panjang - 1] = '\0';
        panjang--;
    }

    /* Ganti karakter '|' agar tidak merusak pemisah kolom saat simpan ke file */
    for (size_t i = 0; i < panjang; i++) {
        if (teks[i] == '|') {
            teks[i] = '/';
        }
    }
}

/* Meminta input teks wajib (tidak boleh kosong) yang otomatis disanitasi */
void inputTeksWajib(const char *prompt, char *buffer, size_t ukuran_buffer) {
    if (buffer == NULL || ukuran_buffer == 0) {
        return;
    }

    while (1) {
        if (prompt != NULL) {
            printf("%s", prompt);
        }

        if (!bacaBaris(buffer, ukuran_buffer)) {
            buffer[0] = '\0';
            printf("\n[!] Input terhenti (EOF).\n");
            return;
        }

        sanitasiTeks(buffer);

        if (buffer[0] == '\0') {
            printf("[!] Input tidak boleh kosong. Silakan coba lagi.\n");
            continue;
        }

        return;
    }
}

/* Meminta input bilangan bulat dalam rentang [min, max] */
int inputInt(const char *prompt, int min, int max) {
    char baris[64];

    while (1) {
        if (prompt != NULL) {
            printf("%s", prompt);
        }

        if (!bacaBaris(baris, sizeof(baris))) {
            printf("\n[!] Input terhenti (EOF). Menggunakan nilai batas bawah (%d).\n", min);
            return min;
        }

        sanitasiTeks(baris);
        if (baris[0] == '\0') {
            printf("[!] Input tidak boleh kosong. Masukkan angka %d sampai %d.\n", min, max);
            continue;
        }

        errno = 0;
        char *akhir = NULL;
        long nilai = strtol(baris, &akhir, 10);

        /* Pastikan seluruh teks adalah angka valid dan tidak overflow */
        if (errno == ERANGE || akhir == baris || *akhir != '\0') {
            printf("[!] Input harus berupa bilangan bulat yang valid.\n");
            continue;
        }

        if (nilai < (long)min || nilai > (long)max) {
            printf("[!] Nilai harus berada di antara %d sampai %d.\n", min, max);
            continue;
        }

        return (int)nilai;
    }
}

/* Meminta input bilangan desimal dalam rentang [min, max] */
float inputFloat(const char *prompt, float min, float max) {
    char baris[64];

    while (1) {
        if (prompt != NULL) {
            printf("%s", prompt);
        }

        if (!bacaBaris(baris, sizeof(baris))) {
            printf("\n[!] Input terhenti (EOF). Menggunakan nilai batas bawah (%.2f).\n", min);
            return min;
        }

        sanitasiTeks(baris);
        if (baris[0] == '\0') {
            printf("[!] Input tidak boleh kosong. Masukkan angka %.2f sampai %.2f.\n", min, max);
            continue;
        }

        errno = 0;
        char *akhir = NULL;
        float nilai = strtof(baris, &akhir);

        if (errno == ERANGE || akhir == baris || *akhir != '\0') {
            printf("[!] Input harus berupa angka desimal valid (gunakan titik, misal 12.5).\n");
            continue;
        }

        /* Bentuk negasi ini sekaligus menolak nilai NaN */
        if (!(nilai >= min && nilai <= max)) {
            printf("[!] Nilai harus berada di antara %.2f sampai %.2f.\n", min, max);
            continue;
        }

        return nilai;
    }
}

/* Meminta konfirmasi y/n; mengembalikan 1 jika 'y', 0 jika 'n' */
int inputKonfirmasi(const char *prompt) {
    char baris[16];

    while (1) {
        if (prompt != NULL) {
            printf("%s", prompt);
        }

        if (!bacaBaris(baris, sizeof(baris))) {
            printf("\n[!] Input terhenti (EOF). Membatalkan konfirmasi.\n");
            return 0;
        }

        sanitasiTeks(baris);

        if (strlen(baris) == 1) {
            int huruf = tolower((unsigned char)baris[0]);
            if (huruf == 'y') {
                return 1;
            }
            if (huruf == 'n') {
                return 0;
            }
        }

        printf("[!] Masukkan hanya huruf 'y' (ya) atau 'n' (tidak).\n");
    }
}

/* Mengembalikan 1 jika tahun kabisat, 0 jika bukan */
int isTahunKabisat(int tahun) {
    return ((tahun % 4 == 0 && tahun % 100 != 0) || (tahun % 400 == 0)) ? 1 : 0;
}

/* Memeriksa format DD-MM-YYYY, rentang tahun, dan keabsahan jumlah hari */
int validasiTanggal(const char *tanggal) {
    if (tanggal == NULL || strlen(tanggal) != 10) {
        return 0;
    }

    /* Cek pemisah tanda hubung pada indeks ke-2 dan ke-5 */
    if (tanggal[2] != '-' || tanggal[5] != '-') {
        return 0;
    }

    /* Cek seluruh posisi selain '-' harus berupa digit angka */
    for (int i = 0; i < 10; i++) {
        if (i == 2 || i == 5) {
            continue;
        }
        if (!isdigit((unsigned char)tanggal[i])) {
            return 0;
        }
    }

    int hari = (tanggal[0] - '0') * 10 + (tanggal[1] - '0');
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

    int hari_per_bulan[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maks_hari = hari_per_bulan[bulan - 1];

    if (bulan == 2 && isTahunKabisat(tahun)) {
        maks_hari = 29;
    }

    if (hari < 1 || hari > maks_hari) {
        return 0;
    }

    return 1;
}

/* Meminta input tanggal hingga format DD-MM-YYYY dan kalender valid */
void inputTanggal(const char *prompt, char *buffer, size_t ukuran_buffer) {
    if (buffer == NULL || ukuran_buffer < 11) {
        return;
    }

    /* Buffer sementara lebih besar agar spasi di depan/belakang tidak memotong tanggal */
    char temp[32];

    while (1) {
        if (prompt != NULL) {
            printf("%s", prompt);
        }

        if (!bacaBaris(temp, sizeof(temp))) {
            buffer[0] = '\0';
            printf("\n[!] Input terhenti (EOF).\n");
            return;
        }

        sanitasiTeks(temp);

        if (!validasiTanggal(temp)) {
            printf("[!] Tanggal tidak valid. Gunakan format DD-MM-YYYY (tahun %d-%d).\n",
                   TAHUN_MIN, TAHUN_MAX);
            continue;
        }

        snprintf(buffer, ukuran_buffer, "%s", temp);
        return;
    }
}