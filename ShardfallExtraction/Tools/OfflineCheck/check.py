#!/usr/bin/env python3
"""Checks the C++ without Unreal: python3 Tools/OfflineCheck/check.py

1. Lints the Unreal-only wiring a normal compiler can't see (replication, RPC bodies, includes).
2. Compiles every source file against the stand-in headers in shim/.
3. Builds and runs the rule tests.

Passing does not prove the project compiles in Unreal. It catches typos, bad types, shadowed names and broken rules.
"""
import concurrent.futures as futures
import pathlib
import re
import shutil
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
SOURCE = HERE.parent.parent / "Source" / "Shardfall"
BUILD = HERE / "build"
SHIM = HERE / "shim"
RPC = re.compile(r"UFUNCTION\(([^)]*\b(?:Server|Client|NetMulticast)\b[^)]*)\)\s*(?:virtual\s+)?void\s+(\w+)\s*\(([^;]*?)\)\s*;", re.S)
FLAGS = ["-std=c++20", "-fshort-enums", "-Wall", "-Wextra", "-Wshadow-all", "-Wno-unused-parameter", "-Wno-missing-field-initializers",
         "-Wno-missing-braces", "-Wno-shadow-uncaptured-local", "-Wno-unused-private-field", "-Wno-overloaded-virtual", "-Werror"]


def stage():
    """Copies the source, doing the small part of Unreal Header Tool's job that the compiler needs."""
    shutil.rmtree(BUILD, ignore_errors=True)
    out, engine = BUILD / "src", BUILD / "engine"
    engine.mkdir(parents=True)
    own = {p.relative_to(SOURCE).as_posix() for p in SOURCE.rglob("*") if p.suffix in (".h", ".cpp")}
    problems = []
    for name in sorted(own):
        text = (SOURCE / name).read_text()
        for inc in re.findall(r'#include "([^"]+)"', text):
            if inc in own:
                continue
            target = (out if inc.endswith(".generated.h") else engine) / inc
            if inc.endswith(".generated.h"):
                if pathlib.Path(inc).name != pathlib.Path(name).stem + ".generated.h":
                    problems.append(f"{name}: generated header doesn't match the file name")
                target = out / pathlib.Path(name).parent / inc
            target.parent.mkdir(parents=True, exist_ok=True)
            shim = "Automation.h" if "AutomationTest" in inc else "Core.h" if inc == "CoreMinimal.h" else "Engine.h"
            target.write_text("#pragma once\n" + ("" if inc.endswith(".generated.h") else f'#include "{SHIM / shim}"\n'))

        if name.endswith(".h"):
            text = RPC.sub(lambda m: m.group(0) + f" virtual void {m.group(2)}_Implementation({m.group(3)});", text)
            parts = re.split(r"(\b(?:class|struct)\s+(?:SHARDFALL_API\s+)?(\w+)(?:\s*(?:final\s*)?:\s*public\s+(\w+))?[^;{]*\{)", text)
            rebuilt, i = [parts[0]], 1
            while i < len(parts):
                head, cls, base, body = parts[i], parts[i + 1], parts[i + 2], parts[i + 3]
                body = body.replace("GENERATED_BODY()", f"SF_BODY({cls}, {base or cls})" if base else "", 1)
                rebuilt += [head, body]
                i += 4
            text = "".join(rebuilt)
        dest = out / name
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_text(f'#line 1 "{SOURCE / name}"\n' + text)
    return out, engine, problems


def lint():
    problems = []
    for header in SOURCE.rglob("*.h"):
        text = header.read_text()
        cpp = header.with_suffix(".cpp")
        body = cpp.read_text() if cpp.exists() else ""
        rel = header.relative_to(SOURCE)
        if "GENERATED_BODY()" in text:
            includes = re.findall(r"#include .*", text)
            if ".generated.h" not in includes[-1]:
                problems.append(f"{rel}: the .generated.h include must come last")
        for props, name in re.findall(r"UPROPERTY\(([^)]*Replicated[^)]*)\)\s*[\w:<>*, ]+?\s+(\w+)\s*(?:=[^;]*|\{[^;]*\})?;", text):
            if not re.search(rf"DOREPLIFETIME\w*\(\s*\w+,\s*{name}\b", body):
                problems.append(f"{rel}: {name} is Replicated but has no DOREPLIFETIME")
            notify = re.search(r"ReplicatedUsing\s*=\s*(\w+)", props)
            if notify and not re.search(rf"UFUNCTION\(\)\s*void {notify.group(1)}\(", text):
                problems.append(f"{rel}: {notify.group(1)} must be a UFUNCTION()")
        for name in re.findall(r"DOREPLIFETIME\w*\(\s*\w+,\s*(\w+)", body):
            if not re.search(rf"Replicated[^)]*\)\s*[\w:<>*, ]+?\s+{name}\b", text):
                problems.append(f"{rel}: {name} has DOREPLIFETIME but isn't marked Replicated")
        for props, name, _ in RPC.findall(text):
            if f"::{name}_Implementation(" not in body:
                problems.append(f"{rel}: {name} has no _Implementation")
            if "Reliable" not in props and "Unreliable" not in props:
                problems.append(f"{rel}: {name} must be Reliable or Unreliable")
        for match in re.finditer(r"^\t(?:class )?(\w+)\* \w+(?: = nullptr)?;", text, re.M):
            if re.match(r"[AU][A-Z]", match.group(1)):
                problems.append(f"{rel}: raw object pointer member `{match.group(0).strip()}` can dangle; use UPROPERTY TObjectPtr")
    return problems


def compile_one(args):
    path, out, engine, tests = args
    obj = BUILD / (path.stem + ".o")
    pch = ["-include-pch", str(BUILD / "Engine.pch")]
    mode = ["-c", "-o", str(obj)] if tests else ["-fsyntax-only"]
    run = subprocess.run(["clang++", *FLAGS, "-O1", *pch, f"-I{out}", f"-I{engine}", f"-I{SHIM}", *mode, str(path)], capture_output=True, text=True)
    return path, obj, run


def main():
    only_rules = "--rules" in sys.argv
    out, engine, problems = stage()
    problems += [] if only_rules else lint()
    files = [p for p in sorted(out.rglob("*.cpp")) if not only_rules or p.parent.name in ("Rules", "Tests")]
    jobs = [(p, out, engine, p.parent.name in ("Rules", "Tests")) for p in files]
    objects, failed = [], False
    # Every file starts with the same stand-in, so parse it once.
    subprocess.run(["clang++", *FLAGS, "-O1", "-x", "c++-header", str(SHIM / "Engine.h"), "-o", str(BUILD / "Engine.pch")], check=True)
    with futures.ThreadPoolExecutor() as pool:
        for path, obj, run in pool.map(compile_one, jobs):
            if run.returncode:
                failed = True
                print(run.stderr)
            elif obj.exists():
                objects.append(str(obj))
    for problem in problems:
        print("LINT:", problem)
    print(f"{len(files)} files checked, {'errors above' if failed else 'all compile against the stand-in'}, {len(problems)} lint problems")
    if failed:
        return 1
    exe = BUILD / "tests"
    subprocess.run(["clang++", "-std=c++20", "-fshort-enums", f"-I{SHIM}", str(SHIM / "main.cpp"), *objects, "-o", str(exe)], check=True)
    tests = subprocess.run([str(exe)]).returncode
    return 1 if tests or problems else 0


if __name__ == "__main__":
    sys.exit(main())
