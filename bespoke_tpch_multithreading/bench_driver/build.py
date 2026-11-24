"""Compile the multi-threaded TPC-H engine with the benchmark driver.

Compiles bespoke_tpch_multithreading/*.cpp with this directory's main.cpp,
trace.hpp and query_api.hpp; this directory is first on the include path. The
plugin wrappers builder_api.cpp and loader_api.cpp are not compiled. Arrow and
Parquet must be found by pkg-config.

Usage: python3 bespoke_tpch_multithreading/bench_driver/build.py [--out PATH]
(default output: build/tpch_bench/db_bench at the repository root)
"""
import argparse
import os
import subprocess
import sys
from pathlib import Path

DRIVER = Path(__file__).resolve().parent
SOURCES = DRIVER.parent
ROOT = SOURCES.parent
EXCLUDED = {"builder_api.cpp", "loader_api.cpp"}


def pkg_config(*args, env=None):
    return subprocess.run(["pkg-config", *args], check=True, text=True,
                          capture_output=True, env=env).stdout.split()


def arrow_flags(include_shim):
    """Compiler and linker flags for the Arrow install that provides Parquet.

    A host can have a second Arrow without Parquet, e.g. Arrow 15 in /usr/local
    next to the distribution's Arrow and Parquet in /usr. pkg-config and the
    compiler both search /usr/local first, which mixes the two. Use Parquet's
    pkg-config directory for both libraries, and put symlinks to its arrow/ and
    parquet/ headers on the include path ahead of /usr/local/include.
    """
    pc_dir = pkg_config("--variable=pcfiledir", "parquet")[0]
    env = os.environ | {"PKG_CONFIG_PATH": pc_dir + os.pathsep + os.environ.get("PKG_CONFIG_PATH", "")}
    versions = pkg_config("--modversion", "arrow", "parquet", env=env)
    if len(set(versions)) != 1:
        sys.exit(f"Arrow and Parquet versions differ: {versions}")
    include_dir = Path(pkg_config("--variable=includedir", "parquet", env=env)[0])
    lib_dir = pkg_config("--variable=libdir", "parquet", env=env)[0]
    include_shim.mkdir(parents=True, exist_ok=True)
    for name in ("arrow", "parquet"):
        link = include_shim / name
        if link.is_symlink() or link.exists():
            link.unlink()
        link.symlink_to(include_dir / name)
    print(f"Using Arrow/Parquet {versions[0]} from {include_dir} and {lib_dir}")
    cflags = [f"-I{include_shim}", *pkg_config("--cflags", "arrow", "parquet", env=env)]
    libs = [f"-L{lib_dir}", f"-Wl,-rpath,{lib_dir}", *pkg_config("--libs", "arrow", "parquet", env=env)]
    return cflags, libs


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", type=Path, default=ROOT / "build" / "tpch_bench" / "db_bench")
    args = parser.parse_args()
    sources = sorted(p for p in SOURCES.glob("*.cpp") if p.name not in EXCLUDED)
    sources.append(DRIVER / "main.cpp")
    args.out.parent.mkdir(parents=True, exist_ok=True)
    cflags, libs = arrow_flags(args.out.parent / "include")
    command = [os.environ.get("CXX", "g++"), "-std=c++20", "-O3", "-pthread",
               f"-I{DRIVER}", f"-I{SOURCES}", *cflags,
               *map(str, sources), "-o", str(args.out), *libs]
    print(f"Compiling {len(sources)} sources -> {args.out}", flush=True)
    subprocess.run(command, check=True)


if __name__ == "__main__":
    main()
