# Collection integration

[PR #126](https://github.com/pinedra-collection/collection/pull/126)
tracks the initial port on `asturur/collection:codex/openxw`.
The [Collection change](pinedra-collection.patch) applies to
[main at c73ce71](https://github.com/pinedra-collection/collection/tree/c73ce7171017fbd94baa2b89758c73654ac951a2).
The recipe builds only the title. Config supplies the catalogue entry and
installed-folder importer. The launcher maps `p_X-Wing|openxw|run`.
The engine source backup stays in this repository.

## Reproduce

Use a fresh destination and a host with Docker, GNU sha256sum and Git.

```sh
gh repo clone pinedra-collection/collection build/review
git -C build/review switch -c codex/openxw c73ce7171017fbd94baa2b89758c73654ac951a2
git -C build/review apply --index "$PWD/release/pinedra-collection.patch"
git -C build/review diff --cached --check
diff -qr port build/review/ports/openxw
git -C build/review diff --cached --name-only | bash build/review/tools/ci_plan.sh
PND_NO_COLLECTION=1 bash build/review/build.sh "$PWD/build/check" openxw
bash scripts/test.sh "$PWD/build/check"
```

On Linux run `bash ports/config/tests/run.sh` inside the Collection checkout.
After changes, commit the Collection branch and regenerate the patch from the
backup root with `git -C build/collection diff --binary --full-index c73ce7171017fbd94baa2b89758c73654ac951a2 HEAD > release/pinedra-collection.patch`.

## Verification

The standalone build, restored snapshot and Collection recipe produced
identical ARM game and host binaries with runtime 0.5.83. The local Collection
build used pre-fetched Git repositories and the verified runtime archive.
Config cross-linked and the 21 Linux host checks passed. ARM emulation
verified the frame, keyboard, audio callback and file checks with synthetic
inputs. Running the packaged launcher with Collection's settings script in
the ARM container also created the user directory and passed the self-test.
The draft still needs a retail install, pilot creation and persistence,
mission flight, audio, physical input and exit/relaunch tests on MiSTer.
