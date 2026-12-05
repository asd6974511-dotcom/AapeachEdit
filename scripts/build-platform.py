"""Build a platform package with the Geode SDK in the CI checkout."""

import json
import os
import shutil
import subprocess
from pathlib import Path
from zipfile import ZipFile


ROOT = Path(__file__).resolve().parents[1]
DEPENDENCIES = ROOT / "build-dependencies"


def run(*command):
    subprocess.run(command, cwd=ROOT, check=True)


def configure(source, build, options):
    run("cmake", "-S", source, "-B", build, "-G", "Ninja",
        "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_CXX_SCAN_FOR_MODULES=OFF",
        "-DFMT_MODULE=OFF", "-DGEODE_DONT_INSTALL_MODS=ON",
        # The GitHub Windows runners have ccache installed, and the Geode SDK 
        # turns precompiled headers off when it finds ccache with MSVC. The 
        # GMD API relies on the precompiled Geode headers for DS_Dictionary 
        # and ZipUtils, so keep them on like in local builds
        "-DGEODE_DISABLE_PRECOMPILED_HEADERS=OFF", *options)


def main():
    platform = os.environ["AAPEACH_PLATFORM"]
    os.environ["GEODE_SDK"] = str(DEPENDENCIES / "geode")
    os.environ["GEODE_BINDINGS_REPO_PATH"] = str(DEPENDENCIES / "bindings")
    run("geode", "sdk", "install-binaries", "--platform", platform, "--version", "6.1.0")

    # The SDK compatibility patch recorded in patches/ (see BUILD.md)
    sdk = DEPENDENCIES / "geode"
    patch = ROOT / "patches/geode-6.1.0-fileerror.patch"
    applied = subprocess.run(["git", "apply", "--ignore-space-change", "--reverse", "--check", str(patch)],
                             cwd=sdk, capture_output=True).returncode == 0
    if not applied:
        subprocess.run(["git", "apply", "--ignore-space-change", str(patch)], cwd=sdk, check=True)

    if platform == "win":
        options = ["-DCMAKE_C_COMPILER=clang-cl", "-DCMAKE_CXX_COMPILER=clang-cl"]
        # The GMD API port only compiles with MSVC's own compiler, and it uses 
        # std::filesystem without including <filesystem>, which MSVC's STL 
        # does not pull in through the SDK headers. AapeachEdit uses clang-cl
        gmd_options = ["-DCMAKE_C_COMPILER=cl", "-DCMAKE_CXX_COMPILER=cl",
                       "-DCMAKE_CXX_FLAGS=/DWIN32 /D_WINDOWS /EHsc /FIfilesystem"]
    else:
        toolchain = Path(os.environ["AAPEACH_ANDROID_NDK"]) / "build/cmake/android.toolchain.cmake"
        options = [f"-DCMAKE_TOOLCHAIN_FILE={toolchain}",
                   f"-DANDROID_ABI={os.environ['AAPEACH_ANDROID_ABI']}",
                   "-DANDROID_PLATFORM=android-23", "-DANDROID_STL=c++_shared"]
        gmd_options = options

    gmd = DEPENDENCIES / "GMD-API"
    gmd_build = DEPENDENCIES / "gmd-build"
    manifest = gmd / "mod.json"
    metadata = json.loads(manifest.read_text(encoding="utf-8"))
    metadata["geode"] = "6.1.0"
    manifest.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    configure(gmd, gmd_build, gmd_options)
    run("cmake", "--build", gmd_build, "--parallel")

    build = ROOT / "build"
    gmd_dep = build / "geode-deps/hjfod.gmd-api"
    with ZipFile(gmd_build / "hjfod.gmd-api.geode") as package:
        package.extractall(gmd_dep)
    # The Geode CLI writes this file when it installs a dependency itself; 
    # setup_geode_mod reads it for every directory in geode-deps
    (gmd_dep / "geode-dep-options.json").write_text('{"required":true}', encoding="utf-8")
    # The CLI packs the API headers at the package root, but dependents 
    # include them as hjfod.gmd-api/include/GMD.hpp like the Index package
    headers = gmd_dep / "include"
    headers.mkdir(exist_ok=True)
    for header in (gmd / "include").glob("*.hpp"):
        shutil.copy2(header, headers / header.name)
    wolfssl = ROOT / "third-party/wolfssl"
    if (wolfssl / "CMakeLists.txt").is_file():
        options.append(f"-DCPM_wolfssl_SOURCE={wolfssl}")
    configure(ROOT, build, [*options, "-DAAPEACHEDIT_LOCAL_DEPENDENCIES=hjfod.gmd-api:1.6.0"])
    run("cmake", "--build", build, "--parallel")


if __name__ == "__main__":
    main()
