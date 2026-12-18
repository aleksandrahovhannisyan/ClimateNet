"""ClimateNet Device 8 analysis. Run from repository root."""
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

def save_figures(*args, **kwargs):
    global figure_index
    folder = Path("results/figures")
    folder.mkdir(parents=True, exist_ok=True)
    for number in plt.get_fignums():
        figure_index += 1
        fig = plt.figure(number)
        fig.savefig(folder / f"generated_{figure_index:02d}.png", dpi=100)
        plt.close(fig)

figure_index = 0
plt.show = save_figures

# Notebook cell 2
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import seaborn as sns
import json

# Notebook cell 4
import os
from pathlib import Path

# Support Jupyter launched from the repository root or notebooks directory.
ROOT = Path.cwd()
if ROOT.name == "notebooks":
    ROOT = ROOT.parent
RAW_DIR = ROOT / "data" / "raw"
PROCESSED_DIR = ROOT / "data" / "processed"
RESULTS_DIR = ROOT / "results"

url = os.environ.get("CLIMATENET_API_URL")
params = {
    "device_id": 8,
    "start_time": "2026-12-05",
    "end_time": "2026-12-30"
}

if url:
    import requests
    response = requests.get(url, params=params, timeout=60)
    response.raise_for_status()
    data = response.json()
    print("Status code:", response.status_code)
else:
    raw_file = RAW_DIR / "ClimateNet_Device8_Raw.csv"
    if not raw_file.exists():
        raise FileNotFoundError(
            "Add ClimateNet_Device8_Raw.csv to data/raw or set CLIMATENET_API_URL."
        )
    raw = pd.read_csv(raw_file)
    data = {"keys": raw.columns.tolist(), "data": raw.values.tolist()}

print("Data type:", type(data))


# Notebook cell 6
print(type(data))
print(data.keys())

# Notebook cell 7
import json

print(json.dumps(data, indent=2)[:3000])

# Notebook cell 8
for key, value in data.items():
    print(key, type(value))

    if isinstance(value, list):
        print("Number of elements:", len(value))
        print("First element:", value[:1])

# Notebook cell 10
df = pd.DataFrame(data["data"], columns=data["keys"])
expected_columns = [
    "id", "time", "bme_temp", "bme_humid", "bme_pressure",
    "pm1", "pm2_5", "pm10", "co2", "uv", "lux"
]
df = df[expected_columns]
df.head(10)


# Notebook cell 11
df.shape

# Notebook cell 12
df.info()

# Notebook cell 14
print("First measurement:", df["time"].min())
print("Last measurement:", df["time"].max())

# Notebook cell 16
df.isnull().sum()

# Notebook cell 18
df.duplicated().sum()

# Notebook cell 20
df["time"].duplicated().sum()

# Notebook cell 21
df["time"] = pd.to_datetime(df["time"])

df = df.sort_values("time").reset_index(drop=True)

# Notebook cell 22
sensor_columns = [
    "bme_temp", "bme_humid", "bme_pressure",
    "pm1", "pm2_5", "pm10",
    "co2", "uv", "lux"
]

df[sensor_columns] = df[sensor_columns].apply(
    pd.to_numeric, errors="coerce"
)

# Notebook cell 23
df.info()

# Notebook cell 24
df.isnull().sum()

# Notebook cell 26
print("First measurement:", df["time"].min())

print("Last measurement:", df["time"].max())

print("Monitoring period:",
      df["time"].max() - df["time"].min())

# Notebook cell 28
df["interval_minutes"] = (
    df["time"].diff().dt.total_seconds() / 60
)

df[["id", "time", "interval_minutes"]].head(15)

# Notebook cell 30
irregular = df[
    df["interval_minutes"].notna() &
    ~df["interval_minutes"].between(14.5, 15.5)
]

irregular[["id", "time", "interval_minutes"]]

# Notebook cell 32
intervals = df["interval_minutes"].dropna()

total = len(intervals)

correct = intervals.between(14.5, 15.5).sum()

incorrect = total - correct

print("Total measurements:", len(df))
print("Total intervals:", total)
print("Correct intervals:", correct)
print("Incorrect intervals:", incorrect)

if total > 0:
    print("Interval reliability:", round(correct / total * 100, 2), "%")

# Notebook cell 34
plt.figure(figsize=(15, 5))

plt.plot(df["time"], df["interval_minutes"],
         label="Actual interval")

plt.axhline(y=15, color="red", linestyle="--",
            label="Expected interval")

