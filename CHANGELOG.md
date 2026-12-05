# Changelog

Each release is an annotated tag (`v0.x.0`, or `v0.x.y` for a release of
fixes only) whose message is the entry below. Versions before 1.0 may change
the suite API; every entry says whether existing suites need to change.

## 0.3.0

hamr uses Luau 0.748 and cluau 0.36.1, and the suite API gains
`hamr.checks.references`. Existing suites don't need to change.

- The runner is built on Luau 0.748 (it was 0.688) and translates and
  checks with cluau 0.36.1 (it was 0.35.0), the versions cluau's own
  runtime uses. `hamr check` keeps Luau's original type solver, as cluau's
  checker does. A workspace that includes hamr's and has its own `luau`
  plugin builds the runner against that one, which must be 0.748 or newer.
- The `luau` wrapper plugin follows Luau's libraries: `luau_common` and
  `luau_bytecode` are new, `luau_eqsat` is gone (Luau removed it).
- `hamr.checks.references(suite, name, spec)`: a step checking that no
  tracked file points at material outside the repository. The repository's
  rule (`markers`, `lineFindings`, `rewrite`) runs over every line of every
  tracked file (`git ls-files`), less an exemption file's path prefixes and
  allowed lines; a shrink-only baseline (`<count><TAB><path>`) holds what is
  left to fix. `--set <name>.prune=1` lowers it, `<name>.init=1` writes it,
  and `<name>.history=<rev>` checks every commit reachable from a revision
  instead of the tree (`git grep -E <prefilter>`, then the rule).
- The docs are built with Lantern (`docs.cluau`): the reference (now
  `docs/manual/reference.md`, which names every command, option and test
  macro - `lantern check` fails when it misses one), and pages read from
  `include/hamr/test.h`, the `std/` modules, `types/host.d.luau` and `hamr
  help`. CI runs `lantern check`; each release attaches the docs database
  and publishes the site to GitHub Pages.

## 0.2.3

A fix. The suite API is unchanged; suites don't need to change.

- `host.freePort` hands out a port below the system's ephemeral range (read
  from `/proc/sys/net/ipv4/ip_local_port_range`; 32768 when the system does
  not say), checked free by binding it, and never the same port twice in
  one run. It used to bind port 0, which returns a port from the ephemeral
  range: any process's outgoing socket could take it before the server
  meant for it bound it, so a step that started a server on it failed now
  and then on a busy machine. Processes running side by side start their
  search at different points.

## 0.2.2

hamr uses cluau 0.35.0. The suite API is unchanged.

- Suites, the modules they require and `hamr exec` scripts are translated
  by cluau 0.35.0, and `hamr check` uses its strict rules. Before, hamr
  used cluau 0.5.0. A suite now has every language feature and fix from
  the releases in between. Some code those releases refuse is refused here
  too: see cluau's changelog for what may need a change, mainly the
  stricter checks in 0.35.0.
- Luau stays at 0.688.

## 0.2.1

The runner in a plugin of its own. Existing suites don't need to change; a
Kiln target that links the runner names `hamr_runner/runner`.

- The runner is the `hamr_runner` plugin's `runner` module, which the `hamr`
  target enables together with Luau and cluau. The `hamr` plugin holds only
  the C++ test library (`hamr/test`), depends on nothing and is off unless a
  target enables it, so a workspace that builds hamr's as part of itself
  (Kiln 0.5) builds the runner only for the `hamr` target.

## 0.2.0

hamr builds with Kiln. Existing suites don't need to change.

- hamr builds with [Kiln](https://github.com/odd-fish-society/kiln) 0.4 or
  later (`kiln build hamr`), which fetches Luau and cluau at their pins into
  the checkout's `.kiln/` folder. `hamr/test` is the C++ test library's Kiln
  module. The CMake build stays, at the same pins, for those who don't use
  Kiln; its examples build in `build-cmake/`, because `build/` holds the Kiln
  targets.
- The embedded standard library is one table in the layout Kiln's embed rule
  writes; `cmake/embed.cmake` writes the same table.
- The version is in `src/version.h`, which CMake reads.
- hamr's own suite builds hamr with Kiln (`kilnConfig`, `kilnArgs`), or with
  CMake (`--set builder=cmake`, in `build-cmake/suite`).
- CI runs the suite with gcc, Clang and ASan + UBSan on Kiln, plus one job on
  CMake; releases are built with Kiln.
- cluau is fetched from its new home, `github.com/odd-fish-society/cluau`, at
  the commit its `v0.5.0` tag names now. The commit hamr pinned before is on no
  branch any more, so a fresh CMake build couldn't check it out; the code is
  the same.

## 0.1.0

The first release.

- `hamr run`, `list`, `history`, `check` and `exec`.
- Suites in cluau: steps as commands or functions, sub-steps, needs, tiers,
  variables, the preflight and stray-process checks.
- The scheduler: resources (exclusive, CPU shares, tags), longest-first by
  the recent medians, and `--only`, `--skip`, `--changed`.
- Every process measured (wall time, CPU time, peak memory). A timeout ends
  the whole process group, and a step's leftover processes are reported and
  ended.
- The findings rules: exit codes, `FAIL` lines, log gates, JUnit XML.
- The `hamr/1` report and `hamr validate`, report hooks (`suite:onReport`),
  the run history, the budget and regression warnings, and the end-of-run
  table with the critical path.
- A step's timeout also stops cluau code that never yields.
- Background processes in a step (`ctx:start`), `ctx:sleep` and
  `ctx:waitUntil`, free ports, unset environment variables.
- Test cases: `hamr.tests(...)` and `hamr test <binary>` (workers, batches,
  crash and hang isolation, the alone re-run of a failure, per-case
  medians), adapters in cluau, and hamr's C++ test library
  `include/hamr/test.h`.
- A process group gets five seconds to empty after its leader ends before
  what is left is a stray.
- `hamr run --dry-run`; `--changed` asks the repository nearest the suite.
- A step with sub-steps reports the time they spent queued apart
  (`queuedSeconds`); its budget is held to its active time.
- A Linux x86-64 download for each release: the binary (its standard
  library built in), the reference and the C++ test library's header.
