"""Reduce every eligible Tripo GLB in place, with resumable per-model outputs.

Run with any Python 3: python Tools/blender/tripo_reduce_all.py.
Ctrl+C stops the current Blender process and saves the summary for resuming.
Create Saved/TripoReduced/all/STOP to stop after the current model; remove it to resume.
Parallel invocations must select disjoint folders.
"""

import argparse
from collections import Counter
import json
import os
from pathlib import Path
import subprocess
import time


REPO_ROOT = Path(__file__).resolve().parents[2]
SOURCE_ROOT = REPO_ROOT / "docs/maps/sprits/ITENS_PARA_TRIPO_148_PNG"
OUTPUT_ROOT = REPO_ROOT / "Saved/TripoReduced/all"
BLENDER = Path(r"C:\Program Files\Blender Foundation\Blender 5.2\blender.exe")
REDUCER = Path(__file__).with_name("tripo_reduce.py")
TIMEOUT_SECONDS = 20 * 60
LOD_RATIOS = (1.0, 0.5, 0.25)
SKIP_FOLDERS = {"_posed", "08_Personagens_Completos"}
# Default kind, followed by name fragments that override it.
FOLDER_KINDS = {
    "09_Estrutura": ("house", {"telhado": "roof", "cupula": "roof"}),
    "01_Vegetacao": ("tree", {}),
    "01.3_Piso com vegetacao": ("ground", {"arvore": "tree", "palmeira": "tree"}),
    "02_Rochas_Cavernas": ("prop", {}),
    "03_Pisos": ("ground", {}),
    "04_Objetos_Externos": ("prop", {"banco": "bench"}),
    "05_Moveis_Equipamentos": ("prop", {"banco": "bench"}),
    "06_Itens_Portal": ("prop", {"banco": "bench"}),
    # The brief excludes complete characters only; loose parts use the prop budget.
    "07_Personagens_Partes": ("prop", {}),
}


def models():
    """Discover inputs deterministically and fail explicitly on unmapped folders."""
    found = []
    for source in sorted(SOURCE_ROOT.rglob("*")):
        if source.suffix.lower() != ".glb" or not source.is_file():
            continue
        relative = source.relative_to(SOURCE_ROOT)
        if SKIP_FOLDERS.intersection(relative.parts[:-1]):
            continue
        default, overrides = FOLDER_KINDS[relative.parts[0]]
        kind = next((value for fragment, value in overrides.items()
                     if fragment in source.stem.lower()), default)
        found.append((source, relative.parent, kind))
    return found


def last_log_line(path):
    """Return the last nonempty log line without retaining a large log in memory."""
    last = "(no log)"
    if path.exists():
        with path.open(encoding="utf-8", errors="replace") as handle:
            for line in handle:
                if line.strip():
                    last = line.strip()
    return last


def cell(value):
    """Escape values for a single Markdown table cell."""
    return str(value).replace("|", "\\|").replace("\n", " ")


def write_summary(entries, results, started, ran, skipped):
    """Atomically refresh a complete inventory, including pending models."""
    counts = Counter()
    lines = ["# Tripo batch reduction", "",
             "Source left, baked LOD0 right in each comparison. PASS is numerical only.", "",
             "| Folder | Name | Kind | Source tris | LOD0 tris | Result | Seconds | Compare |",
             "|---|---|---|---:|---:|---|---:|---|"]
    failures = []
    model_seconds = 0.0
    source_triangles = lod0_triangles = 0
    for source, folder, kind in entries:
        out = OUTPUT_ROOT / folder
        report_path = out / (source.stem + "_report.json")
        report = {}
        error = ""
        if report_path.exists():
            try:
                report = json.loads(report_path.read_text(encoding="utf-8"))
            except (OSError, ValueError) as exc:
                error = "Invalid existing report: " + str(exc)
        state = results.get(str(source))
        if state is None:
            batch_path = out / (source.stem + "_batch.json")
            try:
                state = json.loads(batch_path.read_text(encoding="utf-8")) if batch_path.exists() else {}
            except (OSError, ValueError):
                state = {}
        status = state.get("status", report.get("status", "FAIL" if error else "PENDING"))
        seconds = state.get("seconds", report.get("elapsed_seconds", 0))
        model_seconds += seconds
        counts[status] += 1
        compare = out / (source.stem + "_compare.png")
        compare_link = ("[compare](" + compare.relative_to(OUTPUT_ROOT).as_posix().replace(" ", "%20") + ")"
                        if compare.exists() else "—")
        lods = report.get("lod_triangles", [])
        source_triangles += report.get("source", {}).get("triangles", 0)
        lod0_triangles += lods[0] if lods else 0
        values = [folder.as_posix(), source.stem, kind,
                  report.get("source", {}).get("triangles", "—"),
                  lods[0] if lods else "—", status, f"{seconds:.2f}", compare_link]
        lines.append("| " + " | ".join(cell(value) for value in values) + " |")
        if status == "FAIL":
            reason = state.get("reason", error or "Reducer reported failed geometry/triangle checks")
            target = report.get("budget_triangles")
            if target:
                exceeded = [f"LOD{level}: {count} > {int(target * ratio)}"
                            for level, (count, ratio) in enumerate(zip(lods, LOD_RATIOS))
                            if count > int(target * ratio)]
                if exceeded:
                    reason += "; " + ", ".join(exceeded)
            failures.append(f"- {folder.as_posix()}/{source.stem}: {cell(reason)}; "
                            f"last log: {cell(last_log_line(out / (source.stem + '.log')))}")
    elapsed = time.perf_counter() - started
    lines += ["", f"Totals: {len(entries)} models; {counts['PASS']} PASS; {counts['FAIL']} FAIL; "
              f"{counts['PENDING']} PENDING; {counts['INTERRUPTED']} INTERRUPTED.",
              f"This invocation: {ran} launched, {skipped} reports skipped; wall time {elapsed:.2f} s.",
              f"Sum of recorded model times (including resumed reports): {model_seconds:.2f} s.",
              f"Recorded triangle totals: {source_triangles:,} source; {lod0_triangles:,} LOD0.",
              "", "## Failures", ""] + (failures or ["None."])
    temporary = OUTPUT_ROOT / f"summary.{os.getpid()}.tmp"
    temporary.write_text("\n".join(lines) + "\n", encoding="utf-8")
    temporary.replace(OUTPUT_ROOT / "summary.md")
    return counts