plt.title("ClimateNet Measurement Intervals")
plt.xlabel("Time")
plt.ylabel("Interval (minutes)")
plt.legend()
plt.grid()
plt.show()

# Notebook cell 36
df["previous_time"] = df["time"].shift(1)

df.nlargest(10, "interval_minutes")[
    ["id", "previous_time", "time", "interval_minutes"]
]

# Notebook cell 39
df[sensor_columns].describe().round(2)

# Notebook cell 41
df["segment"] = (
    df["interval_minutes"] > 20
).cumsum()

# Notebook cell 42
def plot_sensor(column, title, ylabel, color):

    plt.figure(figsize=(15, 5))

    for _, segment in df.groupby("segment"):
        plt.plot(
            segment["time"],
            segment[column],
            color=color,
            marker=".",
            markersize=2
        )

    plt.title(title)
    plt.xlabel("Date and Time")
    plt.ylabel(ylabel)
    plt.grid(alpha=0.3)
    plt.show()

# Notebook cell 44
plot_sensor(
    "bme_temp",
    "Temperature Over Time",
    "Temperature (°C)",
    "orange"
)

# Notebook cell 46
plot_sensor(
    "bme_humid",
    "Humidity Over Time",
    "Humidity (%)",
    "blue"
)

# Notebook cell 48
plot_sensor(
    "bme_pressure",
    "Atmospheric Pressure Over Time",
    "Pressure (hPa)",
    "purple"
)

# Notebook cell 50
plot_sensor(
    "co2",
    "CO2 Concentration Over Time",
    "CO2 (ppm)",
    "green"
)

# Notebook cell 52
plt.figure(figsize=(15, 6))

colors = {
    "pm1": "blue",
    "pm2_5": "orange",
    "pm10": "green"
}

for column, color in colors.items():

    first = True

    for _, segment in df.groupby("segment"):

        plt.plot(
            segment["time"],
            segment[column],
            color=color,
            label=column if first else None
        )

        first = False

plt.title("Particulate Matter Concentration Over Time")
plt.xlabel("Date and Time")
plt.ylabel("Concentration (µg/m³)")
plt.legend()
plt.grid(alpha=0.3)
plt.show()

# Notebook cell 54
plot_sensor(
    "lux",
    "Light Intensity Over Time",
    "Light Intensity (lux)",
    "gold"
)

# Notebook cell 56
plot_sensor(
    "uv",
    "UV Measurements Over Time",
    "UV Reading",
    "violet"
)

# Notebook cell 58
df[sensor_columns].hist(
    figsize=(16, 12),
    bins=25,
    edgecolor="black"
)

plt.tight_layout()
plt.show()

# Notebook cell 60
for column in sensor_columns:

    plt.figure(figsize=(12, 3))

    sns.boxplot(x=df[column])

    plt.title(f"Boxplot of {column}")
    plt.grid(alpha=0.3)
    plt.show()

# Notebook cell 62
outlier_results = []

for column in sensor_columns:

    Q1 = df[column].quantile(0.25)
    Q3 = df[column].quantile(0.75)

    IQR = Q3 - Q1

    lower = Q1 - 1.5 * IQR
    upper = Q3 + 1.5 * IQR

    outliers = df[
        (df[column] < lower) |
        (df[column] > upper)
    ]

    count = df[column].count()

    outlier_results.append({
        "Sensor": column,
        "Lower bound": lower,
        "Upper bound": upper,
        "Outliers": len(outliers),
        "Percentage": len(outliers) / count * 100
                      if count > 0 else np.nan
    })

outlier_df = pd.DataFrame(outlier_results)

outlier_df.round(2)

# Notebook cell 64
daily = df.resample("D", on="time")[sensor_columns].mean()

daily.round(2)

# Notebook cell 65
plt.figure(figsize=(12, 5))

plt.bar(daily.index, daily["bme_temp"], color="orange")

plt.title("Daily Average Temperature")
plt.xlabel("Date")
plt.ylabel("Temperature (°C)")
plt.xticks(rotation=45)
plt.grid(axis="y", alpha=0.3)
plt.show()

# Notebook cell 66
daily[["pm1", "pm2_5", "pm10"]].plot(
    kind="bar",
    figsize=(14, 5)
)

plt.title("Daily Average Particulate Matter")
plt.xlabel("Date")
plt.ylabel("Concentration (µg/m³)")
plt.xticks(rotation=45)
plt.grid(axis="y", alpha=0.3)
plt.show()

