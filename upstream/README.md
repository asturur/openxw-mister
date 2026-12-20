# Engine source backup

`engine/` contains the unmodified OpenXW build inputs from
[the pinned fork](https://github.com/asturur/OpenXW/tree/f9c98bdc05ca688f3736db24e59bfae4b717dac1)
and the three submodules at the exact commits in [versions.sh](../port/versions.sh).
The export excludes desktop packaging, screenshots and game media.
It includes the GPL licences, libyaml and Nuked OPL3 notices.
SDL3 and the Pinedra runtime are separately pinned build dependencies.

On a clean checkout, `bash scripts/setup.sh --snapshot` copies these
sources into `engine/` and gets the remaining dependencies. It refuses to
replace an existing engine. The Collection recipe always uses Git exports.

To verify from the normal fork checkouts, run from the backup root in Bash.

```sh
dest=$(mktemp -d)
bash scripts/snapshot.sh "$dest/engine"
diff -qr upstream/engine "$dest/engine"
```
