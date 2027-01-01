"""Writes the comparison tables of both READMEs from bench/results.csv."""

import csv
import re
import statistics
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MARK = re.compile(r"(<!-- results -->\n).*?(<!-- /results -->)", re.S)

# metric, English, Spanish, unit, divisor, decimals
ROWS = [
    ("start_ms", "Start to window", "De abrir a ver la ventana", "s", 1000, 2),
    ("waiting_ram_mb", "RAM, waiting for a controller", "RAM, esperando un mando", "MB", 1, 1),
    ("showing_ram_mb", "RAM, showing a controller", "RAM, mostrando un mando", "MB", 1, 1),
    ("virtual_ram_mb", "RAM, virtual controller on", "RAM, con el mando virtual", "MB", 1, 1),
    ("virtual_reserved_mb", "Memory reserved, virtual controller on", "Memoria reservada, con el mando virtual", "MB", 1, 1),
    ("waiting_cpu_percent", "CPU, waiting for a controller", "CPU, esperando un mando", "%", 1, 1),
    ("showing_cpu_percent", "CPU, showing a controller", "CPU, mostrando un mando", "%", 1, 1),
    ("virtual_cpu_percent", "CPU, virtual controller on", "CPU, con el mando virtual", "%", 1, 1),
    ("minimised_cpu_percent", "CPU, the same with the window minimised", "CPU, lo mismo con la ventana minimizada", "%", 1, 1),
    ("virtual_median_us", "Delay added to a button, median", "Retraso añadido a un botón, mediana", "ms", 1000, 1),
    ("virtual_p95_us", "Delay added to a button, 95th percentile", "Retraso añadido a un botón, percentil 95", "ms", 1000, 1),
    ("minimised_median_us", "Delay minimised, median", "Retraso minimizada, mediana", "ms", 1000, 1),
    ("minimised_p95_us", "Delay minimised, 95th percentile", "Retraso minimizada, percentil 95", "ms", 1000, 1),
    ("virtual_updates_per_second", "Updates per second", "Actualizaciones por segundo", "", 1, 0),
    ("minimised_updates_per_second", "Updates per second, window minimised", "Actualizaciones por segundo, con la ventana minimizada", "", 1, 0),
    ("growth_ram_mb", "RAM gained in 10 minutes, virtual controller on", "RAM que suma en 10 minutos, con el mando virtual", "MB", 1, 1),
    ("installer_mb", "Installer", "Instalador", "MB", 1, 1),
    ("disk_mb", "Disk once installed", "Disco una vez instalada", "MB", 1, 1),
    ("disk_files", "Files", "Archivos", "", 1, 0),
    (None, "Start after a reboot", "Arranque tras reiniciar", "", 1, 0),
]


def cell(values, metric, unit, divisor, decimals, spanish):
    if not values:
        return "sin medir" if spanish else "not measured"
    values = [v / divisor for v in values]
    if metric == "growth_ram_mb":
        values = [values[-1] - values[0]]
    unit = f" {unit}" if unit else ""
    show = lambda v: f"{v:.{decimals}f}".replace(".", "," if spanish else ".")
    middle = show(statistics.median(values)) + unit
    if len(values) == 1:
        return middle
    return f"{middle} ({show(min(values))} {'a' if spanish else 'to'} {show(max(values))})"


def table(data, spanish):
    out = ["| | Python 0.2.3 | Blood |", "|---|---|---|"]
    for metric, english, translated, *form in ROWS:
        cells = [cell(data.get((metric, app), []), metric, *form, spanish) for app in ("python", "blood")]
        out.append(f"| {translated if spanish else english} | {cells[0]} | {cells[1]} |")
    return "\n".join(out) + "\n"


def main():
    data = {}
    lines = (ROOT / "bench/results.csv").read_text(encoding="utf-8").splitlines()
    for row in csv.DictReader(line for line in lines if not line.startswith("#")):
        data.setdefault((row["metric"], row["app"]), []).append(float(row["value"]))
    for name, spanish in (("README.md", False), ("README.es.md", True)):
        path = ROOT / name
        text, count = MARK.subn(lambda m: m[1] + table(data, spanish) + m[2], path.read_text(encoding="utf-8"))
        assert count == 1, name
        path.write_text(text, encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
