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

## Browser upload without Git

Run `python tools/prepare_browser_upload.py path/to/original.ipa` and upload the generated 20 MiB parts in one GitHub browser commit. No chat download is required. CI verifies a canonical SHA-256 of the 412 uncompressed files rather than ZIP compression metadata. Native compilation now occurs before asset staging, allowing build errors to be diagnosed even when the archive is missing.

### Private Hydra checkout

The Pass 4 workflow received HTTP 403 from GitHub during checkout. The token must be stored in **FlingaThing → Settings → Secrets and variables → Actions → Repository secrets** as HYDRA_REPO_TOKEN, and must have Contents: Read on the private HydraLegacy repository. The new preflight distinguishes an absent secret from a rejected token. Do not paste the token into chats or repository files.

### In-place APK updates

Keep applicationId com.bigbluebubble.flingathing and use the same private signing key across builds. CI uses the workflow run number as versionCode and checks the certificate fingerprint before publishing. Set FLING_KEYSTORE_B64 and FLING_KEYSTORE_PASSWORD in repository Actions secrets (use tools/create_signing_key.ps1 on Windows if you do not already have a key). Keep a private backup. Never commit a private signing key. Pass 7 requires both signing secrets before creating an APK artifact, so CI no longer distributes disposable debug APKs. An already-installed APK signed with another key cannot be updated using a new key. If a compatible existing key is available, reuse it rather than generating another.
