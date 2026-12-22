# Artwork and image verification

Palm Heat 1.0.1 includes 58 original PNGs. Each retains its embedded C2PA manifest and its Higgsfield `hf-job-id` text field. The Mac game and Windows build include the same files.

- The Mac game and source builds align the [55 HUD sprites](../Resources/PalmDetail) in memory. The Windows player package stores aligned copies in `GulfPrototype/Resources/PalmDetail` and all 58 originals in `GulfPrototype/Art/PalmDetail`.
- Unreal uses both [Ronin images](PalmDetail) in a 2048 × 2048 damage texture. The four damage stages share the same material.
- The [cover](../docs/palm-heat.png) is the original full-resolution image.

Download the raw PNG to inspect its metadata. To check all 58 files from the project directory, run `shasum -a 256 -c Art/PNG.sha256`.

## C2PA results

The embedded claim signatures verify. The supplied PNGs include a 58-byte `hf-job-id` chunk inserted after signing. With it present, the C2PA reader reports `assertion.dataHash.mismatch` and an overall state of `Invalid`. Excluding that chunk in memory restores the signed byte sequence and produces `assertion.dataHash.match` for all 58 images. The local reader reports the signing credential as untrusted. The job ID is outside the signed claim.

The [SHA-256 list](PNG.sha256) covers the entire original file, including the job ID and the embedded manifest.