# Notebook cell 68
daily_count = df.resample("D", on="time").size()

daily_report = pd.DataFrame({
    "Measurements": daily_count,
    "Expected": 96,
    "Completeness (%)": daily_count / 96 * 100
})

daily_report.round(2)

# Notebook cell 69
plt.figure(figsize=(12, 5))

plt.bar(
    daily_report.index,
    daily_report["Completeness (%)"],
    color="steelblue"
)

plt.axhline(
    y=100,
    color="red",
    linestyle="--",
    label="Expected completeness"
)

plt.title("Daily Data Completeness")
plt.xlabel("Date")
plt.ylabel("Completeness (%)")
plt.xticks(rotation=45)
plt.legend()
plt.grid(axis="y", alpha=0.3)
plt.show()

# Notebook cell 71
df["hour"] = df["time"].dt.hour

hourly = df.groupby("hour")[sensor_columns].mean()

hourly.round(2)

# Notebook cell 72
plt.figure(figsize=(12, 5))

plt.plot(
    hourly.index,
    hourly["bme_temp"],
    marker="o",
    color="orange"
)

plt.title("Average Temperature by Hour")
plt.xlabel("Hour of Day")
plt.ylabel("Temperature (°C)")
plt.xticks(range(24))
plt.grid(alpha=0.3)
plt.show()

# Notebook cell 73
plt.figure(figsize=(12, 5))

plt.plot(
    hourly.index,
    hourly["co2"],
    marker="o",
    color="green"
)

plt.title("Average CO2 Concentration by Hour")
plt.xlabel("Hour of Day")
plt.ylabel("CO2 (ppm)")
plt.xticks(range(24))
plt.grid(alpha=0.3)
plt.show()

# Notebook cell 74
plt.figure(figsize=(12, 5))

plt.plot(hourly.index, hourly["pm1"], label="PM1")
plt.plot(hourly.index, hourly["pm2_5"], label="PM2.5")
plt.plot(hourly.index, hourly["pm10"], label="PM10")

plt.title("Average Particulate Matter by Hour")
plt.xlabel("Hour of Day")
plt.ylabel("Concentration (µg/m³)")
plt.xticks(range(24))
plt.legend()
plt.grid(alpha=0.3)
plt.show()

# Notebook cell 76
correlation = df[sensor_columns].corr()

correlation.round(2)

# Notebook cell 78
plt.figure(figsize=(12, 9))

sns.heatmap(
    correlation,
    annot=True,
    cmap="coolwarm",
    fmt=".2f",
    vmin=-1,
    vmax=1,
    linewidths=0.5
)

plt.title("ClimateNet Sensor Correlation Matrix")
plt.show()

# Notebook cell 80
plt.figure(figsize=(9, 6))

sns.scatterplot(
    data=df,
    x="bme_temp",
    y="bme_humid",
    alpha=0.6
)

plt.title("Temperature vs Humidity")
plt.xlabel("Temperature (°C)")
plt.ylabel("Humidity (%)")
plt.grid(alpha=0.3)
plt.show()

# Notebook cell 82
plt.figure(figsize=(9, 6))

sns.scatterplot(
    data=df,
    x="pm2_5",
    y="pm10",
    alpha=0.6
)

plt.title("PM2.5 vs PM10")
plt.xlabel("PM2.5 (µg/m³)")
plt.ylabel("PM10 (µg/m³)")
plt.grid(alpha=0.3)
plt.show()

# Notebook cell 84
RAW_DIR.mkdir(parents=True, exist_ok=True)
PROCESSED_DIR.mkdir(parents=True, exist_ok=True)
RESULTS_DIR.mkdir(parents=True, exist_ok=True)

pd.DataFrame(data["data"], columns=data["keys"]).to_csv(
    RAW_DIR / "ClimateNet_Device8_Raw.csv", index=False
)
df.to_csv(PROCESSED_DIR / "ClimateNet_Device8_Processed.csv", index=False)


# Notebook cell 85
# In Google Colab, use the Files panel to download the exported CSV files.
# In local Jupyter, the files are written to the repository folders.


# Notebook cell 86
daily.to_csv(RESULTS_DIR / "ClimateNet_Daily_Averages.csv")
hourly.to_csv(RESULTS_DIR / "ClimateNet_Hourly_Averages.csv")
daily_report.to_csv(RESULTS_DIR / "ClimateNet_Data_Completeness.csv")
outlier_df.to_csv(RESULTS_DIR / "ClimateNet_Outliers.csv", index=False)