def main():
    """Launch one isolated Blender process per model and checkpoint after each."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--blender", type=Path, default=BLENDER)
    parser.add_argument("--folders", nargs="+", choices=FOLDER_KINDS,
                        help="Process only these folders, in this order; summary still lists all models")
    args = parser.parse_args()
    if not args.blender.is_file():
        parser.error("Blender executable does not exist")
    if not SOURCE_ROOT.is_dir():
        parser.error("Tripo source directory does not exist")
    entries = models()
    OUTPUT_ROOT.mkdir(parents=True, exist_ok=True)
    started = time.perf_counter()
    results = {}
    ran = skipped = 0
    interrupted = False
    write_summary(entries, results, started, ran, skipped)
    selected = entries
    if args.folders:
        selected = [entry for name in args.folders for entry in entries if entry[1].parts[0] == name]
    else:
        # Produce an early review sample of every kind before the long bulk run.
        samples = []
        for kind in ("tree", "ground", "house", "roof", "bench", "prop"):
            sample = next((entry for entry in entries if entry[2] == kind), None)
            if sample is not None:
                samples.append(sample)
        selected = samples + [entry for entry in entries if entry not in samples]
    for index, (source, folder, kind) in enumerate(selected, 1):
        if (OUTPUT_ROOT / "STOP").exists():
            print("Stop requested; checkpoint saved. Remove Saved/TripoReduced/all/STOP to resume.", flush=True)
            interrupted = True
            break
        out = OUTPUT_ROOT / folder
        if (out / (source.stem + "_report.json")).exists():
            skipped += 1
            continue
        out.mkdir(parents=True, exist_ok=True)
        command = [str(args.blender), "--background", "--factory-startup", "--python-exit-code", "1",
                   "--python", str(REDUCER), "--", "--in", str(source),
                   "--out", str(out), "--kind", kind]
        print(f"[{index}/{len(selected)}] {folder}/{source.stem} ({kind})", flush=True)
        model_started = time.perf_counter()
        state = {"status": "FAIL"}
        process = None
        ran += 1
        with (out / (source.stem + ".log")).open("w", encoding="utf-8") as log:
            try:
                process = subprocess.Popen(command, stdout=log, stderr=subprocess.STDOUT, cwd=REPO_ROOT)
                code = process.wait(timeout=TIMEOUT_SECONDS)
                report_path = out / (source.stem + "_report.json")
                if code != 0:
                    state["reason"] = f"Blender exited with code {code}"
                elif not report_path.exists():
                    state["reason"] = "Blender exited without a report"
                else:
                    report = json.loads(report_path.read_text(encoding="utf-8"))
                    state["status"] = report["status"]
                    if state["status"] == "FAIL":
                        state["reason"] = (f"Geometry pass={report['geometry']['pass']}; "
                                           f"budget pass={report['budget_pass']}")
            except subprocess.TimeoutExpired:
                state["reason"] = "20-minute model timeout"
            except KeyboardInterrupt:
                state = {"status": "INTERRUPTED", "reason": "Stopped by operator; resume to retry"}
                interrupted = True
            except (OSError, ValueError, KeyError) as exc:
                state["reason"] = str(exc)
            finally:
                if process is not None and process.poll() is None:
                    process.kill()
                    process.wait()
        state["seconds"] = round(time.perf_counter() - model_started, 2)
        results[str(source)] = state
        # Preserve crash/timeout details across later invocations without creating a skip report.
        (out / (source.stem + "_batch.json")).write_text(
            json.dumps(state, indent=2), encoding="utf-8")
        write_summary(entries, results, started, ran, skipped)
        print(f"  {state['status']} {state['seconds']:.2f} s {state.get('reason', '')}", flush=True)
        if interrupted:
            break
    counts = write_summary(entries, results, started, ran, skipped)
    print(f"Totals: {dict(counts)}; wall time {time.perf_counter() - started:.2f} s; "
          f"summary: {OUTPUT_ROOT / 'summary.md'}", flush=True)
    return 130 if interrupted else (1 if counts["FAIL"] else 0)


if __name__ == "__main__":
    raise SystemExit(main())
