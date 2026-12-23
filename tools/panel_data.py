"""Reads the fonts, logos and names from the firmware sources, so the preview matches the panel."""

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def source(path):
    return (ROOT / path).read_text(encoding="utf-8", errors="replace")


def library(path):
    found = sorted((ROOT / ".pio/libdeps").glob(f"*/Adafruit GFX Library/{path}"))
    if not found:
        raise FileNotFoundError("Run `just build` once so the fonts are downloaded.")
    return found[0].read_text(encoding="utf-8", errors="replace")


def numbers(text):
    return [int(value, 0) for value in re.findall(r"0x[0-9A-Fa-f]+|-?\d+", re.sub(r"/\*.*?\*/|//[^\n]*", "", text))]


def body(text, start):
    return text[text.index("{", text.index(start)) + 1:text.index("};", text.index(start))]


def small_font():
    text = library("Fonts/TomThumb.h")
    text = re.sub(r"#if \(TOMTHUMB_USE_EXTENDED\).*?#endif[^\n]*", "", text, flags=re.S)
    glyphs = numbers(body(text, "TomThumbGlyphs[]"))
    return {"bitmap": numbers(body(text, "TomThumbBitmaps[]")),
            "glyphs": [glyphs[i:i + 6] for i in range(0, len(glyphs), 6)]}


def logos():
    text = source("src/display/airline_logos.cpp")
    pixels = {name: numbers(data) for name, data in re.findall(r"uint16_t (LOGO_\w+)\[\] = \{(.*?)\};", text, re.S)}
    return {code: pixels[name] for code, name in re.findall(r'\{"(\w+)", (LOGO_\w+)\}', text)}


def airlines():
    rows = re.findall(r'\{"([A-Z]{3})", "([^"]+)", "(\w+)", (0x\w+), (0x\w+|WHITE)\}',
                      source("lib/flight_screen/airline_badge.cpp"))
    return {prefix: {"name": name, "code": code, "background": int(back, 16),
                     "foreground": 0xFFFFFF if front == "WHITE" else int(front, 16)}
            for prefix, name, code, back, front in rows}


def panel_data():
    return {
        "font": numbers(body(library("glcdfont.c"), "font[] PROGMEM")),
        "smallFont": small_font(),
        "logos": logos(),
        "airlines": airlines(),
        "types": dict(re.findall(r'\{"(\w+)", "([^"]+)"\}', source("lib/flight_screen/aircraft_name.cpp"))),
    }
