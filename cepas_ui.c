#include "cepas_ui.h"

#include <furi.h>
#include <gui/view_holder.h>
#include <gui/modules/popup.h>
#include <gui/modules/submenu.h>
#include <gui/modules/text_box.h>
#include <gui/modules/widget.h>

#define POPUP_MS 1500

struct CepasUi {
    ViewHolder* holder;
    FuriSemaphore* closed;
    int32_t result;
};

static void close_with(CepasUi* ui, int32_t result) {
    ui->result = result;
    furi_semaphore_release(ui->closed);
}

static void back_callback(void* context) {
    close_with(context, -1);
}

static void done_callback(void* context) {
    close_with(context, 0);
}

static void menu_callback(void* context, uint32_t index) {
    close_with(context, (int32_t)index);
}

static int32_t show(CepasUi* ui, View* view) {
    furi_semaphore_acquire(ui->closed, 0);
    view_holder_set_view(ui->holder, view);
    furi_semaphore_acquire(ui->closed, FuriWaitForever);
    view_holder_set_view(ui->holder, NULL);
    return ui->result;
}

CepasUi* cepas_ui_alloc(Gui* gui) {
    CepasUi* ui = malloc(sizeof(CepasUi));
    ui->closed = furi_semaphore_alloc(1, 0);
    ui->holder = view_holder_alloc();
    view_holder_set_back_callback(ui->holder, back_callback, ui);
    view_holder_attach_to_gui(ui->holder, gui);
    return ui;
}

void cepas_ui_free(CepasUi* ui) {
    view_holder_free(ui->holder);
    furi_semaphore_free(ui->closed);
    free(ui);
}

int32_t cepas_ui_menu(CepasUi* ui, const char* const* labels, size_t count, uint32_t selected) {
    Submenu* submenu = submenu_alloc();
    for(size_t i = 0; i < count; i++)
        submenu_add_item(submenu, labels[i], i, menu_callback, ui);
    submenu_set_selected_item(submenu, selected);
    int32_t result = show(ui, submenu_get_view(submenu));
    submenu_free(submenu);
    return result;
}

void cepas_ui_text(CepasUi* ui, const char* text) {
    Widget* widget = widget_alloc();
    widget_add_text_scroll_element(widget, 0, 0, 128, 64, text);
    show(ui, widget_get_view(widget));
    widget_free(widget);
}

void cepas_ui_hex(CepasUi* ui, const char* text) {
    TextBox* text_box = text_box_alloc();
    text_box_set_font(text_box, TextBoxFontHex);
    text_box_set_text(text_box, text);
    show(ui, text_box_get_view(text_box));
    text_box_free(text_box);
}

void cepas_ui_popup(CepasUi* ui, const char* header, const char* text) {
    Popup* popup = popup_alloc();
    popup_set_header(popup, header, 64, 20, AlignCenter, AlignCenter);
    popup_set_text(popup, text, 64, 38, AlignCenter, AlignCenter);
    popup_set_context(popup, ui);
    popup_set_callback(popup, done_callback);
    popup_set_timeout(popup, POPUP_MS);
    popup_enable_timeout(popup);
    show(ui, popup_get_view(popup));
    popup_free(popup);
}

bool cepas_ui_name(
    CepasUi* ui,
    const char* header,
    char* name,
    size_t name_size,
    TextInputValidatorCallback validator,
    void* validator_context) {
    TextInput* text_input = text_input_alloc();
    text_input_set_header_text(text_input, header);
    text_input_set_result_callback(text_input, done_callback, ui, name, name_size, true);
    text_input_set_validator(text_input, validator, validator_context);
    int32_t result = show(ui, text_input_get_view(text_input));
    text_input_free(text_input);
    return result == 0;
}
