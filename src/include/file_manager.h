#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include "data.h"

/* Menu 11 & Saat Startup: File Processing (F15) */
void muatSemuaData(SistemFarmCare *app);
void simpanSemuaData(SistemFarmCare *app);

/* Pembersihan Memori (free semua node Linked List & Stack) */
void bebaskanSemuaMemori(SistemFarmCare *app);

/* Fungsi Bantu Input agar scanf/fgets tidak melompat */
void bersihkanBufferInput(void);

#endif