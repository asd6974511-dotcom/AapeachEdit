# Building AapeachEdit

Build the Git tag that matches the package. Use CMake 3.28+, Ninja, Git, Geode CLI 4.0.2, and Python 3.10+ for the packaging helpers. The local Windows build used LLVM clang-cl 21.1.8 with the Visual Studio x64 C++ environment. Android uses NDK r29 and API 23.

| Input | Version or revision |
| --- | --- |
| [Geode SDK](https://github.com/geode-sdk/geode/tree/2c0cff17d903d2dff7e416e63a009e7cd6f9039a) | 6.1.0 |
| [GD bindings](https://github.com/geode-sdk/bindings/tree/942c5c24e4993ac16f82ab28ade8a010b289f2d3) | 942c5c24e4993ac16f82ab28ade8a010b289f2d3 |
| [Geode CLI](https://github.com/geode-sdk/cli/releases/tag/v4.0.2) | 4.0.2 |
| [wolfSSL](https://github.com/wolfSSL/wolfssl/tree/b077c81eb635392e694ccedbab8b644297ec0285) | 5.8.0-stable |
| [Community GMD API build input](https://github.com/rendrandrapramudya-blip/GMD-API/tree/5010404eac09747d8923c4d1c9e529dfd9c0e30f) | 1.6.0 for GD 2.2091 |

For the scripted build, check out those exact SDK, bindings, and GMD API revisions into `build-dependencies/geode`, `build-dependencies/bindings`, and `build-dependencies/GMD-API`. Put `geode` and the compiler on PATH. On Windows start from an x64 Visual Studio developer prompt. Set `AAPEACH_PLATFORM` to `win`, `android32`, or `android64`, then run:

```sh
python scripts/build-platform.py
```

For either Android target, also set `AAPEACH_ANDROID_NDK` to your NDK directory and `AAPEACH_ANDROID_ABI` to `armeabi-v7a` or `arm64-v8a`. Use a separate checkout or build directory per architecture. The script changes the GMD API checkout's SDK target to 6.1.0 and builds it for local linking. It produces `build/aapeach.aapeachedit.geode`.

If you already have a compatible GMD API package from an authorized source, extract it under your build directory's `geode-deps/hjfod.gmd-api` directory instead. Set `GEODE_SDK` and `GEODE_BINDINGS_REPO_PATH` to the corresponding absolute checkout paths, install the matching SDK binaries with `geode sdk install-binaries --platform <platform> --version 6.1.0` and pass `-DAAPEACHEDIT_LOCAL_DEPENDENCIES=hjfod.gmd-api:1.6.0` to CMake along with the same platform options shown in the script. The Geode CLI resolves the three other dependencies from the public Index. The local verification builds used extracted dependency packages and the SDK header compatibility patch recorded in [patches](patches/README.md).

Combine three successful architecture builds and add the license notices before distribution:

```sh
python scripts/combine-package.py aapeach.aapeachedit.geode \
  windows/aapeach.aapeachedit.geode android32/aapeach.aapeachedit.geode android64/aapeach.aapeachedit.geode
```

Distribute the matching AapeachEdit source archive with the package. The source bundle also includes the pinned wolfSSL source under `third-party/wolfssl`. The build script uses that copy when present. For the loader, bindings and standalone dependency mods, use the sources linked above and the dependency links in [README.md](README.md).
