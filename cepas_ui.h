#pragma once

#include <gui/gui.h>
#include <gui/modules/text_input.h>

/* Firmware menus and dialogs. Each call blocks until the user is done with the screen. */
typedef struct CepasUi CepasUi;

CepasUi* cepas_ui_alloc(Gui* gui);
void cepas_ui_free(CepasUi* ui);

/* Returns the chosen index, or -1 for Back. */
int32_t cepas_ui_menu(CepasUi* ui, const char* const* labels, size_t count, uint32_t selected);
/* Scrolling text with the markup of widget_add_text_scroll_element. */
void cepas_ui_text(CepasUi* ui, const char* text);
/* Scrolling hex text. */
void cepas_ui_hex(CepasUi* ui, const char* text);
/* Closes by itself. */
void cepas_ui_popup(CepasUi* ui, const char* header, const char* text);
/* Edits name. Returns false for Back. */
bool cepas_ui_name(
    CepasUi* ui,
    const char* header,
    char* name,
    size_t name_size,
    TextInputValidatorCallback validator,
    void* validator_context);
