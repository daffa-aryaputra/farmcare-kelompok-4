#ifndef UTILITY_H
#define UTILITY_H

#include <stddef.h>

/* --- KONSTANTA BATAS TAHUN KALENDER --- */
#define TAHUN_MIN 2000
#define TAHUN_MAX 2100

/* --- PEMFORMATAN MATA UANG --- */
/* Mengubah nilai numerik menjadi string Rupiah, contoh: 1200000 -> "Rp 1.200.000" */
void formatRupiah(double nilai, char *buffer, size_t ukuran_buffer);

/* --- PEMBACAAN & SANITASI INPUT DASAR --- */
/* Membuang sisa karakter di stdin sampai newline atau EOF */
void bersihkanBufferInput(void);

/* Membaca 1 baris input secara aman menggunakan fgets */
int bacaBaris(char *buffer, size_t ukuran_buffer);

/* Menghapus spasi di awal/akhir string dan mengganti '|' menjadi '/' */
void sanitasiTeks(char *teks);

/* --- VALIDASI INPUT PENGGUNA --- */
/* Meminta input teks wajib (tidak boleh kosong) dan otomatis disanitasi */
void inputTeksWajib(const char *prompt, char *buffer, size_t ukuran_buffer);

/* Meminta input bilangan bulat dalam rentang [min, max] */
int inputInt(const char *prompt, int min, int max);

/* Meminta input bilangan desimal dalam rentang [min, max] */
float inputFloat(const char *prompt, float min, float max);

/* Meminta konfirmasi y/n; mengembalikan 1 jika ya, 0 jika tidak */
int inputKonfirmasi(const char *prompt);

/* --- VALIDASI KALENDER (DD-MM-YYYY) --- */
/* Mengembalikan 1 jika tahun kabisat, 0 jika bukan */
int isTahunKabisat(int tahun);

/* Memeriksa format DD-MM-YYYY, tahun 2000-2100, dan jumlah hari valid */
int validasiTanggal(const char *tanggal);

/* Meminta input tanggal hingga format dan kalender valid */
void inputTanggal(const char *prompt, char *buffer, size_t ukuran_buffer);

#endif