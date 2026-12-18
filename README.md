# ClimateNet

ClimateNet is an ESP32-based IoT environmental monitoring station, integrating four environmental sensors and a real-time clock. It collects and validates measurements and can transmit JSON records through a secure HTTPS API for downstream storage and analysis.

## Architecture

```mermaid
flowchart TD
    S["BME280 · SCD41 · SPS30 · LTR390"] -->|I2C| E["ESP32"]
    R["DS3231 RTC"] -->|I2C| E
    E --> V["Validation and JSON"]
    V -->|Wi-Fi / HTTPS POST| A["AWS API Gateway"]
    A -.-> B["Backend storage (not included)"]
    B -.-> P["Python analytics"]
```

## Hardware and firmware

| Component | Role | I2C address |
|---|---|---|
| ESP32 (exact board model not confirmed) | Acquisition, validation, networking | — |
| BME280 | Temperature, humidity, pressure | 0x76 or 0x77 |
| SCD41 | CO2 | 0x62 |
| SPS30 | Particulate matter | 0x69 |
| LTR390 | Ambient light and estimated UV index | 0x53 |
| DS3231 | Real-time clock | 0x68 |

Firmware settings: SDA GPIO 21, SCL GPIO 22, I2C at 100 kHz, serial monitor at 115200 baud, nominal sampling interval 15 minutes. Verify electrical connections and supply voltages against your actual sensor modules before wiring.

## Firmware setup

1. Open `firmware/ClimateNet/ClimateNet.ino` in Arduino IDE.
2. Install the ESP32 board support package and select your actual ESP32 board.
3. Install the libraries used in the source: ArduinoJson (v7-style API), Adafruit BME280 Library, Adafruit LTR390 Library, Sensirion I2C SCD4x, Sensirion I2C SPS30, and RTClib, plus their dependencies. Exact original versions were not provided.
4. Copy `secrets.example.h` to `secrets.h` in the same directory. Enter the real Wi-Fi details and HTTPS API endpoint locally. Leave API_KEY empty only if the endpoint does not require a key. Never commit this file.
5. Set the real DEVICE_ID in `config.h`. For local testing, leave SEND_TO_SERVER false; to enable uploads after configuring your endpoint, change it to true.
6. Compile, upload, and inspect the serial monitor. The supplied firmware has been reviewed but not compiled or tested against hardware in this packaging environment.

## Data format

The payload contains a device identifier and a data array with one measurement object per upload.

| Field | Meaning | Unit |
|---|---|---|
| time | RTC timestamp | YYYY-MM-DD HH:MM:SS (timezone not encoded) |
| bme_temp | Air temperature | °C |
| bme_humid | Relative humidity | % |
| bme_pressure | Atmospheric pressure | hPa |
| pm1 | Fine particle mass concentration | µg/m³ |
| pm2_5 | Fine particle mass concentration | µg/m³ |
| pm10 | Particle mass concentration | µg/m³ |
| co2 | Carbon dioxide concentration | ppm |
| uv | Estimated UV index | dimensionless |
| lux | Estimated ambient illuminance | lx |

The SPS30 also reads PM4, and the SCD41 reads temperature and humidity, but these values are not included in the transmitted JSON. UV and lux are calculated from raw sensor counts with default window factors of 1.0; calibration has not been independently verified.

The firmware retries some sensor initialization, skips incomplete measurements, and uses a TLS certificate bundle for HTTPS. Failed transmissions are logged, not buffered for later retry. The RTC is initialized from compilation time when it loses power; NTP synchronizes ESP32 system time for HTTPS separately.

## Repository layout

- `firmware/ClimateNet/` — Arduino sketch, sensor modules, RTC and networking.
- `hardware/` — Add photos, wiring diagram and bill of materials.
- `data/raw/` — Original collected measurements.
- `data/processed/` — Cleaned data used for analysis.
- `notebooks/` — Jupyter or Google Colab notebooks.
- `src/` — Python scripts.
- `results/` — Generated plots and reports.

## Environmental data analytics

The Device 8 notebook documents API retrieval, data preprocessing, interval quality analysis, descriptive statistics, time-series plots, IQR outlier detection, hourly and daily aggregation, and Pearson correlation. The supplied datasets cover December 5–16, 2026 (last day partial).

- 1,072 observations; 9 environmental variables.
- No null cells or duplicate full records/timestamps in the saved extract.
- 1,050 of 1,071 observed intervals within 14.5–15.5 minutes (98.04%); not an upload success rate.
- Largest recorded gap: about 100.32 minutes.
- 27 figures regenerated from the included raw dataset in results/figures/.

![Measurement intervals](results/figures/measurement_intervals.png)

![Correlation matrix](results/figures/correlation_heatmap.png)

The original raw CSV, processed CSV and four aggregate CSVs are included. The notebook was rerun on the supplied raw CSV, and all six generated CSVs matched the supplied files (within numerical precision). The final day is partial, so its completeness relative to a full 24-hour day is not a device failure rate. Backend source code and ML models are not included.

### Reproduce the analysis

From the repository root:

```bash
python -m pip install -r requirements.txt
jupyter notebook notebooks/ClimateNet_Device8_Data_Analyses.ipynb
```

The original CSV is already included at data/raw/ClimateNet_Device8_Raw.csv. To retrieve a new dataset instead, set the CLIMATENET_API_URL environment variable to an authorized read endpoint. The notebook also exports the raw and processed datasets and aggregate CSVs. For a script-based workflow, run python src/analyze_device8.py from the repository root; the script saves additional numbered graphs, and the notebook displays intermediate tables. Dependencies are inferred from imports, not pinned to the original Colab environment.

The actual API endpoint is not included in this public-ready package. The notebook was adapted for local use and successfully executed cell by cell on the included dataset. Live API connectivity and physical firmware compilation were not tested. The original notebook description claimed five-minute averaging, which is absent from the provided firmware.

## Security

The real secrets.h and original deployment endpoint are excluded from this distributable package. Network sending is disabled by default. Public root CA certificates in root_ca.h are retained. Review datasets for private information before publishing, and rotate credentials if they were previously committed or otherwise exposed.
