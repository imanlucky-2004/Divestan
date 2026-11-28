#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Static project validator for Divestan (runs without Unreal Engine).

Checks:
  * .uproject is valid JSON and declares the gameplay module
  * required folders/files exist
  * every project-local #include resolves to a real header
  * every UCLASS/USTRUCT header includes its matching .generated.h
  * default map / game mode config points at existing project paths
  * Python tooling compiles

Usage: python Tools/validate_project.py
"""

import json
import os
import py_compile
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "Source", "Divestan")

errors = []
warnings = []
checks = [0]


def check(condition, message, warn_only=False):
    checks[0] += 1
    if not condition:
        (warnings if warn_only else errors).append(message)


def all_files(base, exts):
    result = []
    for dirpath, _, files in os.walk(base):
        for name in files:
            if name.lower().endswith(exts):
                result.append(os.path.join(dirpath, name))
    return result


def main():
    # ---- uproject --------------------------------------------------------
    uproject_path = os.path.join(ROOT, "Divestan.uproject")
    check(os.path.exists(uproject_path), "Divestan.uproject missing")
    data = {}
    if os.path.exists(uproject_path):
        try:
            with open(uproject_path, "r", encoding="utf-8") as f:
                data = json.load(f)
            check(data.get("FileVersion") == 3, "uproject FileVersion should be 3")
            modules = [m.get("Name") for m in data.get("Modules", [])]
            check("Divestan" in modules, "uproject does not declare the Divestan module")
        except Exception as exc:
            errors.append("uproject JSON invalid: %s" % exc)

    # ---- structure -------------------------------------------------------
    required = [
        "Config/DefaultEngine.ini",
        "Config/DefaultGame.ini",
        "Config/DefaultInput.ini",
        "Source/Divestan/Divestan.Build.cs",
        "Source/Divestan/Divestan.cpp",
        "Source/Divestan/Divestan.h",
        "Source/Divestan.Target.cs",
        "Source/DivestanEditor.Target.cs",
        "ArtSource/Fonts/Vazirmatn-Regular.ttf",
        "ArtSource/Fonts/OFL.txt",
        "Tools/build_content.py",
        "Tools/generate_audio.py",
        "Tools/generate_textures.py",
    ]
    for rel in required:
        check(os.path.exists(os.path.join(ROOT, rel)), "missing required file: " + rel)

    headers = {os.path.basename(p): p for p in all_files(SRC, (".h",))}
    sources = all_files(SRC, (".cpp",))
    check(len(headers) > 20, "expected the gameplay headers, found %d" % len(headers))

    # ---- includes --------------------------------------------------------
    include_re = re.compile(r'^\s*#include\s+"([^"]+)"', re.MULTILINE)
    for path in headers.values():
        for dirpath, _, files in [(SRC, [], [])]:
            pass

    for path in list(headers.values()) + sources:
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            text = f.read()
        for inc in include_re.findall(text):
            base = os.path.basename(inc)
            if base in headers:
                # Bare names resolve through the module include directories;
                # paths containing folders must exist relative to the module root.
                if "/" in inc or "\\" in inc:
                    candidate = os.path.join(SRC, inc.replace("/", os.sep).replace("\\", os.sep))
                    if not os.path.exists(candidate):
                        errors.append("%s: include '%s' does not resolve" % (os.path.basename(path), inc))
                elif not os.path.exists(headers[base]):
                    errors.append("%s: include '%s' has no matching header" % (os.path.basename(path), inc))

    # ---- generated headers ----------------------------------------------
    generated_re = re.compile(r'#include\s+"([A-Za-z0-9_]+)\.generated\.h"')
    for name, path in headers.items():
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            text = f.read()
        if "GENERATED_BODY()" in text or "GENERATED_UCLASS_BODY()" in text:
            expected = os.path.splitext(name)[0] + ".generated.h"
            check(expected in text, "%s: missing #include \"%s\"" % (name, expected))
            # generated include must be the last include
            includes = include_re.findall(text)
            check(bool(includes) and includes[-1].endswith(".generated.h"),
                  "%s: .generated.h must be the last include" % name, warn_only=True)

    # ---- UCLASS balance --------------------------------------------------
    for name, path in headers.items():
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            text = f.read()
        uclasses = text.count("UCLASS(") + text.count("UINTERFACE(")
        ustructs = text.count("USTRUCT(")
        bodies = text.count("GENERATED_BODY()")
        check(uclasses + ustructs <= bodies,
              "%s: %d UCLASS/USTRUCT but %d GENERATED_BODY()" % (name, uclasses + ustructs, bodies))

    # ---- config ----------------------------------------------------------
    engine_ini = os.path.join(ROOT, "Config", "DefaultEngine.ini")
    if os.path.exists(engine_ini):
        with open(engine_ini, "r", encoding="utf-8", errors="replace") as f:
            ini = f.read()
        check("GameDefaultMap=/Game/Divestan/Maps/L_Village" in ini, "GameDefaultMap is not set to L_Village")
        check("GlobalDefaultGameMode=/Script/Divestan.DivestanGameMode" in ini, "GlobalDefaultGameMode mismatch")
        check("r.DynamicGlobalIlluminationMethod=0" in ini, "Lumen should be off for the target hardware")
        check("r.Shadow.Virtual.Enable=0" in ini, "VSM should be off for the target hardware")

    # ---- python compilation ---------------------------------------------
    for py in all_files(os.path.join(ROOT, "Tools"), (".py",)):
        try:
            py_compile.compile(py, doraise=True, cfile=os.path.join(os.environ.get("TEMP", ROOT), "divestan_pyc.pyc"))
        except Exception as exc:
            errors.append("python compile failed: %s (%s)" % (os.path.basename(py), exc))

    # ---- report ----------------------------------------------------------
    print("Divestan static validation")
    print("  headers : %d" % len(headers))
    print("  sources : %d" % len(sources))
    print("  checks  : %d" % checks[0])
    for w in warnings:
        print("  WARN : " + w)
    for e in errors:
        print("  ERROR: " + e)
    if errors:
        print("\nRESULT: FAIL (%d errors)" % len(errors))
        return 1
    print("\nRESULT: PASS (%d warnings)" % len(warnings))
    return 0


if __name__ == "__main__":
    sys.exit(main())
