from typing import Any, Optional

# PlatformIO (SCons) provides Import() and injects the build environment.
# When this file is opened in an editor (plain Python), these don't exist.
try:
    Import("env")  # type: ignore[name-defined]
except Exception:
    env: Optional[Any] = None

"""PlatformIO pre-script: patch TFT_eSPI for ESP32-S3.

On Arduino-ESP32 for ESP32-S3, the SoC SPI register macros use:

    REG_SPI_BASE(i) = DR_REG_SPI2_BASE + (i-2)*0x1000   for i >= 2

So TFT_eSPI must pass a *port index* (2 for SPI2, 3 for SPI3). If TFT_eSPI
sets SPI_PORT to 1 (common with older/IDF enum mixes like SPI2_HOST=1), then
REG_SPI_BASE(1) becomes 0 and SPI_USER_REG(1) becomes 0x10, which can crash
when dereferenced.
"""

import os
import re

if env is None:
    print("[patch_tft_espi] NOTE: Not running under PlatformIO; skipping.")
    raise SystemExit(0)

proj_dir = env.subst("$PROJECT_DIR")
env_name = env.get("PIOENV") or ""

candidates = []
if env_name:
    candidates.append(os.path.join(proj_dir, ".pio", "libdeps", env_name, "TFT_eSPI", "Processors", "TFT_eSPI_ESP32_S3.h"))

# Fallback: search all env libdeps folders
candidates.append(os.path.join(proj_dir, ".pio", "libdeps"))

patched = False

for path in candidates:
    if os.path.isdir(path):
        for root, _, files in os.walk(path):
            if "TFT_eSPI_ESP32_S3.h" in files and root.endswith(os.path.join("TFT_eSPI", "Processors")):
                header = os.path.join(root, "TFT_eSPI_ESP32_S3.h")
                with open(header, "r", encoding="utf-8", errors="ignore") as f:
                    content = f.read()

                # Prefer a robust regex replacement that also handles older patches.
                # Replace the ESP32S3 SPI_PORT define line (and any immediately-adjacent comment lines)
                # with a known-good SPI2 port index (2).
                s3_block_pattern = re.compile(
                    r"(?ms)^(\s*#elif\s+CONFIG_IDF_TARGET_ESP32S3\s*\n)"  # elif line
                    r"(?:^\s*(?://[^\n]*|/\*.*?\*/)?\s*\n)*"            # optional comment/blank lines
                    r"^\s*#define\s+SPI_PORT\s+[^\n]*$"                    # SPI_PORT line
                )

                replacement = (
                    "#elif CONFIG_IDF_TARGET_ESP32S3\n"
                    "    // ESP32-S3: Arduino core REG_SPI_BASE(i) expects i=2 (SPI2) or i=3 (SPI3).\n"
                    "    // Using 1 yields base 0 -> registers like 0x10 -> crash.\n"
                    "    #define SPI_PORT 2"
                )

                new_content, count = s3_block_pattern.subn(replacement, content, count=1)

                if count == 0:
                    # Fallback: simple line replacements (covers some TFT_eSPI versions)
                    new_content = content
                    new_content = new_content.replace("#define SPI_PORT FSPI", "#define SPI_PORT 2")
                    new_content = new_content.replace("#define SPI_PORT SPI2_HOST", "#define SPI_PORT 2")
                    new_content = new_content.replace("#define SPI_PORT DR_REG_SPI2_BASE", "#define SPI_PORT 2")

                if new_content != content:
                    with open(header, "w", encoding="utf-8") as f:
                        f.write(new_content)
                    print(f"[patch_tft_espi] Patched: {header}")
                    patched = True
    elif os.path.isfile(path):
        header = path
        with open(header, "r", encoding="utf-8", errors="ignore") as f:
            content = f.read()

        s3_block_pattern = re.compile(
            r"(?ms)^(\s*#elif\s+CONFIG_IDF_TARGET_ESP32S3\s*\n)"
            r"(?:^\s*(?://[^\n]*|/\*.*?\*/)?\s*\n)*"
            r"^\s*#define\s+SPI_PORT\s+[^\n]*$"
        )

        replacement = (
            "#elif CONFIG_IDF_TARGET_ESP32S3\n"
            "    // ESP32-S3: Arduino core REG_SPI_BASE(i) expects i=2 (SPI2) or i=3 (SPI3).\n"
            "    // Using 1 yields base 0 -> registers like 0x10 -> crash.\n"
            "    #define SPI_PORT 2"
        )

        new_content, count = s3_block_pattern.subn(replacement, content, count=1)

        if count == 0:
            new_content = content
            new_content = new_content.replace("#define SPI_PORT FSPI", "#define SPI_PORT 2")
            new_content = new_content.replace("#define SPI_PORT SPI2_HOST", "#define SPI_PORT 2")
            new_content = new_content.replace("#define SPI_PORT DR_REG_SPI2_BASE", "#define SPI_PORT 2")

        if new_content != content:
            with open(header, "w", encoding="utf-8") as f:
                f.write(new_content)
            print(f"[patch_tft_espi] Patched: {header}")
            patched = True

if not patched:
    print("[patch_tft_espi] NOTE: No patch applied (file not found or already patched).")
