# Agent instructions

C library template (CMake + CMocka). See `README.md`, `README_LIBRARY_STRUCTURE.md`, `GIT_WORKFLOW.md`.

## CRITICAL: never run the rename script in this workspace

`cmake -DNEW_NAME=<name> -P rename-library.cmake` rewrites the template in place and
destroys it. To test it, always use a throwaway copy outside the repo:

```powershell
$t="$env:TEMP\rename_test"; Remove-Item $t -Recurse -Force -ErrorAction SilentlyContinue; New-Item $t -ItemType Directory | Out-Null
Get-ChildItem -Force | ? Name -notin '.git','build','bin','lib' | Copy-Item -Destination $t -Recurse
cd $t; cmake -DNEW_NAME=sensor_driver -P rename-library.cmake
cmake -DRUN_TESTS=ON -P build.cmake   # verify the renamed copy builds and tests pass
```

Delete the temp copy afterwards. The same applies to any script that rewrites files
(`release.cmake` unless `-DDRY_RUN`, etc.): test on a copy.

## Conventions

- Library lives in `mylib/` (`include/`, `src/`, `config/*.template`); dev-only config in `cfg/`.
- `project()` in `CMakeLists.txt` and `mylib/CMakeLists.txt` must stay in sync (name + version).
- `cfg/mylib_config.h` and `mylib/config/mylib_config.h.template` are renamed by
  `rename-library.cmake` together with the `MYLIB_` macro prefix; keep them consistent.
- Build/test: `cmake -DRUN_TESTS=ON -P build.cmake` (Ninja, preset `ucrt64` on Windows).
- CMocka is vendored in `external/cmocka/` (see its `VERSION`); update it only with
  `cmake "-DVERSION=cmocka-<x.y.z>" -P update-cmocka.cmake`, never by hand. In PowerShell
  quote `-D` arguments containing dots.
- `lib-export` branch (optional, **not present in the template**; created in a derived library when needed) =
  history of `mylib/` only. If the library has one, after any commit touching `mylib/` lands on
  `main`, align it with `cmake -DDRY_RUN=ON -P sync-lib-export.cmake` then
  `cmake -DPUSH=ON -P sync-lib-export.cmake` (see `GIT_WORKFLOW.md`). Never merge/pull `main`
  into `lib-export` and never force-push it. Do not run git push without the user's go-ahead.
  Never run `sync-lib-export.cmake` in the template repository (it refuses to).
- Create repositories from the template WITHOUT "Include all branches".
