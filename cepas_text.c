#include "cepas_text.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define RAW_BYTES_PER_ROW 8

typedef struct {
    char* out;
    size_t size;
    size_t len;
} Text;

static void add(Text* t, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(&t->out[t->len], t->size - t->len, fmt, args);
    va_end(args);
    if(n > 0) t->len += (size_t)n;
    if(t->len >= t->size) t->len = t->size - 1;
}

void cepas_format_date(uint32_t wallclock, char* out, size_t out_size) {
    static const char* const months[] = {
        "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec", "Jan", "Feb"};
    /* Days since 1 March 1600: a leap day is then the last day of its year. */
    uint32_t days = wallclock / 86400 + 135080;
    uint32_t day = days % 146097;
    uint32_t year = (day - day / 1460 + day / 36524 - day / 146096) / 365;
    day -= 365 * year + year / 4 - year / 100;
    uint32_t month = (5 * day + 2) / 153;
    day -= (153 * month + 2) / 5;
    year += 1600 + days / 146097 * 400 + (month >= 10);
    snprintf(out, out_size, "%u %s %u", (unsigned)day + 1, months[month], (unsigned)year);
}

void cepas_format_time(uint32_t wallclock, char* out, size_t out_size) {
    unsigned minutes = wallclock / 60 % 1440;
    snprintf(out, out_size, "%02u:%02u", minutes / 60, minutes % 60);
}

static void add_days(Text* t, const char* label, uint16_t days) {
    char date[16];
    cepas_format_date(cepas_days_to_wallclock(days), date, sizeof(date));
    add(t, "%s: %s\n", label, date);
}

static void add_amount(Text* t, const char* label, int32_t cents) {
    char amount[16];
    cepas_format_amount(cents, false, amount, sizeof(amount));
    add(t, "%s: %s\n", label, amount);
}

static void add_id(Text* t, const char* label, const uint8_t* data, size_t len) {
    add(t, "%s:\n\e*", label);
    for(size_t i = 0; i < len; i++)
        add(t, "%02X", data[i]);
    add(t, "\n");
}

void cepas_format_info(
    const CepasCard* card,
    bool expired,
    const char* file,
    const char* saved,
    char* out,
    size_t out_size) {
    const CepasPurse* p = &card->purse;
    Text t = {.out = out, .size = out_size};
    char buf[24];

    add(&t, "\e#%s\n", cepas_issuer_name(card->issuer));
    if(file[0]) add(&t, "File: %.40s\nSaved: %.20s\n", file, saved);

    cepas_format_can(p->can, buf, sizeof(buf));
    add(&t, "Card number:\n\e*%s\n", buf);
    add_amount(&t, "Balance", p->balance);
    add(&t, "Purse: %s\n", p->status & CEPAS_STATUS_ENABLED ? "enabled" : "disabled");
    if(p->status & CEPAS_STATUS_AUTOLOAD) {
        add_amount(&t, "Auto-load", p->autoload);
    } else {
        add(&t, "Auto-load: off\n");
    }
    add_days(&t, expired ? "Expired" : "Expires", p->expiry_days);
    add_days(&t, "Issued", p->creation_days);

    if(card->history == CepasHistoryMissing) {
        add(&t, "History: not read\n");
    } else {
        add(&t,
            "History: %u%s\n",
            (unsigned)card->txn_count,
            card->history == CepasHistoryPartial ? " (incomplete)" : "");
    }
    add(&t, "Log records: %u\n", p->log_count);
    if(p->has_last_txn) {
        CepasTxnText text;
        cepas_txn_describe(&p->last_txn, &text);
        cepas_format_amount(p->last_txn.amount, true, buf, sizeof(buf));
        add(&t, "Last: %s %s\n", text.kind, buf);
        uint32_t when = cepas_time_to_wallclock(p->last_txn.time);
        cepas_format_date(when, buf, sizeof(buf));
        add(&t, "%s, ", buf);
        cepas_format_time(when, buf, sizeof(buf));
        add(&t, "%s\n", buf);
    }

    add_id(&t, "UID", card->uid, card->uid_len);
    add_id(&t, "CSN", p->csn, sizeof(p->csn));
    add(&t, "CEPAS version: %u\nStatus byte: %02X", p->version, p->status);
}

static void add_rows(Text* t, const uint8_t* data, size_t len) {
    for(size_t i = 0; i < len; i++) {
        bool row_ends = i % RAW_BYTES_PER_ROW == RAW_BYTES_PER_ROW - 1 || i == len - 1;
        add(t, "%02X%s", data[i], row_ends ? "\n" : i % 2 ? " " : "");
    }
}

void cepas_format_raw(const CepasCard* card, char* out, size_t out_size) {
    Text t = {.out = out, .size = out_size};
    add(&t, "Purse (%u bytes)\n", (unsigned)card->raw_purse_len);
    add_rows(&t, card->raw_purse, card->raw_purse_len);
    if(card->history == CepasHistoryMissing) {
        add(&t, "\nHistory not read\n");
    } else {
        add(&t, "\nHistory (%u bytes)\n", (unsigned)card->raw_history_len);
        add_rows(&t, card->raw_history, card->raw_history_len);
    }
    add(&t, "\nUID\n");
    add_rows(&t, card->uid, card->uid_len);
}

void cepas_default_name(const CepasCard* card, unsigned suffix, char* out, size_t out_size) {
    const uint8_t* can = card->purse.can;
    if(suffix) {
        snprintf(out, out_size, "CEPAS_%02X%02X_%u", can[6], can[7], suffix);
    } else {
        snprintf(out, out_size, "CEPAS_%02X%02X", can[6], can[7]);
    }
}

const char* cepas_name_error(const char* name) {
    size_t len = strlen(name);
    if(len == 0) return "Enter\na name";
    for(size_t i = 0; i < len; i++) {
        if(!isalnum((unsigned char)name[i]) && !strchr("_-. ", name[i]))
            return "Invalid\ncharacter";
    }
    if(strchr(". ", name[0])) return "No . or\nspace at\nstart";
    if(strchr(". ", name[len - 1])) return "No . or\nspace at\nend";
    return NULL;
}
