# Local SDK build input

`geode-6.1.0-fileerror.patch` records a compiler compatibility change in the local Geode SDK checkout used for the candidate packages. It removes `constexpr` from FileError constructors for toolchains that cannot constant-evaluate the underlying asp error type. Build with the tagged SDK first. To recreate the local SDK checkout, apply the patch from inside the SDK tree with `git apply --ignore-space-change /path/to/geode-6.1.0-fileerror.patch`. The SDK is distributed under its own Boost Software License.
