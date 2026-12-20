# CMocka (vendored)

CMocka is a lightweight C unit testing framework (License: Apache 2.0, see `LICENSE`).
This folder holds a **tagged release** of it, imported by the `update-cmocka.cmake`
script in the repository root. Do not edit these files by hand.

- `VERSION` records the imported tag, commit, date and source URL.
- Imported files: `include/cmocka.h`, `cmocka_private.h`, `cmocka_assert.h`,
  `cmocka_pbc.h`, `src/cmocka.c`, `LICENSE`.

## Updating CMocka

```bash
cmake -DLIST=ON -P update-cmocka.cmake                          # available tags
cmake "-DVERSION=cmocka-2.0.5" -DDRY_RUN=ON -P update-cmocka.cmake   # preview
cmake "-DVERSION=cmocka-2.0.5" -P update-cmocka.cmake           # import
cmake -DRUN_TESTS=ON -P build.cmake                             # verify
git add external/cmocka && git commit -m "build: update cmocka to cmocka-2.0.5"
```

In PowerShell keep the quotes around `-DVERSION=...`, otherwise the dots split the argument.
Only release tags are accepted (never branches), so the imported code is reproducible.
If a new release changes its file layout the script stops without modifying anything.

## Build integration

`src/cmocka.c` expects a generated `config.h` (`HAVE_*` macros). Instead of vendoring it,
`test/CMakeLists.txt` detects the same features (signal handling, thread-local storage,
`CLOCK_REALTIME`, ...) and passes them as compile definitions. CMocka is built as a static
library, without warnings (third-party code), and linked to the test executables.

## Documentation

- Official site: https://cmocka.org/
- API documentation: https://api.cmocka.org/
