#!/bin/bash
# write_commands.sh
#
# Writes results/<section>_*/0commands.sh (the 0 puts it first in the folder listing): the record of the commands that produce the files of a results folder, for
# reading (what was run and how), not for running. Made from the dry run of scripts/make_results.sh (DRY_RUN=1), so it
# matches what make_results.sh runs: every command written out (variables and loops expanded), with the files it reads
# and creates. The header of each file is the section's comment block in make_results.sh.
# Run it after every change of make_results.sh (and commit the 0commands.sh files with it).
#
# Usage (from the repository top):
#   scripts/write_commands.sh            # all sections that have a results folder
#   scripts/write_commands.sh 13 14      # only results/13_*, results/14_*
REPO=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
cd "$REPO"

# ===== Sections =====
SECTIONS=("$@")
if [ ${#SECTIONS[@]} -eq 0 ]; then
  for d in results/[0-9][0-9]_*/; do
    SECTIONS+=("${d:8:2}")
  done
fi

# header <section>: the comment block of the section in make_results.sh (from its "# ===== NN" line)
header() {
  awk -v s="$1" '
    !found && ($0 ~ "^# ===== " s " " || $0 ~ "^# ===== .*, " s " ") { found = 1 }
    found && /^#/ { print; next }
    found { exit }
  ' scripts/make_results.sh
}

# ===== One 0commands.sh per section =====
COMMIT=$(git rev-parse --short HEAD)
if ! git diff --quiet -- scripts/make_results.sh macros; then
  COMMIT+=" + uncommitted changes"
fi
for section in "${SECTIONS[@]}"; do
  dir=$(ls -d results/${section}_* 2> /dev/null | head -1)
  if [ -z "$dir" ]; then
    echo "no results folder for section $section"
    continue
  fi
  out=$dir/0commands.sh
  {
    echo "#!/bin/bash"
    echo "# $out"
    echo "#"
    echo "# RECORD of the commands that produce the files in this folder: for reading, not for running as is. To"
    echo "# reproduce the folder use  bash scripts/make_results.sh $section  (the same commands, partly in parallel)."
    echo "# Written by scripts/write_commands.sh from the dry run of scripts/make_results.sh, $(date +%F), commit $COMMIT."
    echo "# All commands run from the repository top (~/private/eic/eic-B0-detector) after"
    echo "#   source scripts/env.sh; source \"\$EIC_ROOT_SETUP\""
    echo "# The printouts (.txt) are written without ROOT's own messages (make_results.sh filters them out)."
    echo "# fill = reads the event files (minutes); plot = reads only the .root file of the fill (seconds)."
    echo "#"
    echo "# The section in make_results.sh:"
    header "$section"
    echo
    DRY_RUN=1 bash scripts/make_results.sh "$section"
  } > "$out"
  echo "$out: $(grep -c "^root \|^python3 " "$out") commands"
done
