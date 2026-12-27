# Target Sheet — `siliconjungle/shapeshift-labs-ink-studio`

## 1. Integration & Policy Rules
- **Upstream repository:** `https://github.com/siliconjungle/shapeshift-labs-ink-studio`
- **PR base branch:** `main` (head at clone: `ee23e52`)
- **Root license:** `MIT` ([LICENSE](../LICENSE), Copyright (c) 2026 siliconjungle)
- **Target file header / license:** `src/color-lut.js` (no conflicting header; inherits root MIT)
- **Copyleft status:** Permissive (`MIT`). `rattle-opt` may be published on the fork.
- **CLA / DCO / AI policy:** No `CONTRIBUTING.md`, `AGENTS.md`, or `CLAUDE.md` present; no CLA/DCO or AI ban detected.
- **Formatter:** `.prettierrc` (`{ "printWidth": 120, "singleQuote": true, "trailingComma": "none", "arrowParens": "avoid" }`)
- **CI workflow:** `.github/workflows/documentation.yml` (`npm run docs:check`, targeted `node --test` regressions including `tests/color-lut.test.js` and `tests/color-space.test.js`, Chrome smoke tests).
- **Open overlapping PRs:** 1 open PR (`#942`: shadow participation) — no collision with `src/color-lut.js`.

## 2. Execution Targets & Backends
- **Runtime:** Node.js `>=18` (measured on Node `v26.15.1`), zero runtime dependencies.
- **Host CPU / OS:** AMD Ryzen 9 7900X3D 12-Core Processor, x86-64 Linux.
- **Shipped bundles:** `node scripts/build.js node` produces `dist/ink-studio.node.cjs` (~15 MB raw).
- **Real callers of `ColorLUT.prepare -> sample`:**
  - `src/color-stack.js:170`
  - `src/render-graph.js:817` (via `luts.prepare(...)`)
  - `src/pixel-look.js:176`
  - `src/splat-effects.js:348`
  - `cli/look.js:184,190`
  - `cli/deep-shot-effects.js:41`
- **Default numerical semantics:** JavaScript IEEE-754 `binary64` (`Number`), round-to-nearest-even, no FMA contraction (`-ffp-contract=off` equivalent in V8).

## 3. Target & Numerical Contract
- **Target:** `src/color-lut.js:111-163` (`ColorLUT.prepare` -> `sample`)
- **Operations:**
  1. Per-channel domain validation, optional clamping/error/extrapolation, and scaling `(value - lo) / span * extent`.
  2. Red-fastest `.cube` 3D stride indexing: `sr = 3`, `sg = size * 3`, `sb = size * sg`.
  3. **Tetrahedral interpolation** (default): sorts fractional coordinates `(fx, fy, fz)` to select one of 6 tetrahedra and evaluates `(1 - u) * c0 + (u - v) * c1 + (v - w) * c2 + w * c3` for RGB.
  4. **Trilinear interpolation**: 7 nested `lerp(a, b, t) = a * (1 - t) + b * t` for RGB.
- **Contract regime:** Regime B (0 ULP IEEE-754 `binary64`) for the 6-branch tetrahedral selector, hoisted weights, unrolled RGB evaluation, unrolled trilinear, and `Float64Array` snapshot of frozen table data; Regime C (<= 1 ULP for normal ranges, with exact fallback when `extent / span` is non-finite or subnormal) if precomputed reciprocal scaling `invSpan = extent / span` is used — we will measure exact division vs reciprocal multiply carefully before committing!
- **Rattle proof scope:** Separate `rattle_opt/` x86-64 Linux Rattle crates (`shapeshift_labs_ink_studio_base` and `shapeshift_labs_ink_studio_opt`, `#![total]`, `proved = True`, 0 axioms, 0 `unsafe`) proving:
  - Red-fastest 3D stride indexing equivalence & bounds (reusing `GridIndex.idx2d_lt` and `ZRing.nat_inj`).
  - Exact 6-branch tetrahedral selector ≡ 3-step comparator-swap network over `ℚ` and IEEE-754 `binary64` (0 ULP).
  - Partition of unity, simplex convexity bounds, and exact affine reproduction across all 6 tetrahedra over `ℚ`.
  - Trilinear convexity bounds (reusing `CrossfadeAlgebra`) and unrolled 3-channel IEEE-754 `binary64` parity (0 ULP).
  - Batch kernel parity via C ABI `libshapeshift_labs_ink_studio_rattle.so`.

## 4. Planned Optimization Candidates (in `src/color-lut.js`)
1. Replace per-pixel 3-step array-destructuring swaps (`[fx, fy] = [fy, fx]`, `[first, second] = [second, first]`) with a direct 6-branch scalar decision tree.
2. Precompute corner offsets (`srg = sr + sg`, `srb = sr + sb`, `sgb = sg + sb`, `corner = sr + sg + sb`), hoisted domain parameters (`lo0..2, hi0..2, span0..2, tol0..2, scale0..2`), and hoisted barycentric weights (`w0 = 1 - u, w1 = u - v, w2 = v - w, w3 = w`).
3. Unroll the 3-channel RGB loop for both tetrahedral and trilinear interpolation.
4. Keep an internal unboxed `Float64Array` view/copy of the immutable table data inside `prepare()` so `sample()` reads flat IEEE-754 doubles instead of a frozen JS `Array` (while preserving frozen `definition.data` unchanged!).
5. Inline the 3-channel `axis` logic (avoiding helper call + array indexing `domainMin[i]`, `domainMax[i]`, `span[i]` + per-pixel `Math.max(Math.abs(lo), Math.abs(hi))` tolerance recomputation).
