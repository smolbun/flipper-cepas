#pragma once

#include <furi.h>
#include <storage/storage.h>

#include "cepas.h"

#define CEPAS_FILE_DIR   EXT_PATH("apps_data/cepas_reader")
#define CEPAS_FILE_EXT   ".cepas"
#define CEPAS_SAVED_SIZE 24 /* "2026-12-25 10:20" */

/* Creates the folder. Returns false if the SD card is missing. */
bool cepas_file_prepare(Storage* storage);

FuriString* cepas_file_path(const char* dir, const char* name);
bool cepas_file_exists(Storage* storage, const char* dir, const char* name);

/* Never overwrites a file. */
bool cepas_file_save(Storage* storage, const char* path, const CepasCard* card, const char* saved);
bool cepas_file_load(
    Storage* storage,
    const char* path,
    CepasCard* card,
    char* saved,
    size_t saved_size);
