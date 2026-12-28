# Working on Aster CarPlay

Nothing goes straight to `main`. Make a branch (or a fork), open a pull request, and @KristupasTrr decides about it.

GitHub Actions runs two checks on each pull request, and both have to pass:

* **Tests**: `tests/run.sh`, the logic against a pretended radio and a pretended phone.
* **Build**: `build.py`, the package for the radio. It is kept with the run for 14 days.

The same on your own Mac or Linux computer, with `clang` and `ffmpeg` installed (on Linux with `ASAN_OPTIONS=detect_leaks=0`):

```sh
python3 -m venv .venv-dev && .venv-dev/bin/pip install -r tests/requirements.txt
PYTHON=$PWD/.venv-dev/bin/python bash tests/run.sh
.venv-dev/bin/python build.py
```

They say nothing about the car. Please write in the pull request what was tried in one, with its model and IHU version, and what was not.

Never put in here what comes out of a car: reports, memory images, photos, Volvo's programs and libraries.

## Syncing with upstream

Keep `origin` pointed at your fork. Run `./sync-upstream.sh` to configure the original
project as `upstream`, fetch its main branch and list incoming commits. This leaves
your working files alone. To integrate the changes, start from your latest Aster branch.

```sh
git switch -c sync/upstream-update
./sync-upstream.sh --merge
git status
```

The merge stops before committing. Review conflicts and staged changes with
`git diff --cached`. Use `git merge --abort` to cancel an active merge.

Keep Aster's package ID (`0x000000D7`), process names, USB paths and UI when
integrating receiver changes. Run the tests and build above, then commit the
merge. Use this source build for the store update.
