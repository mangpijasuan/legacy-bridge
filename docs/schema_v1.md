# LegacyBridge Telemetry Record Contract — V1

> **Status:** Locked V1 baseline (defaults applied from Phase 1, Step 1 review).  
> **Nominal payload length:** `44` bytes (excluding record terminator).  
> **Character encoding:** Raw 8-bit bytes (`std::byte` / `uint8_t`); ASCII-transcoded mainframe extract (`0x20`–`0x7E` where printable). **Never** assume null-terminated C-strings.

## 1. Framing & Line Endings

| Case | Rule |
|---|---|
| `CRLF` (`0x0D 0x0A`) | Valid record terminator |
| `LF` (`0x0A`) | Valid record terminator |
| Final record at `EOF` (no terminator) | Valid record terminator |
| Bare `CR` (`0x0D` not followed by `0x0A`) | Reject (`ERROR`: `INVALID_TERMINATOR`) |
| Empty record (`0` payload bytes before EOL) | Reject (`ERROR`: `EMPTY_RECORD`) |
| Truncated record (`1..43` payload bytes) | Reject (`ERROR`: `RECORD_TRUNCATED`) |
| Oversized record (`> 44` payload bytes) | Reject (`ERROR`: `RECORD_OVERSIZED`) |

## 2. Field Layout (0-Indexed, Half-Open `[start, end)`)

| # | Field | Range | Len | Type / Encoding | Validation & Padding Rule |
|---|---|---:|---:|---|---|
| 1 | `record_type` | `[0, 3)` | 3 | ASCII literal | Must equal `"TEL"` exactly |
| 2 | `tracking_id` | `[3, 11)` | 8 | ASCII, left-aligned, right-space-padded | Must trim trailing `0x20` only; trimmed value matches `TRK-[0-9]{1,4}` (no leading/internal spaces, non-empty) |
| 3 | `date` | `[11, 19)` | 8 | ASCII digits `YYYYMMDD` | Strict Gregorian calendar date (leap-year aware; no rollover like `mktime`) |
| 4 | `time` | `[19, 25)` | 6 | ASCII digits `HHMMSS` | `00 <= HH <= 23`, `00 <= MM <= 59`, `00 <= SS <= 59` (`240000` rejected in V1; TZ assumed `UTC`) |
| 5 | `weight` | `[25, 32)` | 7 | Trailing signed zoned decimal (`PIC S9(5)V99`, `scale = 2`) | Bytes `[25, 31)` must be ASCII `'0'..'9'`. Byte `31` must be in overpunch table below. Stored as exact `int64_t` hundredths (never `double`/`float`). |
| 6 | `unit` | `[32, 35)` | 3 | ASCII enum | Must equal `"KGS"` or `"LBS"` |
| 7 | `hub` | `[35, 40)` | 5 | Printable ASCII code | Strict match `[A-Z]{3}[0-9]{2}`; rejects `0x00`, control bytes, and non-ASCII bytes |
| 8 | `sequence` | `[40, 44)` | 4 | ASCII unsigned int | 4 ASCII digits `'0'..'9'`, range `0000..9999` (`uint16_t`) |

## 3. Trailing Signed Overpunch Table (Byte 31)

| Sign | Digit `0` | `1` | `2` | `3` | `4` | `5` | `6` | `7` | `8` | `9` |
|---|---|---|---|---|---|---|---|---|---|---|
| `+` | `{` (`0x7B`) | `A` (`0x41`) | `B` | `C` | `D` | `E` | `F` | `G` | `H` | `I` (`0x49`) |
| `-` | `}` (`0x7D`) | `J` (`0x4A`) | `K` | `L` | `M` | `N` | `O` | `P` | `Q` | `R` (`0x52`) |

- Plain unsigned ASCII digits `'0'..'9'` in byte `31` are **rejected** in V1 strict mode (`INVALID_OVERPUNCH`).
- Negative zero (e.g., `000000}`) normalizes to `0` (`int64_t`) with `WARNING`: `NEGATIVE_ZERO`.
- Negative non-zero weights are **syntactically valid** (`status: "OK"`) and emit `WARNING`: `NEGATIVE_WEIGHT` so downstream systems separate schema validity from domain anomalies.

## 4. Error & Quarantine Contract

- **No fail-fast per complete record:** When payload length is exactly `44` bytes, validate **all** fields and collect every error/warning.
- **Lossless quarantine preservation:** Every quarantined record retains `line_number` (1-based), `byte_offset` (0-based file offset), `raw_hex` (lowercase hex of raw payload bytes, safe for JSON and PostgreSQL `TEXT`), and `raw_length`.
- **Unit separation:** Downstream aggregators must never sum `weight_scaled` across mixed `KGS` and `LBS` records without explicit conversion.
