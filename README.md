# CEPAS Reader for Flipper Zero

A Flipper Zero app that reads Singapore **EZ-Link** and **NETS FlashPay** stored-value cards (the CEPAS standard). It shows the balance and the recent transaction history. The app only reads the card and never writes to it.

## Screenshots

<table>
  <tr>
    <td align="center"><img src="screenshots/1_main.png" width="384" alt="Main page"><br><b>Balance</b></td>
    <td align="center"><img src="screenshots/2_history.png" width="384" alt="History"><br><b>History</b></td>
  </tr>
  <tr>
    <td align="center"><img src="screenshots/4_detail.png" width="384" alt="Transaction detail"><br><b>Transaction detail</b></td>
    <td align="center"><img src="screenshots/5_scan.png" width="384" alt="Scan screen"><br><b>Scan screen</b></td>
  </tr>
  <tr>
    <td align="center"><img src="screenshots/6_menu.png" width="384" alt="Card menu"><br><b>Card menu</b></td>
    <td align="center"><img src="screenshots/7_card_info.png" width="384" alt="Card Info"><br><b>Card Info</b></td>
  </tr>
</table>

<sub>Screenshots use a made-up demo card.</sub>

## What it shows

- **Main page:** the card name (EZ-Link / NETS FlashPay), the balance, the card number and the expiry month.
- **History** (press Right): up to 30 transactions, each with its type, amount, full station names or bus service, and date and time.
- **Detail** (press OK on a transaction): from/to stations, date and time, and the raw type code.
- **Card menu** (press Left):
  - **Save** the card, or **Rename** / **Delete** a saved one.
  - **Card Info:** auto-load, expiry and issue dates, last transaction, UID and other purse fields.
  - **Raw Data:** the purse and history bytes in hex.

## Controls

| Screen | Button | Action |
|---|---|---|
| Scan | Left | Open a saved card |
| Main | OK | Scan again |
| Main | Left | Card menu |
| Main | Right / Down | Open history |
| History | Up / Down | Move the selection |
| History | OK / Right | Open the transaction detail |
| History / Detail | Back / Left | Go back |
| Main | Back | Exit, or return to the saved cards |

## Saved cards

Saved cards are `.cepas` files in `/ext/apps_data/cepas_reader/`, in the Flipper File Format. They hold the raw bytes from the card, which are decoded again each time the file is opened. Saving never overwrites a file.

The files are not encrypted and contain the full card number and trip history. So does `last_read.txt` in the same folder, a log of the last read that is kept for troubleshooting.

## Install

Download the `.fap` for your firmware from the [Releases](../../releases) page, copy it to `/ext/apps/NFC/` on the Flipper's SD card, then open **Apps → NFC → CEPAS Reader**.

## Build from source

You need [ufbt](https://github.com/flipperdevices/flipperzero-ufbt) (`pip install ufbt`).

```sh
# Momentum firmware SDK (what v1.0 was tested on)
ufbt update --index-url=https://up.momentum-fw.dev/firmware/directory.json --channel=dev
# or the official firmware SDK
ufbt update --channel=release

ufbt          # build -> dist/cepas_reader.fap
ufbt launch   # build, install and start on a Flipper connected by USB
```

The card-reading and card-parsing code has PC unit tests:

```sh
gcc -Wall -Wextra -o test_cepas tests/test_cepas.c cepas.c cepas_stations.c && ./test_cepas
gcc -Wall -Wextra -o test_read tests/test_read.c cepas_read.c cepas.c cepas_stations.c && ./test_read
gcc -Wall -Wextra -o test_text tests/test_text.c cepas_text.c cepas.c cepas_stations.c && ./test_text
```

GitHub Actions runs the tests and builds the `.fap` for Momentum and official firmware on every push. Pushing a `v*` tag publishes a release with all builds attached.

## How it works

Both card types are ISO 14443-4 Type B. The app sends these commands:

| Step | Command (APDU) | Notes |
|---|---|---|
| Select | `00 A4 00 00 02 40 00 00` | NETS cards reply with the name `NEST-CEPAS` |
| Read purse | `90 32 03 00 00` | Accepted by most cards |
| Read purse | `90 32 03 00 00 00` | For cards that reject the first with `67 00` (some NETS FlashPay and older EZ-Link cards) |
| Read purse | `90 32 03 00` | Last try, if the card rejects both |
| Read history | `90 32 03 00 01 <start> 70` | 16-byte records, 7 per request: longer replies may need a second NFC frame and get lost |

A command that times out or gets a garbled reply is sent up to 3 times. If the history can't be read completely, the app still shows the balance and marks the history as incomplete (`2 of 7+`, or "history not read").

Record layouts and transaction types follow [Metrodroid](https://github.com/metrodroid/metrodroid)'s CEPAS implementation. Station codes come from Metrodroid's `data/ezlink/mapping.csv`, with names from public station lists. Times count from 1995-01-01 00:00 Singapore time.

## Files

- `cepas_app.c`: the screens, input handling and NFC communication.
- `cepas_ui.c` / `cepas_ui.h`: the firmware's menus, keyboard and scrolling text.
- `cepas_file.c` / `cepas_file.h`: saving and loading cards.
- `cepas_text.c` / `cepas_text.h`: the Card Info and Raw Data text, dates and file names.
- `cepas_read.c` / `cepas_read.h`: the card commands, retries and history paging.
- `cepas.c` / `cepas.h`: decoding of the purse and history records, and transaction descriptions.
- `cepas_stations.c`: the MRT/LRT station code table.
- `tests/test_cepas.c`: PC unit tests, using real card responses with the card numbers replaced.
- `tests/test_read.c`: PC unit tests of the card read, using a simulated card.
- `tests/test_text.c`: PC unit tests of the texts, dates and file names.

## Limitations

- Accounts on SimplyGo (account-based) cards may be stored on the operator's servers, so a SimplyGo card's on-card balance may be out of date. Not tested.
- Transaction types 0x10 and 0x11 are undocumented. Records marked `TL` show as "Ticket office" (TransitLink).
- Some newer station codes may not be in the table yet; those show as the raw code.
