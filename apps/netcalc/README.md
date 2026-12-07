# NetCalc 1.0 for fx-CG50

[Installable add-in](../../releases/engineering/NetCalc-1.0/NetCalc.g3a) ·
[Chinese walkthrough](../../docs/NETCALC-USER-ACCEPTANCE.zh-CN.md)

One offline program. Only main.c, net.c, the generated menu icons and the
calculator runtime go into the package. No shared launcher, prior solver,
network access or persistent storage. Forward tools share an editable sample.
Reverse editors are independent and discard input on leaving the editor.

## Model and limits

- IPv4 decimal CIDR /0 through /32. Up to 24 routes with numeric interfaces.
  Normalize host bits and prefer the first entry on equal longest matches.
  Conventional subnet counts exclude network and broadcast through /30,
  count both point-to-point /31 addresses and one /32 host. Counts do not
  filter reserved blocks. The covering prefix can include extra addresses.
- Enter an undirected graph manually by unordered pairs. Map problem labels
  to A through H. Use 2–8 nodes, one integer cost 1–9999 per link. Infinity
  means absent or unreachable according to the view. Crossings are not nodes.
  Select a link to read its weight when labels overlap.
- Dijkstra settles the alphabetically first minimum and changes a predecessor
  only on strict improvement. A final predecessor table implies edge costs
  by distance subtraction. A trace additionally reveals edges that improved
  tentative distances. Enter only changed totals in settlement order. Finish
  assumes no further changes. Unobserved edges are omitted in both inverses.
- Synchronous distance vectors start at direct costs. Each via column adds the
  direct cost to the previous round's advertised vector. The first alphabetical
  minimum wins ties. Stable includes one unchanged distance exchange. No
  failures, split horizon, poisoned reverse or asynchronous timing.
- Round zero recovers exact direct links. A symmetric final distance matrix
  must satisfy every triangle inequality, including disconnected components.
  A pair is redundant if a third vertex realizes its distance. Positive costs
  make recursive decomposition terminate, so retaining only indispensable
  pairs gives the minimal graph for the supplied metric.
- A single router's complete stable via columns also suffice for a witness.
  Each diagonal via cost fixes a local edge. For other edges use the maximum
  absolute difference across finite columns as a lower bound, at least one.
  Exclude edges crossing a finite/infinite boundary. Any valid realization's
  edges are available at no greater cost. For a realizable input the original
  neighbor distances obey these bounds and the fixed incident edges, so
  telescoping along any path rules out a shorter distance. Check the candidate
  by replay, then drop edges only if replay still matches. This does not claim
  uniqueness. A missing column denotes a non-neighbor. Unknown partial cells,
  arbitrary intermediate DV tables and best-hop-only tables are unsupported.

## Reproduce

From the repository root, use the pinned Docker image in docs/TOOLCHAIN.md.
Each build uses a fresh ignored directory and prints the artifact path.
The package embeds build time. Compare behavior and source hashes on rebuild.

```sh
bash apps/netcalc/build.sh
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  apps/netcalc/net.c apps/netcalc/tests/check.c -o .phase1/netcalc/check
.phase1/netcalc/check
python3 apps/netcalc/tests/ui.py .phase1/emulator-build/emucasiocalc \
  releases/engineering/NetCalc-1.0/NetCalc.g3a
shasum -a 256 -c releases/engineering/NetCalc-1.0/SHA256SUMS
```

The UI test requires Pillow and the pinned emulator from docs/TOOLCHAIN.md.
It compares decoded RGB pixels to reviewed baselines. For intentional changes
use --review, inspect every screenshot and only then update tests/pixels.json.
