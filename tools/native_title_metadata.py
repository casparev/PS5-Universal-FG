#!/usr/bin/env python3
"""Generate metadata for an independent UFG test title. No deployment."""
import argparse
import json
import re
from pathlib import Path

# Known upstream test titles must never be reused.
RESERVED = {
    "PPSA99002", "PPSA99008", "PPSA99010", "PPSA99011",
    "PPSA99014", "PPSA99015", "PPSA99100", "PPSA99130",
    "PPSA99169", "PPSA99988", "PPSA99996", "PPSA99997",
    "PPSA99998", "PPSA99999",
}


def metadata(title_id: str) -> dict:
    if not re.fullmatch(r"PPSA99[0-9]{3}", title_id):
        raise ValueError("use a dedicated PPSA99xxx homebrew test ID")
    if title_id in RESERVED:
        raise ValueError("known upstream title ID; choose another")
    return {
        "ageLevel": {"default": 0},
        "applicationCategoryType": 0,
        "applicationDrmType": "free",
        "attribute": 0,
        "attribute2": 0,
        "attribute3": 0,
        "conceptId": title_id[4:],
        "contentBadgeType": 1,
        "contentId": f"UP9000-{title_id}_00-UFGCOMPUTE000001",
        "contentVersion": {"PPSA99277":"01.000.009","PPSA99278":"01.000.010","PPSA99279":"01.000.011","PPSA99280":"01.000.012","PPSA99281":"01.000.013","PPSA99282":"01.000.014","PPSA99283":"01.000.015","PPSA99284":"01.000.016","PPSA99285":"01.000.017","PPSA99286":"01.000.018","PPSA99287":"01.000.019","PPSA99288":"01.000.020","PPSA99289":"01.000.021","PPSA99290":"01.000.022","PPSA99291":"01.000.023","PPSA99292":"01.000.024","PPSA99293":"01.000.025","PPSA99294":"01.000.026","PPSA99295":"01.000.027","PPSA99296":"01.000.028","PPSA99297":"01.000.029","PPSA99298":"01.000.030","PPSA99299":"01.000.031","PPSA99300":"01.000.032","PPSA99302":"01.000.034"}.get(title_id,"01.000.008"),
        "downloadDataSize": 256,
        "gameIntent": {"permittedIntents": [{"intentType": "launchActivity"}]},
        "localizedParameters": {
            "defaultLanguage": "en-US",
            "en-US": {"titleName": {"PPSA99277":"PS5-UFG Sequence","PPSA99278":"PS5-UFG Performance","PPSA99279":"PS5-UFG Continuous","PPSA99280":"PS5-UFG Compatibility","PPSA99281":"PS5-UFG Shader Validation","PPSA99282":"PS5-UFG LSFG Test","PPSA99283":"PS5-UFG LSFG Live","PPSA99284":"PS5-UFG LSFG Motion","PPSA99285":"PS5-UFG LSFG Motion v0.17","PPSA99286":"PS5-UFG LSFG GPU Present","PPSA99287":"PS5-UFG LSFG Scenes","PPSA99288":"PS5-UFG Frame Trace","PPSA99289":"PS5-UFG VideoOut Trace","PPSA99290":"PS5-UFG Readable HUD","PPSA99291":"PS5-UFG VideoOut Cadence","PPSA99292":"PS5-UFG VideoOut Sampler","PPSA99293":"PS5-UFG Owned Capture","PPSA99294":"PS5-UFG External Source","PPSA99295":"PS5-UFG External Clip","PPSA99296":"PS5-UFG Clip Stream","PPSA99297":"PS5-UFG Stream Diagnostics","PPSA99298":"PS5-UFG Stream v0.30","PPSA99299":"PS5-UFG Stream v0.31","PPSA99300":"PS5-UFG Process Probe","PPSA99302":"PS5-UFG Lifecycle Probe"}.get(title_id,"PS5-UFG Compute")},
        },
        "masterVersion": "01.00",
        "pubtools": {
            "creationDate": "2026-12-07 00:00:00",
            "loudnessSnd0": "-28.00",
            "toolVersion": "2.00",
        },
        "requiredSystemSoftwareVersion": "0x0000000000000000",
        "sdkVersion": "0x0000000000000000",
        "titleId": title_id,
        "versionFileUri": "",
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("title_id")
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    try:
        value = metadata(args.title_id)
    except ValueError as exc:
        parser.error(str(exc))
    # Refuse to overwrite an existing metadata file or title.
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("x", encoding="utf-8") as file:
        json.dump(value, file, indent=2)
        file.write("\n")


if __name__ == "__main__":
    main()
