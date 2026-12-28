#!/bin/sh
# Fetch and review by default. A merge always stops for review before committing.
set -eu
cd "$(dirname "$0")"
repo=SensusCarPlay-Source
case ${1:-} in
    ""|--merge) ;;
    *) echo "Usage: $0 [--merge]" >&2; exit 2 ;;
esac
if ! git remote get-url upstream >/dev/null 2>&1; then
    git remote add upstream "https://github.com/klusekP/$repo.git"
fi
case "$(git remote get-url upstream)" in
    "https://github.com/klusekP/$repo"|"https://github.com/klusekP/$repo.git"|"git@github.com:klusekP/$repo.git") ;;
    *) echo "Check the upstream URL for klusekP/$repo before syncing." >&2; exit 1 ;;
esac
git fetch --no-tags upstream refs/heads/main:refs/remotes/upstream/main
if git merge-base --is-ancestor upstream/main HEAD; then
    echo "$repo already includes upstream/main."
    exit 0
fi
git log --oneline HEAD..upstream/main
if [ "${1:-}" != --merge ]; then
    echo "Run $0 --merge on a clean topic branch to review the merge."
    exit 0
fi
case "$(git branch --show-current)" in
    ""|main) echo "Switch to a topic branch first." >&2; exit 1 ;;
esac
if [ -n "$(git status --porcelain)" ]; then
    echo "Commit or stash local changes before merging." >&2
    exit 1
fi
git merge --no-ff --no-commit upstream/main
echo "Review the staged changes and test before committing. Use git merge --abort to cancel."
