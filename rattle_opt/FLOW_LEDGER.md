# Flow Ledger — `siliconjungle/shapeshift-labs-ink-studio`

## Step 1: Checkout, Policy, Oracle & Shipped Baseline
- **Base commit:** `upstream/main` at `ee23e52`
- **License:** `MIT` (permissive; `rattle-opt` may be published on fork)
- **CLA / DCO / AI policy:** None detected (no `CONTRIBUTING*`, `AGENTS.md`, or `CLAUDE.md`)
- **Open PRs:** `#942` (shadow participation) — no collision with `src/color-lut.js`
- **Build & targeted tests:**
  - `node scripts/build.js node` -> `dist/ink-studio.node.cjs 15112073 bytes raw, 4182498 bytes gzip`
  - `node --test tests/gaussian-splats.test.js tests/color-lut.test.js tests/color-space.test.js` -> 18 pass, 2 WebGL skipped, 0 fail (4.5s)
- **Frozen golden oracle SHA-256 digests (10,000 pixels, including all 6 tetrahedra & boundary points):**
  - `tet33_clamp`: `592efa1742b9e0994b9096fdbb232a1a104182e34449de536dd15de1cdd87b3b`
  - `tri33_clamp`: `0b84a490b1d8a9166800e464826b9b24d902a94a931a442f851f32ce56eeded3`
  - `tet33_custom` (`[-0.2, 0.1, -1.0]` .. `[1.2, 0.9, 2.0]`): `aec00702929451942fcec22a3f470bb875e7247fb9fc9642d2fd2103aa8b1448`
  - `tet33_extrap`: `592efa1742b9e0994b9096fdbb232a1a104182e34449de536dd15de1cdd87b3b`
  - `tri17_clamp`: `c75141194963c88c25952a367b8f7bfa8cf69162bd015c11a39c2bbb8b298d0a`
- **Quick uncontended CPU-0 baseline (`taskset -c 0`, Node `v26.15.1`, AMD Ryzen 9 7900X3D, 5 interleaved rounds, 1M pixels):**
  - `tet33_1M`: `473.8ms`
  - `tri33_1M`: `597.4ms`
  - `tet33_custom_1M`: `356.6ms`

## Step 2: Portable Rattle Proofs (`//base`, `//opt`, `//:shapeshift_labs_ink_studio_bridge`)
- **Reuse of `@rattle_dsp_proofs//dsp_core`:**
  - Kernels: `add64`, `sub64`, `mul64`
  - Specs: `lane_f64`, `clane_f64`, `crossfade_q`
  - Lemmas: `GridIndex.idx2d_lt`, `ZRing.nat_inj`, `CrossfadeAlgebra.{crossfade_convex_lower_q, crossfade_convex_upper_q}`, `Canon.{add-canon-l, add-canon-r, mul-canon-l, mul-canon-r}`, `SimdLanes64.{elem_lane_f64, elem_lane_f64_rec}`
- **Trust tier & audit:**
  - All crates: `#![targets("x86_64-linux")]`, `#![total]`, `proved = True`, **0 axioms**, **0 `unsafe`**.
  - `dup_scan.py --min 2 --extra rattle_opt`: **0** duplicates of `dsp_core`.
- **Proved theorems (`base/lemmas/LutTheorems.antt`):**
  1. `lut3d_idx_eq_linear` — red-fastest stride index equals linearized row-major index over `ℕ`.
  2. `lut3d_idx_lt` — red-fastest 3D RGB index strictly below `size * size * size * 3` (via `GridIndex.idx2d_lt`).
  3. `lut3d_corner_lt` — all 8 unit-cube corners + 3 RGB channels stay strictly in bounds.
  4. `tet_partition_of_unity_q` — `(1 - u) + (u - v) + (v - w) + w = 1` over `ℚ`.
  5. `tet_convex_lower_q`, `tet_convex_upper_q` — no undershoot/overshoot inside unit simplex `0 <= w <= v <= u <= 1`.
  6. `tet_branch6_eq_sort` — direct 6-branch decision tree ≡ 3-step comparator-swap sorting network for **any** type `A` and **any** asymmetric comparator `ltb` (covers both `ℚ` and IEEE-754 floats).
  7. `tet_affine_exact_q` — exact affine reproduction across all 6 tetrahedra over `ℚ`.
  8. `trilinear_convex_lower_q`, `trilinear_convex_upper_q` — no undershoot/overshoot (via `CrossfadeAlgebra`).
  9. `lerp64_canon`, `tet_eval_f64_canon` — IEEE-754 `binary64` canonicalization congruence.
- **Executable kernel parity (`//base` ≡ `//opt`, 0 ULP):**
  - `//base:shapeshift_labs_ink_studio_base_test`: PASSED (0.0s)
  - `//opt:shapeshift_labs_ink_studio_opt_test`: PASSED (0.0s)
  - `//:shapeshift_labs_ink_studio_bridge` & `//:libshapeshift_labs_ink_studio_rattle.so`: built cleanly
  - Direct C FFI parity (`harness/test_rattle_ffi.c`, `-O3 -fno-fast-math -ffp-contract=off`): **PASS — 2,688 cell/point/channel checks, 0-ULP exact (`ref == base == opt`)**
  - Codegen audit (`objdump -d`): 86 SSE2 scalar double ops (`mulsd`/`addsd`/`subsd`), **0** `ud2` traps.
- **Rattle planted-bug check:**
  - Mutated `opt/src/lib.rt` branch offset `start + sb, start + sgb` -> `start + sg, start + sgb`.
  - `bazel test //opt:all` -> **FAILED TO BUILD** (`found 2 errors`, caught by `lut_sample_tet_opt-returns-clause-r0`).
  - Restored clean source -> `bazel test //opt:all` -> **PASSED**.

## Cleanroom `dsp_core` Proof Candidates (Permissive MIT)
- `tet_branch6_eq_sort` (polymorphic equivalence between direct 6-branch decision tree and 3-step comparator-swap sorting network for any asymmetric comparator)
- `tet_partition_of_unity_q` / `tet_convex_{lower,upper}_q` / `tet_affine_exact_q` (3D simplex barycentric interpolation over `ℚ`)
- `trilinear_convex_{lower,upper}_q` (3D box interpolation reusing `CrossfadeAlgebra`)
