#!/bin/bash
# Makes a DRAFT GitHub release vX.Y.Z (VERSION) of origin/master with the given files and docs/releases/X.Y.Z.md as its text.
# A draft is seen by the repo's writers only: the owner publishes it (docs/PORT.md §0.10).
#   bash tools/release_draft.sh FILE...
set -euo pipefail
cd "$(dirname "$0")/.."
R=${GITHUB_REPOSITORY:-afsenovilla/2tombi2decomp}; V=$(cat VERSION); N=docs/releases/$V.md
[ -s "$N" ] && [ $# -gt 0 ] || { echo "usage: tools/release_draft.sh FILE... (and $N)"; exit 1; }
git fetch -q origin master
id=$(python3 -c 'import json,sys; v,sha,n=sys.argv[1:]; print(json.dumps(dict(tag_name="v"+v, target_commitish=sha, name="Tomba! 2 port "+v, body=open(n).read(), draft=True)))' \
  "$V" "$(git rev-parse FETCH_HEAD)" "$N" | gh api "repos/$R/releases" --input - --jq .id)
for f in "$@"; do
  gh api -X POST "https://uploads.github.com/repos/$R/releases/$id/assets?name=$(basename "$f")" -H "Content-Type: application/octet-stream" \
    --input "$f" --jq '.name + " " + (.size | tostring) + " " + .state'
done
gh api "repos/$R/releases/$id" --jq .html_url
