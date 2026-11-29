# Building

Clone this repository alongside HydraLegacy. Android requires JDK 17, Gradle 8.9, SDK 35, build-tools 35.0.0, NDK 28.2.13676358 and CMake 3.22.1. The workflow checks out the private HydraLegacy repository using this project's HYDRA_REPO_TOKEN secret (read-only access to HydraLegacy).

Original assets must be supplied separately as root assets.zip, with assets/ as its internal root. GitHub browser uploads may instead supply assets.zip.part01 (20 MiB) and assets.zip.part02; the staging tool joins and verifies the original archive. Generate it from your own IPA with:

    python tools/import_ipa.py path/to/original.ipa --out assets.zip

Host game-model tests (no Hydra checkout required):

    cmake -S . -B build/host -DFLING_USE_HYDRA=OFF
    cmake --build build/host
    ctest --test-dir build/host --output-on-failure

Android builds stage all 412 assets, link HydraLegacy, and produce an ARM64 test APK artifact. For automatic repository-root publication and upgrade compatibility, configure FLING_KEYSTORE_B64 (a base64 PKCS12 keystore with alias flingathing) and FLING_KEYSTORE_PASSWORD (same key and store password). Back up the key privately. CI verifies the APK and all assets, and pins the stable signer fingerprint before subsequent publication. Debug signing is not stable between clean runners.

This pass uses an Android Canvas host and Hydra XML parsing, not the original Hydra renderer or Box2D simulation yet.
