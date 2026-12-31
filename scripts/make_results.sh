#
# Runs all analysis macros on the samples in $EIC_DATA and writes every plot (png) and printout (txt) into
# results/. Runs OUTSIDE eic-shell, with ROOT from LCG.
#
# Usage
#   scripts/make_results.sh            # everything (hours: sections 13, 14 and 15 read ~150 GB per run)
#   scripts/make_results.sh 04 06      # only results/04_* and results/06_*
#   DRY_RUN=1 scripts/make_results.sh 13   # run nothing: print every command of section 13 (variables and loops
#                                          # written out) with the files it reads and creates; used by
#                                          # scripts/write_commands.sh for results/<section>/0commands.sh
#   REAL_E=1 scripts/make_results.sh 13    # also the realistic-electron commands of section 13 (kaon_electron_id.C,
#                                          # the "real" sensitivity fill and band); off by default since 2026-12-24
#                                          # (user: not used for now; the figures made with it stay in results/13)
# Arguments
#   section numbers (first two characters are compared); none = all sections
# The analysis macros with a fill and a plot step are called as macro("fill", <input>, <output>, ...) (reads the events,
# writes <output>.root and the printout <output>.txt) and macro("plot", <output>.root, <output>) (writes the figures,
# appends its printout to <output>.txt).
#
# Samples (see README.md)
#   $EIC_DATA/lambda_100ev/    lambda_{old,new}_s42.*        first 100-event samples
#   $EIC_DATA/lambda_1000ev/   lambda_{old,new}_s10{1,2}.*   2 x 500 events per geometry
#                              (.eicreconpr3116.: EICrecon#3116, hit seeding; results/07)
#   $EIC_DATA/lambda_100to275/ lambda_{old,new}_s20{1,2}.*   100-275 GeV, 2 x 500 events (results/08)
#   $EIC_DATA/lambda_dis/     dis_lambda_{old,new}_s30{1,2}.* Lambda-tagged DIS 18x275, 2 x 500 events (results/09)
#   $EIC_DATA/lambda_dis_9x130/ dis_lambda_9x130_{old,new}_s40{1,2}.* same at 9x130 (results/09)
#   $EIC_DATA/campaign/sidis_9x130/ 100 files of the campaign 26.07.3 SIDIS 9x130 RECO (results/09)
#   $EIC_DATA/geantino/        geantino_{old,new}_5000.*
#   $EIC_TOP/b0geo/           B0 tracker xml of both epic commits, from GitHub (results/10)
# Geometry labels: old = epic 43f427e (before eic/epic#1194), new = epic main ec774d8 (with it).
#
# Sections (in the order they run): 01 first look, 02 geometric acceptance, 03 daughter acceptance,
# 04 tracking efficiency, 05 acceptance x efficiency, 06 mass, 07 hit seeding, 08 momentum, 09 DIS,
# 11 kaon structure function, 12 Sullivan signal model, 13 the 111k Sullivan sample, 14 the 111k + second production,
# 15 the 111k + second + third production, 16 E/p windows of the electron candidates, 17 the fixed reco electron,
# 19 Q2 with the ePIC electron acceptance, 11b electron finding,
# 10 B0 geometry.
# In each section R is its results folder.
REPO=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
source "$REPO/scripts/env.sh"
source "$EIC_ROOT_SETUP" > /dev/null 2>&1
cd "$EIC_REPO"
LAMBDA_100EV=$EIC_DATA/lambda_100ev
LAMBDA_1000EV=$EIC_DATA/lambda_1000ev
GEANTINO=$EIC_DATA/geantino
DIS_9X130=$EIC_DATA/lambda_dis_9x130

# ===== Functions =====
# want <section>: true if the section was asked for (or no sections were given)
want() {
  [ $# -eq 0 ] || [ -z "$ONLY" ] || [[ " $ONLY " == *" ${1:0:2} "* ]]
}
ONLY="$*"

# ROOT's messages that are left out of the printouts (.txt)
FILTER="no dictionary for class|^Processing|ACLiC|^Info in <TCanvas|TNetXNGFile|SetEntryBase|SetLocalEntry|^$"
DRY_RUN=${DRY_RUN:-0}
REAL_E=${REAL_E:-0}

# describe <figure>: what the figure shows, in a few words (printed next to it in the dry run); nothing if not known.
# More specific patterns first.
describe() {
  local name
  name=$(basename "$1" .png)
  case $name in
    q2_eacc_*)
      echo "Q2 with the true electron: dsigma/dQ2 for all, |eta_e| < 3.5 and -3.5 < eta_e < 1.3; accepted fraction (also per y range); eta_e, x, y vs Q2"
      ;;
    q2_reco_*)
      echo "Q2 with the reconstructed electron: dsigma/dQ2 true vs reco; efficiency vs true Q2; purity vs reco Q2; Q2 resolution; reco vs true Q2; reco eta_e"
      ;;
    geometric_acceptance_*)
      echo "geantino straight lines at the Lambda-gun angles crossing >= 1 / >= 3 / 4 B0 layers"
      ;;
    daughter_acceptance_*)
      echo "acceptance of the Lambda -> p pi- daughters (>= 3 B0 layers) vs Lambda theta, phi, (theta_x, theta_y), decay z"
      ;;
    tracking_efficiency_*)
      echo "tracking efficiency of the accepted daughters vs Lambda theta, phi, (theta_x, theta_y), decay z"
      ;;
    acceptance_x_efficiency_*)
      echo "acceptance x efficiency of the daughters vs Lambda theta, phi, (theta_x, theta_y), decay z"
      ;;
    mass_truth_*)
      echo "M(p pi-) from the true daughter momenta (check of the sample)"
      ;;
    mass_reco_*)
      echo "M(p pi-) of the truth-matched reconstructed daughters, of all (+,-) pairs, and daughter dp/p"
      ;;
    mass_notruth_*)
      echo "M(p pi-) of (+,-) pairs without truth, before / after the p(+)/p(-) cut; signal and background"
      ;;
    mass_seeding_compare_*)
      echo "M(p pi-) and dp/p with truth vs hit seeding, same events"
      ;;
    ratio_*)
      echo "true and reconstructed p(p)/p(pi-) of the Lambda decays vs the expectation (check of the 2.5 cut)"
      ;;
    vs_momentum_*)
      echo "decay before the B0, acceptance and tracking efficiency vs Lambda momentum (truth / hit seeding)"
      ;;
    b0_coverage_maps_beamline)
      echo "the same maps with the beam pipe, the electron quadrupole and the B0 magnet bore"
      ;;
    b0_coverage_maps)
      echo "B0 stations old vs new: sensitive area and straight-line coverage (>= 3 stations) vs theta and phi"
      ;;
    *_xl_t)
      echo "x_L and |t| of the Lambdas, and their resolutions"
      ;;
    dis_*|campaign_*)
      echo "Lambda side vs p_Lambda: spectrum, acceptance, tracking eff., A x eff; M(p pi-) truth / hit seeding"
      ;;
    kin_*_xK)
      echo "x_K: distributions, reco vs true, resolution per method, x_K vs Q2"
      ;;
    kin_*)
      echo "DIS kinematics: x-Q2, y and x_K coverage; Q2 and x resolution (electron, double-angle)"
      ;;
    ep_*_epkinds)
      echo "E/p windows: E/p of the truth-matched e track, EICrecon cluster / ScFi cluster only / fixed e overlaid (means in the legend), per eta region"
      ;;
    ep_*_fate)
      echo "E/p windows: fate of the truth-matched e track with EICrecon's reco e (picked, E/p in window not picked, E/p out of window, ScFi cluster only, no cluster) vs true eta, true Q2, reco x_K"
      ;;
    ep_*_scanscfiall)
      echo "E/p windows: the same as _scanboth, but transition and barrel tracks use their ScFi cluster even where EICrecon attached one (else the inclusive cluster)"
      ;;
    ep_*_scansum)
      echo "E/p windows: the same as _scanboth, but transition tracks use the EcalEndcapN + ScFi cluster energy and barrel tracks their ScFi cluster (else the inclusive cluster)"
      ;;
    ep_*_scaneic)
      echo "E/p windows: the same as _scan for the EICrecon-cluster E/p window (no ScFi fix)"
      ;;
    ep_*_scanboth)
      echo "E/p windows: the same as _scan for one common E/p window of the EICrecon and the ScFi-fix clusters"
      ;;
    ep_*_scan)
      echo "E/p windows: electron picked / nothing picked / wrong track picked vs the upper edge of the ScFi-fix E/p window (EICrecon clusters keep 0.9-1.2), per true-e eta region; dotted: no fix (EICrecon reco e)"
      ;;
    ep_*_ep)
      echo "E/p windows: E/p of the truth-matched e track and of the other negative tracks, per kind of cluster (EICrecon, ScFi cluster only, fixed e, ScFi for all tracks, EcalEndcapN + ScFi) and eta region; mean E/p in each panel"
      ;;
    diag_*_eid)
      echo "band diagnostics: electron identification of the true scattered e (no track / no cluster / E/p / chosen) vs eta, Q2, x_K; E/p per eta slice"
      ;;
    diag_*_mig)
      echo "band diagnostics: x_K migration matrices (true vs reco e), x(reco)/x(true) and (1-x_L) factors per true x_K, x_L resolution"
      ;;
    diag_*_y)
      echo "band diagnostics: y_e vs true y, x(reco)/x(true) vs true y, Q2 reco vs true, fraction at true y < 0.05 per true x_K, stability with tighter y_e cuts"
      ;;
    diag_*_fix)
      echo "band diagnostics: events kept with reco e and with the fixed reco e (true e track without a cluster gets its largest barrel ScFi cluster; E/p windows 0.9-1.2, 0.9-1.2 x the barrel ScFi peak, 0.9-2) vs reconstructed x_K and true-e eta; ScFi E/p; bottom row: the ScFi cluster matched by position to the track projection (no truth)"
      ;;
    eid_*_ep)
      echo "electron ID: E/p by cluster scheme (EICrecon truth / position match, barrel ScFi, imaging) per eta slice, for the true e track, the reco e and realistic e picks, other negative tracks"
      ;;
    eid_*_eff)
      echo "electron ID: true / reco / realistic electron efficiency and wrong picks vs true eta, Q2, x_K; fraction of true e tracks with a cluster per scheme"
      ;;
    electron_id_*)
      echo "event E - pz for the events with an electron candidate (and with the true electron chosen)"
      ;;
    sens_slide_*)
      echo "slide version: precision per bin at 1 fb^-1, open markers = bins with < 20 MC events"
      ;;
    sens_pdfbinslide_*)
      echo "stat. precision of F2^K per x_K bin, slide-like x_K bins (0.1 wide above 0.2), Q2 summed, and MC stat. uncertainty"
      ;;
    pdfband*_nominal_both)
      echo "x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, projected band, old and new B0, dotted: band centre (SCI+CSM)/2 at the bin centres"
      ;;
    pdfband*_nominal_old|pdfband*_nominal_new)
      echo "x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, projected band, dotted: band centre (SCI+CSM)/2 at the bin centres"
      ;;
    pdfbandslide_*_minmc_uv)
      echo "x_K u_v^K band, slide-like x_K bins: bins drawn with >= 10 (dark) and >= 3 (light) simulated signal events (left old B0, right new B0)"
      ;;
    pdfbandslide_*_minmc_glue)
      echo "x_K g^K (10 x_K)^2 band, slide-like x_K bins: bins drawn with >= 10 (dark) and >= 3 (light) simulated signal events (left old B0, right new B0)"
      ;;
    pdfbandslide_*_5e_uv)
      echo "x_K u_v^K band, slide-like x_K bins, minMC 3: true, reco, reco with E/p 0.9-1.6 and fixed reco e (E/p 0.9-1.2, 0.9-1.6) overlaid, same events (left old B0, right new B0)"
      ;;
    pdfbandslide_*_5e_glue)
      echo "x_K g^K (10 x_K)^2 band, slide-like x_K bins, minMC 3: true, reco, reco with E/p 0.9-1.6 and fixed reco e (E/p 0.9-1.2, 0.9-1.6) overlaid, same events (left old B0, right new B0)"
      ;;
    pdfbandslide_*_ecomp_nominal_uv)
      echo "x_K u_v^K band with the slide-like x_K bins, true vs reconstructed e (left old B0, right new B0), dotted: band centre (SCI+CSM)/2 at the bin centres"
      ;;
    pdfbandslide_*_ecomp_nominal_glue)
      echo "x_K g^K (10 x_K)^2 band with the slide-like x_K bins, true vs reconstructed e (left old B0, right new B0), dotted: band centre (SCI+CSM)/2 at the bin centres"
      ;;
    pdfbandslide_*_ecomp_uv)
      echo "x_K u_v^K band with the slide-like x_K bins: true vs reconstructed scattered e (left old B0, right new B0)"
      ;;
    pdfbandslide_*_ecomp_glue)
      echo "x_K g^K (10 x_K)^2 band with the slide-like x_K bins: true vs reconstructed scattered e (left old B0, right new B0)"
      ;;
    pdfbandslide_*_both)
      echo "x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins, old and new B0"
      ;;
    pdfbandslide_*)
      echo "x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right), DSE-SCI / DSE-CSM, band with the slide-like x_K bins"
      ;;
    sens_pdfbins_*)
      echo "stat. precision of F2^K per x_K bin of the x_K u_v^K band (Q2 summed), and MC stat. uncertainty"
      ;;
    sens_*)
      echo "stat. precision of F2^K per (x_K, Q2) bin at the luminosity of the run, and MC stat. uncertainty per bin"
      ;;
    combine_*)
      echo "precision per bin with S = Sullivan and B = Pythia Lambdas"
      ;;
    compare_acc_*_xsec)
      echo "the same variables as d sigma / dX: all Lambda -> p pi- and both daughters reconstructed"
      ;;
    compare_acc_*)
      echo "two samples: Lambda angle, |t|, p, decay z shapes; acceptance and A x eff vs each"
      ;;
    compare_ab_*)
      echo "with vs without afterburner: resolutions of |t| (total, beam, detector), x_L, Q2, x, x_K"
      ;;
    angle_mass_*_angle)
      echo "Lambda angle to the proton beam: distribution, and old / new B0 acceptance vs angle"
      ;;
    angle_mass_*_mass)
      echo "M(p pi-) of the signal pairs, old vs new B0, unit area, with Gaussian sigma"
      ;;
    lambda_true_kin_*)
      echo "true Lambda angle and momentum vs the Lambda-gun ranges"
      ;;
    pdfband_*_ecomp_uv)
      echo "x_K u_v^K with DSE-SCI / DSE-CSM: projected band with the true vs the reconstructed scattered e (left old B0, right new B0)"
      ;;
    pdfband_*_ecomp_glue)
      echo "x_K g^K (10 x_K)^2 with DSE-SCI / DSE-CSM: projected band with the true vs the reconstructed scattered e (left old B0, right new B0)"
      ;;
    check_reco12_vs_reco_*)
      echo "check: the bin rows of the reco12 and reco sensitivity printouts (slide-like bins) compared"
      ;;
    band_compare_slide_*)
      echo "projected x_K u_v^K band per way of finding the scattered e (true, reco, fixed reco with E/p 0.9-1.2 and 0.9-1.6, reco with 0.9-1.6), slide-like x_K bins, same events: band width vs x_K (top), S relative to the true e (bottom), old / new B0"
      ;;
    band_compare_*)
      echo "projected x_K u_v^K band per way of finding the scattered e (true, reco, fixed reco with E/p 0.9-1.2 and 0.9-1.6, reco with 0.9-1.6): band width vs x_K (top), S relative to the true e (bottom), old / new B0"
      ;;
    pdfband_*_both)
      echo "x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band, old and new B0"
      ;;
    pdfband_*)
      echo "x_K u_v^K (left) and x_K g^K (10 x_K)^2 (right) with DSE-SCI / DSE-CSM and the projected band"
      ;;
  esac
}

# show <command> <created files...>: the dry-run record of one command (each figure with what it shows). Optional variables of the caller:
# READS (files read, besides the event files in the command), NOTE (an extra comment line), PARALLEL=1 (runs in
# parallel with its neighbours in make_results.sh)
show() {
  local command=$1
  shift
  if [ "${PARALLEL:-0}" = 1 ]; then
    echo "# (in parallel with the neighbouring commands in make_results.sh)"
  fi
  echo "$command"
  local label="# reads:  "
  for f in ${READS:-}; do
    echo "$label $f"
    label="#         "
  done
  local width=0
  for f in "$@"; do
    if [ ${#f} -gt $width ]; then
      width=${#f}
    fi
  done
  label="# creates:"
  for f in "$@"; do
    local text=""
    if [[ $f == *.png ]]; then
      text=$(describe "$f")
      if [ -n "$text" ]; then
        text="<- $text"
      fi
    elif [[ $f == *.pdf ]] && [[ " $* " == *" ${f%.pdf}.png "* ]]; then
      text="(same figure)"
    fi
    if [ -n "$text" ]; then
      printf "%s %-*s  %s\n" "$label" "$width" "$f" "$text"
    else
      echo "$label $f"
    fi
    label="#         "
  done
  if [ -n "${NOTE:-}" ]; then
    echo "#          $NOTE"
  fi
  echo
}

# note <text>: a comment line in the dry-run record (nothing when running)
note() {
  if [ "$DRY_RUN" = 1 ]; then
    echo "# ===== $* ====="
  fi
}

# real_e: true if the realistic-electron commands are to run (REAL_E=1); in the dry run always true, with a comment,
# so that 0commands.sh keeps the record of the figures made with it
real_e() {
  if [ "$DRY_RUN" = 1 ]; then
    echo "# (the next command runs only with REAL_E=1: the realistic electron, off by default since 2026-12-24)"
    echo
    return 0
  fi
  [ "$REAL_E" = 1 ]
}

# run <macro> <txt base> <args...>: compiled macro, printout to <txt base>.txt (the first argument is quoted as a
# string, the others are passed as they are). Optional variables of the caller: APPEND=1 appends the printout to the
# .txt; CREATES = the files the macro writes besides the .txt (default: <txt base>.png and .pdf, none for
# macros/exploration)
run() {
  local macro=$1
  local out=$2
  shift 2
  local args="\"$1\""
  shift
  for a in "$@"; do
    args+=",$a"
  done
  local append=${APPEND:-0}
  if [ "$DRY_RUN" = 1 ]; then
    local created=""
    local redirect=">"
    if [ "$append" = 1 ]; then
      redirect=">>"
    else
      created="$out.txt"
    fi
    if [ -n "${CREATES+set}" ]; then
      created+=" $CREATES"
    elif [[ $macro != macros/exploration/* ]]; then
      created+=" $out.png $out.pdf"
    fi
    if [ "$append" = 1 ]; then
      NOTE="(appends its printout to $out.txt)" show "root -l -b -q '$macro+($args)' $redirect $out.txt" $created
    else
      show "root -l -b -q '$macro+($args)' $redirect $out.txt" $created
    fi
    return
  fi
  mkdir -p "$(dirname "$out")"
  echo "== $out"
  if [ "$append" = 1 ]; then
    root -l -b -q "$macro+($args)" 2>&1 | grep -vE "$FILTER" >> "$out.txt"
  else
    root -l -b -q "$macro+($args)" 2>&1 | grep -vE "$FILTER" > "$out.txt"
  fi
  tail -n +1 "$out.txt" | head -40
}

# figures <macro> <output> <fill arguments after the input and output...>: the files the plot step of a fill/plot macro
# writes (as listed in the macro headers)
figures() {
  local name
  name=$(basename "$1" .C)
  local out=$2
  shift 2
  case $name in
    lambda_dis)
      echo "$out.png $out.pdf"
      # with an x_L cut (third argument) also the x_L, |t| figure
      if [ -n "${3:-}" ] && awk "BEGIN {exit !($3 > 0)}"; then
        echo "${out}_xl_t.png ${out}_xl_t.pdf"
      fi
      ;;
    kaon_kinematics)
      echo "$out.png $out.pdf ${out}_xK.png ${out}_xK.pdf"
      ;;
    kaon_band_diagnostics)
      echo "${out}_eid.png ${out}_eid.pdf ${out}_mig.png ${out}_mig.pdf ${out}_y.png ${out}_y.pdf ${out}_fix.png ${out}_fix.pdf"
      ;;
    kaon_electron_id)
      echo "${out}_ep.png ${out}_ep.pdf ${out}_eff.png ${out}_eff.pdf"
      ;;
    kaon_ep_windows)
      echo "${out}_ep.png ${out}_ep.pdf ${out}_scan.png ${out}_scan.pdf ${out}_scaneic.png ${out}_scaneic.pdf"
      echo "${out}_scanboth.png ${out}_scanboth.pdf ${out}_scanscfiall.png ${out}_scanscfiall.pdf"
      echo "${out}_scansum.png ${out}_scansum.pdf ${out}_epkinds.png ${out}_epkinds.pdf ${out}_fate.png ${out}_fate.pdf"
      ;;
    compare_acc)
      echo "$out.png $out.pdf"
      # with both luminosities (fill arguments 3 and 4 after the title) also the cross-section figure
      if [ -n "${4:-}" ] && awk "BEGIN {exit !($3 > 0 && $4 > 0)}"; then
        echo "${out}_xsec.png ${out}_xsec.pdf"
      fi
      ;;
    *)
      echo "$out.png $out.pdf"
      ;;
  esac
}

# fillplot <macro> <output> <input> <more fill arguments...>: fill (reads the events of <input>, writes <output>.root and
# the printout <output>.txt), then plot (reads <output>.root, writes the figures, appends its printout to <output>.txt).
# For the macros with one input sample: lambda_dis.C, kaon_kinematics.C, kaon_sensitivity.C, electron_id.C, kaon_band_diagnostics.C,
# kaon_electron_id.C
fillplot() {
  local macro=$1
  local out=$2
  local input=$3
  shift 3
  note "$(basename "$macro"): $(basename "$out") (fill, then plot)"
  CREATES="$out.root" run "$macro" "$out" fill "\"$input\"" "\"$out\"" "$@"
  CREATES="$(figures "$macro" "$out" "$@")" APPEND=1 run "$macro" "$out" plot "\"$out.root\"" "\"$out\""
}

# fillplot2 <macro> <output> <filesA> <labelA> <filesB> <labelB> <title> <more fill arguments...>: the same for the
# macros comparing two samples (compare_acc.C, compare_ab.C); the plot step gets the .root file in the first input slot
fillplot2() {
  local macro=$1
  local out=$2
  local filesA=$3
  local labelA=$4
  local filesB=$5
  local labelB=$6
  local title=$7
  shift 7
  note "$(basename "$macro"): $(basename "$out") (fill, then plot)"
  CREATES="$out.root" run "$macro" "$out" fill "\"$filesA\"" "\"$labelA\"" "\"$filesB\"" "\"$labelB\"" "\"$out\"" \
      "\"$title\"" "$@"
  CREATES="$(figures "$macro" "$out" "$@")" APPEND=1 run "$macro" "$out" plot "\"$out.root\"" '""' '""' '""' "\"$out\""
}

# inpar <command...>: runs the command in the background (the caller waits for it); in the dry run in turn, marked as
# parallel
inpar() {
  if [ "$DRY_RUN" = 1 ]; then
    PARALLEL=1 "$@"
  else
    "$@" &
  fi
}

# precompile <macro ...>: compile the macros once (ACLiC), so that several runs can then start in parallel without
# compiling the same library at the same time
precompile() {
  if [ "$DRY_RUN" = 1 ]; then
    echo "# (make_results.sh first compiles $* once, so that the parallel runs do not compile them at the same time)"
    echo
    return
  fi
  for macro in "$@"; do
    root -l -b -q -e "gROOT->ProcessLine(\".L $macro+\")" > /dev/null 2>&1
  done
}

# slideplot <sensitivity output> <output> <title>: slide version of the precision plot (sens_slide_plot.C, plot only,
# from the .root of a kaon_sensitivity.C fill)
slideplot() {
  local sens=$1
  local out=$2
  local title=$3
  local command="root -l -b -q 'macros/kaon/sens_slide_plot.C+(\"$sens\",\"$out\",\"$title\")'"
  if [ "$DRY_RUN" = 1 ]; then
    READS="$sens.root" show "$command" "$out.png" "$out.pdf"
    return
  fi
  echo "== $out"
  root -l -b -q "macros/kaon/sens_slide_plot.C+(\"$sens\",\"$out\",\"$title\")" > /dev/null 2>&1
}

# cutflowplot <sensitivity output(s)> <output> <title>: signal cutflow bar chart (cutflow_plot.C, plot only, from the
# printout <sensitivity output>.txt of a kaon_sensitivity.C fill; two outputs "<old>,<new>": both geometries in one)
cutflowplot() {
  local sens=$1
  local out=$2
  local title=$3
  local command="root -l -b -q 'macros/kaon/cutflow_plot.C+(\"$sens\",\"$out\",\"$title\")'"
  if [ "$DRY_RUN" = 1 ]; then
    READS="${sens//,/.txt }.txt" show "$command" "$out.png" "$out.pdf"
    return
  fi
  echo "== $out"
  root -l -b -q "macros/kaon/cutflow_plot.C+(\"$sens\",\"$out\",\"$title\")" > /dev/null 2>&1
}

# pyrun <created files> <script> <arguments...>: a python script; its output to /dev/null
pyrun() {
  local created=$1
  shift
  if [ "$DRY_RUN" = 1 ]; then
    local command="python3"
    for a in "$@"; do
      command+=" '$a'"
    done
    show "$command > /dev/null" $created
    return
  fi
  python3 "$@" > /dev/null
}

# x_K u_v^K band (kaon_pdf_band.C): kaon_sensitivity.C with the x_K bins of the meson-structure group's projections
# (github.com/JeffersonLab/meson-structure, kaon-lambda/config.py) and all Q2 in one bin
PDFBAND_XK='"0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.4,1"'
PDFBAND_Q2='"1,500"'
# slide-like x_K edges (2026-12-22): as above below 0.2, then 0.1-wide bins as in the Lehigh slide-19 band (whose corners
# sit at the geometric centres of 0.1-0.2, 0.2-0.3, ..., 0.8-0.9); outputs *_pdfbinslide_* and pdfbandslide_*
PDFBAND_XK_SLIDE='"0.001,0.002,0.004,0.01,0.02,0.04,0.1,0.2,0.3,0.4,0.5,0.6,0.7,0.8,0.9,1"'

# pdfband <dir> <tag> [kind] [prefix] [nominal] [electrons]: x_K u_v^K and glue plots from
# <dir>/sens_pdfbins_<tag>_{old,new}_eme_{truth,reco}.txt (kaon_pdf_band.C writes its own .txt, so it is not run through
# run()); nominal=1: also the dotted band-centre line, outputs <prefix>_<tag>_eme_{truth,reco}_nominal*;
# electrons: the electron modes (default "truth reco"; "real" = the realistic electron, 2026-12-23; "fix12", "fix16" =
# the fixed reco electron, 2026-12-24)
pdfband() {
  local dir=$1
  local tag=$2
  local kind=${3:-pdfbins}
  local prefix=${4:-pdfband}
  local nominal=${5:-0}
  local electrons=${6:-truth reco}
  for e in $electrons; do
    local label="true scattered e^{-}"
    [ "$e" = reco ] && label="reconstructed scattered e^{-}"
    [ "$e" = real ] && label="realistic scattered e^{-} (position-matched cluster)"
    [[ $e == fix* ]] && label="fixed reco scattered e^{-} (E/p 0.9-${e:3:1}.${e:4:1})"
    [[ $e =~ ^reco[0-9]+$ ]] && label="reco scattered e^{-} (E/p 0.9-${e:4:1}.${e:5:1})"
    local out=$dir/${prefix}_${tag}_eme_$e
    local extra=""
    if [ "$nominal" = 1 ]; then
      out=${out}_nominal
      extra=",0.025,3,true"
    fi
    local old=$dir/sens_${kind}_${tag}_old_eme_$e.txt
    local new=$dir/sens_${kind}_${tag}_new_eme_$e.txt
    if [ "$DRY_RUN" = 1 ]; then
      READS="$old $new" show "root -l -b -q 'macros/kaon/kaon_pdf_band.C+(\"$old\",\"$new\",\"$out\",\"$label\"$extra)'" \
          "$out.txt" "${out}_old.png" "${out}_old.pdf" "${out}_new.png" "${out}_new.pdf" "${out}_both.png" "${out}_both.pdf"
      continue
    fi
    echo "== $out"
    root -l -b -q "macros/kaon/kaon_pdf_band.C+(\"$old\",\"$new\",\"$out\",\"$label\"$extra)" > /dev/null 2>&1
    cat "$out.txt"
  done
}

# pdfband_ecomp <dir> <tag> [kind] [prefix] [nominal]: the same band, true vs reconstructed electron per geometry
# (valence and glue figures), from <dir>/sens_pdfbins_<tag>_{old,new}_eme_{truth,reco}.txt; nominal=1: also the dotted
# band-centre line, outputs <prefix>_<tag>_eme_ecomp_nominal*
pdfband_ecomp() {
  local dir=$1
  local tag=$2
  local kind=${3:-pdfbins}
  local prefix=${4:-pdfband}
  local nominal=${5:-0}
  local p=$dir/sens_${kind}_${tag}
  local out=$dir/${prefix}_${tag}_eme_ecomp
  local extra=""
  if [ "$nominal" = 1 ]; then
    out=${out}_nominal
    extra=",0.025,3,true"
  fi
  local args="\"${p}_old_eme_truth.txt\",\"${p}_old_eme_reco.txt\",\"${p}_new_eme_truth.txt\",\"${p}_new_eme_reco.txt\",\"$out\"$extra"
  if [ "$DRY_RUN" = 1 ]; then
    READS="${p}_old_eme_truth.txt ${p}_old_eme_reco.txt ${p}_new_eme_truth.txt ${p}_new_eme_reco.txt" \
        show "root -l -b -q 'macros/kaon/kaon_pdf_band_ecomp.C+($args)'" \
        "$out.txt" "${out}_uv.png" "${out}_uv.pdf" "${out}_glue.png" "${out}_glue.pdf"
    return
  fi
  echo "== $out"
  root -l -b -q "macros/kaon/kaon_pdf_band_ecomp.C+($args)" > /dev/null 2>&1
  cat "$out.txt"
}

# pdfband_multi <outbase> <title> <bands>: overlaid bands (kaon_pdf_band_multi.C); bands = "label|minMC|colour|old|new;..."
# (first behind)
pdfband_multi() {
  local out=$1
  local title=$2
  local bands=$3
  local args="\"$bands\",\"$out\",\"$title\""
  if [ "$DRY_RUN" = 1 ]; then
    local reads=""
    local entry
    IFS=";" read -ra entries <<< "$bands"
    for entry in "${entries[@]}"; do
      IFS="|" read -r _ _ _ old new <<< "$entry"
      reads+=" $old $new"
    done
    READS="${reads# }" show "root -l -b -q 'macros/kaon/kaon_pdf_band_multi.C+($args)'" \
        "$out.txt" "${out}_uv.png" "${out}_uv.pdf" "${out}_glue.png" "${out}_glue.pdf"
    return
  fi
  echo "== $out"
  root -l -b -q "macros/kaon/kaon_pdf_band_multi.C+($args)" > /dev/null 2>&1
  cat "$out.txt"
}

# msf_events <sample> <geometry>: for a Sullivan production (e.g. msf_9x130_xl55_3; files in <sample>_ab/), prints
# "<files present> <files produced> <generated events in the files present> <sigma_F [nb]>". All files present: nKept
# of the _gen.txt summary; else the events counted in the HepMC files of the files present.
msf_events() {
  local sample=$1
  local g=$2
  local summary=$EIC_DATA/$sample/gen/${sample}_gen.txt
  local sigma
  local nkept
  local nfiles
  sigma=$(awk '/^MSF_COMBINED/{print $3}' "$summary" 2> /dev/null)
  nkept=$(awk '/^MSF_COMBINED/{print $5}' "$summary" 2> /dev/null)
  nfiles=$(awk '/^MSF_COMBINED/{print $9}' "$summary" 2> /dev/null)
  local files="$EIC_DATA/${sample}_ab/${sample}_ab_${g}_s*.eicreconnightly1127.edm4eic.root"
  local present
  present=$(ls $files 2> /dev/null | wc -l)
  local n=0
  if [ "$present" = "$nfiles" ]; then
    n=$nkept
  else
    for f in $files; do
      [ -f "$f" ] || continue
      local seed=${f##*_s}
      seed=${seed%%.*}
      n=$((n + $(grep -c "^E " "$EIC_DATA/${sample}_ab/gen/${sample}_ab_s$seed.hepmc")))
    done
  fi
  echo "$present ${nfiles:-0} $n ${sigma:-1}"
}

# ngen <seed...>: number of generated DIS events (GEN_SUMMARY) of the 9x130 Pythia samples with these seeds
ngen() {
  for s in "$@"; do
    grep -h GEN_SUMMARY "$DIS_9X130/logs/dis_lambda_9x130_s${s}_gen.log"
  done | awk '{g += $3} END {print g}'
}

# ===== 01 First look =====
if want 01; then
  R=results/01_first_look
  for g in old new; do
    run macros/exploration/b0_hit_origins.C $R/b0_hit_origins_$g "$LAMBDA_100EV/lambda_${g}_s42.edm4hep.root"
  done
  run macros/exploration/compare_tracks.C $R/tracks_containerreco_old_vs_new \
      "$LAMBDA_100EV/lambda_old_s42.containerreco.edm4eic.root" \
      "\"$LAMBDA_100EV/lambda_new_s42.containerreco.edm4eic.root\"" '"TrackerTruthSeeds"' '"TrackerTruthSeeds"'
  for g in old new; do
    run macros/exploration/compare_tracks.C $R/tracks_${g}_containerreco_vs_eicreconmain \
        "$LAMBDA_100EV/lambda_${g}_s42.containerreco.edm4eic.root" \
        "\"$LAMBDA_100EV/lambda_${g}_s42.eicreconmain.edm4eic.root\"" '"TrackerTruthSeeds"' '"B0TrackerTruthSeeds"'
  done
fi

# ===== 02 Geometric acceptance =====
if want 02; then
  for g in old new; do
    run macros/acceptance/b0_geometric_acceptance.C results/02_geometric_acceptance/geometric_acceptance_$g \
        "$GEANTINO/geantino_${g}_5000.edm4hep.root" '"results/02_geometric_acceptance/geometric_acceptance_'$g'"'
  done
fi

# ===== 03 Daughter acceptance =====
if want 03; then
  for g in old new; do
    run macros/acceptance/lambda_daughter_acceptance.C results/03_daughter_acceptance/daughter_acceptance_$g \
        "$LAMBDA_1000EV/lambda_${g}_s10?.edm4hep.root" '"results/03_daughter_acceptance/daughter_acceptance_'$g'"'
  done
fi

# ===== 04 Tracking efficiency, 05 acceptance x efficiency, 06 mass (10 keV and 5 keV B0 threshold) =====
for t in "" _5keV; do
  for g in old new; do
    f="$LAMBDA_1000EV/lambda_${g}_s10?.eicreconmain$t.edm4eic.root"
    tag=${g}${t:-_10keV}
    if want 04; then
      run macros/efficiency/lambda_tracking_efficiency.C results/04_tracking_efficiency/tracking_efficiency_$tag \
          "$f" '"results/04_tracking_efficiency/tracking_efficiency_'$tag'"'
    fi
    if want 05; then
      run macros/efficiency/lambda_acceptance_x_efficiency.C results/05_acceptance_x_efficiency/acceptance_x_efficiency_$tag \
          "$f" '"results/05_acceptance_x_efficiency/acceptance_x_efficiency_'$tag'"'
    fi
    if want 06; then
      run macros/mass/lambda_mass_reco.C results/06_mass/mass_reco_$tag "$f" '"results/06_mass/mass_reco_'$tag'"'
      run macros/mass/lambda_mass_notruth.C results/06_mass/mass_notruth_$tag "$f" '"results/06_mass/mass_notruth_'$tag'"'
      run macros/mass/lambda_ratio_truth.C results/06_mass/ratio_$tag "$f" '"results/06_mass/ratio_'$tag'"'
    fi
  done
done
if want 06; then
  for g in old new; do
    run macros/mass/lambda_mass_truth.C results/06_mass/mass_truth_$g \
        "$LAMBDA_1000EV/lambda_${g}_s10?.edm4hep.root" '"results/06_mass/mass_truth_'$g'"'
  done
fi

# ===== 07 Hit seeding =====
# Hit seeding of the B0 tracks (EICrecon#3116, built from its branch at 1ca147bc; 5 keV threshold by default).
# Truth and hit seeding come from the same files, i.e. the same events.
if want 07; then
  R=results/07_hit_seeding
  for g in old new; do
    f="$LAMBDA_1000EV/lambda_${g}_s10?.eicreconpr3116.edm4eic.root"
    for s in truth hit; do
      tag=${g}_$s
      run macros/efficiency/lambda_tracking_efficiency.C $R/tracking_efficiency_$tag "$f" "\"$R/tracking_efficiency_$tag\"" 3 "\"$s\""
      run macros/efficiency/lambda_acceptance_x_efficiency.C $R/acceptance_x_efficiency_$tag "$f" "\"$R/acceptance_x_efficiency_$tag\"" 3 "\"$s\""
      run macros/mass/lambda_mass_reco.C $R/mass_reco_$tag "$f" "\"$R/mass_reco_$tag\"" 0 "\"$s\""
      run macros/mass/lambda_mass_notruth.C $R/mass_notruth_$tag "$f" "\"$R/mass_notruth_$tag\"" 2.5 "\"$s\""
    done
    run macros/mass/lambda_mass_seeding_compare.C $R/mass_seeding_compare_$g "$f" "\"$R/mass_seeding_compare_$g\""
  done
fi

# ===== 08 Momentum =====
# Acceptance and efficiency vs Lambda momentum, 50-100 GeV (lambda_1000ev) + 100-275 GeV (lambda_100to275), both
# reconstructed with EICrecon#3116 (truth and hit seeding).
if want 08; then
  R=results/08_momentum
  for g in old new; do
    f="$LAMBDA_1000EV/lambda_${g}_s10?.eicreconpr3116.edm4eic.root,$EIC_DATA/lambda_100to275/lambda_${g}_s20?.eicreconpr3116.edm4eic.root"
    run macros/efficiency/lambda_vs_momentum.C $R/vs_momentum_$g "$f" "\"$R/vs_momentum_$g\""
  done
fi

# ===== 09 Lambda-tagged DIS =====
# Own production (Pythia8 NC DIS, Q2 > 1, events with a Lambda at < 25 mrad; scripts/production/dis_lambda_sample.sh)
# at 18x275 and 9x130, EICrecon#3116 (truth and hit seeding); and the ePIC campaign 26.07.3 SIDIS 9x130
# (pythia6-lhapdf ep, x 1e-3..1e-2, campaign reconstruction, campaign geometry; scripts/production/campaign_fetch.sh).
if want 09; then
  R=results/09_dis
  for g in old new; do
    fillplot macros/dis/lambda_dis.C $R/dis_$g "$EIC_DATA/lambda_dis/dis_lambda_${g}_s30?.eicreconpr3116.edm4eic.root"
    fillplot macros/dis/lambda_dis.C $R/dis_9x130_$g "$DIS_9X130/dis_lambda_9x130_${g}_s40?.eicreconpr3116.edm4eic.root"
  done
  fillplot macros/dis/lambda_dis.C $R/campaign_sidis_9x130 "$EIC_DATA/campaign/sidis_9x130/*.eicrecon.edm4eic.root"
fi

# ===== 11 Kaon structure function =====
# Sullivan region: the 9x130 Lambda-tagged DIS samples of 09 with x_L > 0.6 on the B0-direction Lambdas and on the
# forward (+,-) pairs; also <out>_xl_t.png (x_L, |t|, resolutions);
# kin_*: DIS kinematics from the scattered electron and x_K (macros/kaon/kaon_kinematics.C).
if want 11; then
  R=results/11_kaon_sf
  for g in old new; do
    # --- 1. The 1000-event samples (seeds 401, 402)
    F2=$DIS_9X130/dis_lambda_9x130_${g}_s40?.eicreconpr3116.edm4eic.root
    fillplot macros/dis/lambda_dis.C $R/dis_9x130_${g}_xl06 "$F2" 3 2.5 0.6
    # DIS kinematics from the scattered electron (own invariants with the true beams) and x_K = x / (1 - x_L)
    fillplot macros/kaon/kaon_kinematics.C $R/kin_9x130_$g "$F2"

    # --- 2. 10 000 events (condor 2026-11-25: seeds 403-422, EICrecon main 1125 with #3116, pinned container)
    F10=$(for s in $(seq 403 422); do
      printf "%s," "$DIS_9X130/dis_lambda_9x130_${g}_s$s.eicreconmain1125.edm4eic.root"
    done)
    fillplot macros/dis/lambda_dis.C $R/dis_9x130_${g}_xl06_10k "$F10" 3 2.5 0.6
    fillplot macros/kaon/kaon_kinematics.C $R/kin_9x130_${g}_10k "$F10"

    # --- 3. 20 000 events: + condor 2026-11-29 (seeds 423-442), same chain; s4?? = seeds 403-442
    F20="$DIS_9X130/dis_lambda_9x130_${g}_s4??.eicreconmain1125.edm4eic.root"
    fillplot macros/dis/lambda_dis.C $R/dis_9x130_${g}_xl06_20k "$F20" 3 2.5 0.6
    fillplot macros/kaon/kaon_kinematics.C $R/kin_9x130_${g}_20k "$F20"

    # --- 4. Expected statistical precision (kaon_sensitivity.C)
    # normalization from the generator logs (all generated DIS events, Lambda filter included) and Pythia
    # sigma(Q2 > 1) = 482.8 nb at 9x130
    fillplot macros/kaon/kaon_sensitivity.C $R/sens_9x130_${g}_10k "$F10" $(ngen $(seq 403 422)) 482.8
    if ls "$EIC_DATA"/lambda_dis_9x130/logs/dis_lambda_9x130_s442_gen.log > /dev/null 2>&1; then
      fillplot macros/kaon/kaon_sensitivity.C $R/sens_9x130_${g}_20k "$F20" $(ngen $(seq 403 442)) 482.8
      # the same with the scattered electron found without truth (KaonKin.h PickElectron)
      fillplot macros/kaon/kaon_kinematics.C $R/kin_9x130_${g}_20k_recoe "$F20" 0.6 2.5 0.010 0.05 0.01 "\"reco\""
      fillplot macros/kaon/kaon_sensitivity.C $R/sens_9x130_${g}_20k_recoe "$F20" $(ngen $(seq 403 442)) 482.8 \
          10 0.6 0.01 0.95 0.05 0.010 2.5 "\"reco\""
    fi
  done
fi

# ===== 12 Sullivan signal model =====
# (2026-11-30) eic_mesonsf_generator v1.0.0 + Sullivan reweighting (scripts/gen/msf_reweight.C), 10 000 events at
# 9x130 = 2.38941 nb (msf_9x130_s501..520, nightly 2026-11-27, RECO=container, RTAG=nightly1127).
# Lambda side, kinematics, expected precision with the electron method (no hadronic final state in this sample), the
# same for the Pythia 20k, S = Sullivan / B = Pythia (sens_combine.py), and the acceptance comparison (compare_acc.C).
if want 12; then
  R=results/12_kaon_sullivan
  for g in old new; do
    MSF="$EIC_DATA/msf_9x130/msf_9x130_${g}_s5??.eicreconnightly1127.edm4eic.root"
    PYTHIA="$DIS_9X130/dis_lambda_9x130_${g}_s4??.eicreconmain1125.edm4eic.root"
    # --- 1. Sullivan sample, and S/B against the Pythia 20k
    fillplot macros/dis/lambda_dis.C $R/dis_msf_9x130_${g}_xl06 "$MSF" 3 2.5 0.6
    fillplot macros/kaon/kaon_kinematics.C $R/kin_msf_9x130_$g "$MSF"
    for e in truth reco; do
      fillplot macros/kaon/kaon_sensitivity.C $R/sens_msf_9x130_${g}_eme_$e "$MSF" \
          10000 2.38941 10 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\""
      fillplot macros/kaon/kaon_sensitivity.C $R/sens_pythia_9x130_${g}_20k_eme_$e "$PYTHIA" \
          307297 482.8 10 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\""
      C=$R/combine_9x130_${g}_eme_$e
      pyrun "$C.txt $C.png $C.pdf" macros/kaon/sens_combine.py $R/sens_msf_9x130_${g}_eme_$e.txt \
          $R/sens_pythia_9x130_${g}_20k_eme_$e.txt $C "($g B0, $e e$^-$, electron method)"
    done
    fillplot2 macros/kaon/compare_acc.C $R/compare_acc_9x130_$g "$PYTHIA" "Pythia DIS (20k)" "$MSF" "Sullivan (10k)" \
        "9#times130, $g B0" 0.6 130 0.6365 4.185

    # --- 2. The same Sullivan events through the afterburner (abconv --preset=ip6_ep_130x9 == 130x10;
    #        ddsim XBOOST=0): msf_9x130_ab
    MSF_AB="$EIC_DATA/msf_9x130_ab/msf_9x130_ab_${g}_s5??.eicreconnightly1127.edm4eic.root"
    fillplot macros/dis/lambda_dis.C $R/dis_msfab_9x130_${g}_xl06 "$MSF_AB" 3 2.5 0.6
    fillplot2 macros/kaon/compare_ab.C $R/compare_ab_9x130_$g "$MSF" "Sullivan, no afterburner" "$MSF_AB" \
        "Sullivan, afterburner" "9#times130, $g B0"
    fillplot2 macros/kaon/compare_acc.C $R/compare_acc_ab_9x130_$g "$MSF" "Sullivan, no afterburner" "$MSF_AB" \
        "Sullivan, afterburner" "9#times130, $g B0" 0.6 130 4.185 4.185
    for e in truth reco; do
      fillplot macros/kaon/kaon_sensitivity.C $R/sens_msfab_9x130_${g}_eme_$e "$MSF_AB" \
          10000 2.38941 10 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\""
    done
  done
fi

# ===== 13 Kaon structure function: the 111k Sullivan sample =====
# Step 9 (2026-12-09): 111 632 Sullivan events, generator filter 5-21 mrad and x_L > 0.55, sigma_F = 0.808447 nb
# (138.1 pb^-1), through the afterburner (msf_9x130_xl55_ab, reconstruction files only). Lambda side, kinematics,
# expected precision at 1 fb^-1 (the expected 9x130 luminosity; electron method, true and reconstructed electron),
# and a normalization check: in the region common
# to both filters (5.5-20 mrad, x_L > 0.6) the cross section must agree with the 10k afterburner sample (msf_9x130_ab).
if want 13; then
  R=results/13_kaon_sullivan_111k
  for g in old new; do
    MSF_AB="$EIC_DATA/msf_9x130_ab/msf_9x130_ab_${g}_s5??.eicreconnightly1127.edm4eic.root"
    MSF_111K="$EIC_DATA/msf_9x130_xl55_ab/msf_9x130_xl55_ab_${g}_s???.eicreconnightly1127.edm4eic.root"
    fillplot macros/dis/lambda_dis.C $R/dis_msf111k_9x130_${g}_xl06 "$MSF_111K" 3 2.5 0.6
    fillplot macros/kaon/kaon_kinematics.C $R/kin_msf111k_9x130_$g "$MSF_111K"
    for e in truth reco; do
      fillplot macros/kaon/kaon_sensitivity.C $R/sens_msf111k_9x130_${g}_eme_$e "$MSF_111K" \
          111632 0.808447 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\""
      # the same with the x_K bins of the x_K u_v^K band, Q2 summed (step 11, 2026-12-13)
      fillplot macros/kaon/kaon_sensitivity.C $R/sens_pdfbins_msf111k_9x130_${g}_eme_$e "$MSF_111K" \
          111632 0.808447 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\"" $PDFBAND_XK $PDFBAND_Q2
      # the same with the slide-like x_K edges (0.1-wide bins above 0.2; 2026-12-22)
      fillplot macros/kaon/kaon_sensitivity.C $R/sens_pdfbinslide_msf111k_9x130_${g}_eme_$e "$MSF_111K" \
          111632 0.808447 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\"" $PDFBAND_XK_SLIDE $PDFBAND_Q2
    done
    # kinematics with the reconstructed electron (no truth), and the electron-finding study (20 files = 10,000 events),
    # as for the Pythia sample in section 11; the Sullivan sample has no hadronic system X (only the generator's K+), so
    # only the electron method is meaningful in these plots
    fillplot macros/kaon/kaon_kinematics.C $R/kin_msf111k_9x130_${g}_recoe "$MSF_111K" 0.6 2.5 0.010 0.05 0.01 "\"reco\""
    F20=$(for s in $(seq 601 620); do
      printf "%s," "$EIC_DATA/msf_9x130_xl55_ab/msf_9x130_xl55_ab_${g}_s$s.eicreconnightly1127.edm4eic.root"
    done)
    fillplot macros/kaon/electron_id.C $R/electron_id_msf111k_9x130_$g "$F20"
    # why the x_K band is wider with the reconstructed electron and stops at x_K ~ 0.6: electron identification and
    # x_K migration with the band's selection and bins (2026-12-22; ~27 min per geometry)
    fillplot macros/kaon/kaon_band_diagnostics.C $R/diag_msf111k_9x130_$g "$MSF_111K"
    # the realistic electron (no truth: EICrecon's stored position matches, its E/p rule; 2026-12-23): electron
    # identification by cluster scheme, and the band's sensitivity table with it (the slimmed batches lack the
    # calorimeter collections, so 111k only)
    if real_e; then
      fillplot macros/kaon/kaon_electron_id.C $R/eid_msf111k_9x130_$g "$MSF_111K"
    fi
    if real_e; then
      fillplot macros/kaon/kaon_sensitivity.C $R/sens_pdfbins_msf111k_9x130_${g}_eme_real "$MSF_111K" \
          111632 0.808447 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"real\"" "\"electron\"" $PDFBAND_XK $PDFBAND_Q2
    fi
    fillplot2 macros/kaon/compare_acc.C $R/compare_acc_10k_111k_9x130_$g "$MSF_AB" "Sullivan 10k, afterburner" \
        "$MSF_111K" "Sullivan 111k, afterburner" "9#times130, $g B0" 0.6 130 4.185 138.082
  done
  # x_K u_v^K with the DSE-SCI / DSE-CSM curves and the projected 1 fb^-1 band (step 11)
  pdfband $R msf111k_9x130
  pdfband_ecomp $R msf111k_9x130
  if real_e; then
    pdfband $R msf111k_9x130 pdfbins pdfband 0 real
  fi
  # the same band with the slide-like x_K edges
  pdfband $R msf111k_9x130 pdfbinslide pdfbandslide
  pdfband_ecomp $R msf111k_9x130 pdfbinslide pdfbandslide

  # --- Plots for the talk (2026-12-11 to 2026-12-14). Fill steps write .root files, plot steps only read them.
  F_OLD="$EIC_DATA/msf_9x130_xl55_ab/msf_9x130_xl55_ab_old_s???.eicreconnightly1127.edm4eic.root"
  F_NEW="$EIC_DATA/msf_9x130_xl55_ab/msf_9x130_xl55_ab_new_s???.eicreconnightly1127.edm4eic.root"
  precompile macros/kaon/b0_angle_mass.C macros/kaon/sens_slide_plot.C macros/kaon/lambda_true_kin.C
  # Lambda angle distribution with the old / new B0 acceptance vs angle, and the normalized mass peaks with a Gaussian
  # sigma (b0_angle_mass.C): fill old and new in parallel, then plot
  A=$R/angle_mass_msf111k_9x130
  CREATES="${A}_old.root" inpar run macros/kaon/b0_angle_mass.C ${A}_old_fill fill "\"$F_OLD\"" "\"${A}_old\"" "\"old B0\""
  CREATES="${A}_new.root" inpar run macros/kaon/b0_angle_mass.C ${A}_new_fill fill "\"$F_NEW\"" "\"${A}_new\"" "\"new B0\""
  wait
  CREATES="${A}_angle.png ${A}_angle.pdf ${A}_mass.png ${A}_mass.pdf" run macros/kaon/b0_angle_mass.C $A plot \
      "\"${A}_old.root,${A}_new.root\"" "\"$A\"" "\"Sullivan 111k, 9#times130, afterburner\""
  # slide version of the per-bin precision plot (reconstructed electron, 1 fb^-1 only, open markers for bins with
  # < 20 simulated signal events): plot step only, from the sens_msf111k_*.root files written above
  for g in old new; do
    slideplot $R/sens_msf111k_9x130_${g}_eme_reco $R/sens_slide_msf111k_9x130_${g}_eme_reco "$g B0, reco e^{-}, 1 fb^{-1}"
  done
  # true Lambda angle and momentum vs the Lambda-gun ranges (lambda_true_kin.C; truth only, so one geometry is enough):
  # 4 fills in parallel (part c of 4: every 4th file of the sorted list), then the plot
  T=$R/lambda_true_kin_msf111k_9x130
  for c in 0 1 2 3; do
    CREATES="${T}_part$c.root" inpar run macros/kaon/lambda_true_kin.C ${T}_part$c fill "\"$F_OLD\"" "\"${T}_part$c\"" \
        '""' 0.6 130 $c 4
  done
  wait
  run macros/kaon/lambda_true_kin.C $T plot "\"${T}_part0.root,${T}_part1.root,${T}_part2.root,${T}_part3.root\"" \
      "\"$T\"" "\"Sullivan 9#times130 (111,632 events)\""
fi

# ===== 14 Kaon structure function: the combined Sullivan sample =====
# The 111k sample (msf_9x130_xl55_ab, 2026-12-09) plus the second production (msf_9x130_xl55_2_ab, 2026-12-13: same
# generator filter and the same fixed wmax = 1, so all events are equivalent and simply add up; slimmed output). Uses the
# reconstruction files that exist when it runs: the normalization is computed from them, per geometry,
#   L = 111,632 / sigma_F(111k) + N_new / sigma_F(new),  nGen = 111,632 + N_new,  sigma_eff = nGen / L,
# with N_new = generated events in the new files present (all 1410 present: nKept of the _gen.txt summary, else counted
# in their HepMC files) and sigma_F from the _gen.txt summaries.
# Same macros and arguments as section 13 (1 fb^-1), plus the plots of section 13 for the talk (angle and mass, slide
# version of the precision plot, true Lambda angle and momentum). The runs of one geometry go in parallel (reading the
# 111k files, ~140 GB per run, takes ~25-35 min).
if want 14; then
  R=results/14_kaon_sullivan_combined
  if [ "$DRY_RUN" != 1 ]; then
    mkdir -p $R
  fi
  precompile macros/dis/lambda_dis.C macros/kaon/kaon_kinematics.C macros/kaon/kaon_sensitivity.C \
      macros/kaon/b0_angle_mass.C macros/kaon/lambda_true_kin.C macros/kaon/sens_slide_plot.C
  SIGMA_111K=0.808447
  SUMMARY="$EIC_DATA/msf_9x130_xl55_2/gen/msf_9x130_xl55_2_gen.txt"
  SIGMA_NEW=$(awk '/^MSF_COMBINED/{print $3}' "$SUMMARY")
  N_KEPT=$(awk '/^MSF_COMBINED/{print $5}' "$SUMMARY")
  N_FILES=$(awk '/^MSF_COMBINED/{print $9}' "$SUMMARY")
  A=$R/angle_mass_msfall_9x130
  T=$R/lambda_true_kin_msfall_9x130
  for g in old new; do
    MSF_111K="$EIC_DATA/msf_9x130_xl55_ab/msf_9x130_xl55_ab_${g}_s???.eicreconnightly1127.edm4eic.root"
    MSF_NEW="$EIC_DATA/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_${g}_s*.eicreconnightly1127.edm4eic.root"
    N_PRESENT=$(ls $MSF_NEW 2> /dev/null | wc -l)
    N_NEW=0
    if [ "$N_PRESENT" = "$N_FILES" ]; then
      N_NEW=$N_KEPT
    else
      for f in $MSF_NEW; do
        [ -f "$f" ] || continue
        seed=${f##*_s}
        seed=${seed%%.*}
        N_NEW=$((N_NEW + $(grep -c "^E " "$EIC_DATA/msf_9x130_xl55_2_ab/gen/msf_9x130_xl55_2_ab_s$seed.hepmc")))
      done
    fi
    read NGEN SIGMA_EFF LUMI_PB < <(python3 -c "
n1, s1, n2, s2 = 111632, $SIGMA_111K, $N_NEW, ${SIGMA_NEW:-1}
lumi = n1 / s1 + (n2 / s2 if n2 else 0)       # nb^-1
print(n1 + n2, (n1 + n2) / lumi, lumi / 1e3)")
    NORMALIZATION="normalization ($g B0): new events $N_NEW ($N_PRESENT of $N_FILES files), nGen $NGEN, sigma_eff $SIGMA_EFF nb, L_MC $LUMI_PB pb^-1"
    if [ "$DRY_RUN" = 1 ]; then
      echo "# $NORMALIZATION"
      echo "# (computed by make_results.sh; written to $R/normalization_9x130_$g.txt)"
      echo
    else
      echo "== $R $NORMALIZATION" | tee $R/normalization_9x130_$g.txt
    fi
    FILES="$MSF_111K,$MSF_NEW"
    inpar fillplot macros/dis/lambda_dis.C $R/dis_msfall_9x130_${g}_xl06 "$FILES" 3 2.5 0.6
    for e in truth reco; do
      inpar fillplot macros/kaon/kaon_kinematics.C $R/kin_msfall_9x130_${g}_$e "$FILES" 0.6 2.5 0.010 0.05 0.01 "\"$e\""
      inpar fillplot macros/kaon/kaon_sensitivity.C $R/sens_msfall_9x130_${g}_eme_$e "$FILES" \
          $NGEN $SIGMA_EFF 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\""
      inpar fillplot macros/kaon/kaon_sensitivity.C $R/sens_pdfbins_msfall_9x130_${g}_eme_$e "$FILES" \
          $NGEN $SIGMA_EFF 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\"" $PDFBAND_XK $PDFBAND_Q2
      # the same with the slide-like x_K edges (0.1-wide bins above 0.2; 2026-12-22)
      inpar fillplot macros/kaon/kaon_sensitivity.C $R/sens_pdfbinslide_msfall_9x130_${g}_eme_$e "$FILES" \
          $NGEN $SIGMA_EFF 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\"" $PDFBAND_XK_SLIDE $PDFBAND_Q2
    done
    # angle and mass (b0_angle_mass.C, fill of this geometry)
    CREATES="${A}_$g.root" inpar run macros/kaon/b0_angle_mass.C ${A}_${g}_fill fill "\"$FILES\"" "\"${A}_$g\"" \
        "\"$g B0\""
    # true Lambda angle and momentum (lambda_true_kin.C; truth only: once, with the old-B0 files, all files in one fill)
    if [ $g = old ]; then
      CREATES="${T}_fill.root" inpar run macros/kaon/lambda_true_kin.C ${T}_fill fill "\"$FILES\"" "\"${T}_fill\"" '""'
    fi
    wait
  done
  # x_K u_v^K with the DSE-SCI / DSE-CSM curves and the projected 1 fb^-1 band
  pdfband $R msfall_9x130
  pdfband_ecomp $R msfall_9x130
  # the same band with the slide-like x_K edges
  pdfband $R msfall_9x130 pdfbinslide pdfbandslide
  pdfband_ecomp $R msfall_9x130 pdfbinslide pdfbandslide
  # the same with the dotted band-centre line
  pdfband_ecomp $R msfall_9x130 pdfbinslide pdfbandslide 1
  # plot steps of the plots for the talk
  NGEN_TEXT=$(python3 -c "print(f'{$NGEN:,}')")
  CREATES="${A}_angle.png ${A}_angle.pdf ${A}_mass.png ${A}_mass.pdf" run macros/kaon/b0_angle_mass.C $A plot \
      "\"${A}_old.root,${A}_new.root\"" "\"$A\"" "\"Sullivan combined ($NGEN_TEXT events), 9#times130, afterburner\""
  for g in old new; do
    slideplot $R/sens_msfall_9x130_${g}_eme_reco $R/sens_slide_msfall_9x130_${g}_eme_reco "$g B0, reco e^{-}, 1 fb^{-1}"
  done
  run macros/kaon/lambda_true_kin.C $T plot "\"${T}_fill.root\"" "\"$T\"" "\"Sullivan 9#times130 ($NGEN_TEXT events)\""
fi

# ===== 15 Kaon structure function: the three Sullivan productions =====
# The 111k sample (msf_9x130_xl55_ab, 2026-12-09), the second production (msf_9x130_xl55_2_ab, 2026-12-13) and the
# third (msf_9x130_xl55_3_ab, 2026-12-22): same generator filter and the same fixed wmax = 1, so all events are
# equivalent and simply add up; the second and third have slimmed output. Uses the reconstruction files that exist when
# it runs; the normalization is computed from them, per geometry,
#   L = 111,632 / sigma_F(111k) + N_2 / sigma_F(2) + N_3 / sigma_F(3),  nGen = 111,632 + N_2 + N_3,  sigma_eff = nGen / L,
# with N_i and sigma_F(i) from msf_events (generated events in the files present, sigma_F of the _gen.txt summary).
# Same macros, arguments and plots as section 14 (1 fb^-1). Since 2026-12-29 also the signal cutflow as bar charts
# (cutflow_plot.C, per geometry and electron and both geometries together, from the fill printouts; background per step
# once the fill has run with the per-step candidates of kaon_sensitivity.C, before that the signal only).
if want 15; then
  R=results/15_kaon_sullivan_combined3
  if [ "$DRY_RUN" != 1 ]; then
    mkdir -p $R
  fi
  precompile macros/dis/lambda_dis.C macros/kaon/kaon_kinematics.C macros/kaon/kaon_sensitivity.C \
      macros/kaon/b0_angle_mass.C macros/kaon/lambda_true_kin.C macros/kaon/sens_slide_plot.C macros/kaon/cutflow_plot.C
  SIGMA_111K=0.808447
  A=$R/angle_mass_msfall3_9x130
  T=$R/lambda_true_kin_msfall3_9x130
  for g in old new; do
    MSF_111K="$EIC_DATA/msf_9x130_xl55_ab/msf_9x130_xl55_ab_${g}_s???.eicreconnightly1127.edm4eic.root"
    MSF_2="$EIC_DATA/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_${g}_s*.eicreconnightly1127.edm4eic.root"
    MSF_3="$EIC_DATA/msf_9x130_xl55_3_ab/msf_9x130_xl55_3_ab_${g}_s*.eicreconnightly1127.edm4eic.root"
    read P2 F2 N2 SIGMA_2 < <(msf_events msf_9x130_xl55_2 $g)
    read P3 F3 N3 SIGMA_3 < <(msf_events msf_9x130_xl55_3 $g)
    read NGEN SIGMA_EFF LUMI_PB < <(python3 -c "
n1, s1, n2, s2, n3, s3 = 111632, $SIGMA_111K, $N2, $SIGMA_2, $N3, $SIGMA_3
lumi = n1 / s1 + (n2 / s2 if n2 else 0) + (n3 / s3 if n3 else 0)       # nb^-1
print(n1 + n2 + n3, (n1 + n2 + n3) / lumi, lumi / 1e3)")
    NORMALIZATION="normalization ($g B0): second production $N2 events ($P2 of $F2 files), third $N3 events ($P3 of $F3 files), nGen $NGEN, sigma_eff $SIGMA_EFF nb, L_MC $LUMI_PB pb^-1"
    if [ "$DRY_RUN" = 1 ]; then
      echo "# $NORMALIZATION"
      echo "# (computed by make_results.sh; written to $R/normalization_9x130_$g.txt)"
      echo
    else
      echo "== $R $NORMALIZATION" | tee $R/normalization_9x130_$g.txt
    fi
    FILES="$MSF_111K,$MSF_2,$MSF_3"
    inpar fillplot macros/dis/lambda_dis.C $R/dis_msfall3_9x130_${g}_xl06 "$FILES" 3 2.5 0.6
    for e in truth reco; do
      inpar fillplot macros/kaon/kaon_kinematics.C $R/kin_msfall3_9x130_${g}_$e "$FILES" 0.6 2.5 0.010 0.05 0.01 "\"$e\""
      inpar fillplot macros/kaon/kaon_sensitivity.C $R/sens_msfall3_9x130_${g}_eme_$e "$FILES" \
          $NGEN $SIGMA_EFF 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\""
      inpar fillplot macros/kaon/kaon_sensitivity.C $R/sens_pdfbins_msfall3_9x130_${g}_eme_$e "$FILES" \
          $NGEN $SIGMA_EFF 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\"" $PDFBAND_XK $PDFBAND_Q2
    done
    # angle and mass (b0_angle_mass.C, fill of this geometry)
    CREATES="${A}_$g.root" inpar run macros/kaon/b0_angle_mass.C ${A}_${g}_fill fill "\"$FILES\"" "\"${A}_$g\"" \
        "\"$g B0\""
    # true Lambda angle and momentum (lambda_true_kin.C; truth only: once, with the old-B0 files, all files in one fill)
    if [ $g = old ]; then
      CREATES="${T}_fill.root" inpar run macros/kaon/lambda_true_kin.C ${T}_fill fill "\"$FILES\"" "\"${T}_fill\"" '""'
    fi
    wait
  done
  # x_K u_v^K with the DSE-SCI / DSE-CSM curves and the projected 1 fb^-1 band
  pdfband $R msfall3_9x130
  # plot steps of the plots for the talk
  NGEN_TEXT=$(python3 -c "print(f'{$NGEN:,}')")
  CREATES="${A}_angle.png ${A}_angle.pdf ${A}_mass.png ${A}_mass.pdf" run macros/kaon/b0_angle_mass.C $A plot \
      "\"${A}_old.root,${A}_new.root\"" "\"$A\"" "\"Sullivan, three productions ($NGEN_TEXT events), 9#times130, afterburner\""
  for g in old new; do
    slideplot $R/sens_msfall3_9x130_${g}_eme_reco $R/sens_slide_msfall3_9x130_${g}_eme_reco "$g B0, reco e^{-}, 1 fb^{-1}"
  done
  # signal cutflow bar charts (cutflow_plot.C, from the fill printouts)
  for g in old new; do
    for e in truth reco; do
      ELECTRON=true
      if [ $e = reco ]; then
        ELECTRON=reco
      fi
      cutflowplot $R/sens_msfall3_9x130_${g}_eme_$e $R/cutflow_msfall3_9x130_${g}_eme_$e "$g B0, $ELECTRON e^{-}"
    done
  done
  for e in truth reco; do
    ELECTRON=true
    if [ $e = reco ]; then
      ELECTRON=reco
    fi
    cutflowplot $R/sens_msfall3_9x130_old_eme_$e,$R/sens_msfall3_9x130_new_eme_$e $R/cutflow_msfall3_9x130_both_eme_$e \
        "$ELECTRON e^{-}"
  done
  run macros/kaon/lambda_true_kin.C $T plot "\"${T}_fill.root\"" "\"$T\"" "\"Sullivan 9#times130 ($NGEN_TEXT events)\""
fi

# ===== 16 E/p windows of the scattered-electron candidates =====
# Which E/p window for the scattered-electron candidates (kaon_ep_windows.C, 2026-12-24): with the band selection
# (true e), the E/p of the truth-matched track per kind of cluster (EICrecon; barrel ScFi "fix" for the tracks without
# an EICrecon cluster; inclusive; ScFi cluster for every track; EcalEndcapN + ScFi) and eta region, and the electron
# pick vs the upper edge of the E/p window (ScFi-fix window, EICrecon window without the fix, one common window, the
# common window with the ScFi cluster in the transition and barrel or with EcalEndcapN + ScFi in the transition).
# Since 2026-12-27 also the fate of the truth-matched track with EICrecon's reco e (the electron-identification figure
# of section 13 on the large sample, tracks without an EICrecon cluster split by whether a ScFi cluster exists) and the
# E/p of the three kinds of cluster overlaid; association names "ScFi cluster only" and "fixed e"; no grid in the scans.
# Batches 2 and 3 (msf_9x130_xl55_{2,3}_ab, with the
# calorimeter collections since their re-simulation of 2026-12-23; batch 3 old s2288 was not re-simulated and is left
# out). One fill per geometry and batch (the four in parallel; file lists in $EIC_WORK), the two batches added with
# hadd, then the plot step. The Sullivan sample has no hadronic final state: the cost of a wider window (wrong picks)
# cannot be measured with it.
if want 16; then
  R=results/16_kaon_ep_windows
  if [ "$DRY_RUN" != 1 ]; then
    mkdir -p $R "$EIC_WORK/ep_lists"
  fi
  precompile macros/kaon/kaon_ep_windows.C
  for g in old new; do
    for b in 2 3; do
      S=msf_9x130_xl55_${b}_ab
      LIST=$EIC_WORK/ep_lists/${S}_$g.txt
      if [ "$DRY_RUN" = 1 ]; then
        show "ls $EIC_DATA/$S/${S}_${g}_s*.eicreconnightly1127.edm4eic.root | grep -v _old_s2288. > $LIST" $LIST
      else
        ls $EIC_DATA/$S/${S}_${g}_s*.eicreconnightly1127.edm4eic.root | grep -v "_old_s2288\." > $LIST
      fi
      CREATES="$R/ep_msf23_9x130_${g}_b$b.root" inpar run macros/kaon/kaon_ep_windows.C $R/ep_msf23_9x130_${g}_b$b \
          fill "\"@$LIST\"" "\"$R/ep_msf23_9x130_${g}_b$b\""
    done
  done
  wait
  for g in old new; do
    OUT=$R/ep_msf23_9x130_$g
    if [ "$DRY_RUN" = 1 ]; then
      show "hadd -f $OUT.root ${OUT}_b2.root ${OUT}_b3.root" $OUT.root
    else
      hadd -f $OUT.root ${OUT}_b2.root ${OUT}_b3.root > /dev/null
    fi
    CREATES="$(figures macros/kaon/kaon_ep_windows.C $OUT)" run macros/kaon/kaon_ep_windows.C $OUT plot "\"$OUT.root\"" \
        "\"$OUT\""
  done
fi

# ===== 17 The fixed reconstructed electron =====
# The scattered electron found without truth, with the electron candidates' cluster taken as EICrecon's if the track has
# one, else the largest barrel ScFi cluster of its MC particle (the "fixed reco e", kaon_sensitivity.C electron modes
# fixNN, 2026-12-24; E/p window chosen in section 16): in two steps, first the new cluster association with EICrecon's
# window (fix12: E/p 0.9-1.2), then the wider window (fix16: 0.9-1.6). The sample and normalization of section 15
# (111k + second + third production) except batch 3 old s2288 (no calorimeter collections; its generated events are
# taken out of nGen). Per geometry and mode the sensitivity fill and plot (default bins and the band's x_K bins); the
# x_K u_v^K band per mode; then the band and S of true e, reco e (section 15) and the two fixed modes side by side.
# The same with the slide-like x_K bins (0.1 wide above 0.2; 2026-12-24, user), there for all four electrons on this
# sample (true and reco e included, so that the four use the same events): fills, band per electron, comparison.
# Since 2026-12-25 (user) also reco16, the reco rule with E/p 0.9-1.6 and EICrecon's clusters only (the window without
# the ScFi clusters), in all three binnings, and reco12 (the same with 0.9-1.2) with the slide-like bins, compared row
# by row with reco (check_reco12_vs_reco_9x130_<g>.txt).
if want 17; then
  R=results/17_kaon_fixed_e
  R15=results/15_kaon_sullivan_combined3
  if [ "$DRY_RUN" != 1 ]; then
    mkdir -p $R "$EIC_WORK/fix_lists"
  fi
  precompile macros/kaon/kaon_sensitivity.C
  SIGMA_111K=0.808447
  for g in old new; do
    LIST=$EIC_WORK/fix_lists/msfall3_9x130_$g.txt
    FILES_GLOB="$EIC_DATA/msf_9x130_xl55_ab/msf_9x130_xl55_ab_${g}_s???.eicreconnightly1127.edm4eic.root"
    FILES_GLOB+=" $EIC_DATA/msf_9x130_xl55_2_ab/msf_9x130_xl55_2_ab_${g}_s*.eicreconnightly1127.edm4eic.root"
    FILES_GLOB+=" $EIC_DATA/msf_9x130_xl55_3_ab/msf_9x130_xl55_3_ab_${g}_s*.eicreconnightly1127.edm4eic.root"
    if [ "$DRY_RUN" = 1 ]; then
      show "ls $FILES_GLOB | grep -v _xl55_3_ab_old_s2288. > $LIST" $LIST
    else
      ls $FILES_GLOB | grep -v "_xl55_3_ab_old_s2288\." > $LIST
    fi
    read P2 F2 N2 SIGMA_2 < <(msf_events msf_9x130_xl55_2 $g)
    read P3 F3 N3 SIGMA_3 < <(msf_events msf_9x130_xl55_3 $g)
    # batch 3 old s2288 left out: its generated events out of N3
    N3_OUT=0
    if [ $g = old ] && [ -f "$EIC_DATA/msf_9x130_xl55_3_ab/msf_9x130_xl55_3_ab_old_s2288.eicreconnightly1127.edm4eic.root" ]; then
      N3_OUT=$(grep -c "^E " "$EIC_DATA/msf_9x130_xl55_3_ab/gen/msf_9x130_xl55_3_ab_s2288.hepmc")
    fi
    N3=$((N3 - N3_OUT))
    read NGEN SIGMA_EFF LUMI_PB < <(python3 -c "
n1, s1, n2, s2, n3, s3 = 111632, $SIGMA_111K, $N2, $SIGMA_2, $N3, $SIGMA_3
lumi = n1 / s1 + (n2 / s2 if n2 else 0) + (n3 / s3 if n3 else 0)       # nb^-1
print(n1 + n2 + n3, (n1 + n2 + n3) / lumi, lumi / 1e3)")
    NORMALIZATION="normalization ($g B0): second production $N2 events ($P2 of $F2 files), third $N3 events ($P3 of $F3 files, minus $N3_OUT of s2288), nGen $NGEN, sigma_eff $SIGMA_EFF nb, L_MC $LUMI_PB pb^-1"
    if [ "$DRY_RUN" = 1 ]; then
      echo "# $NORMALIZATION"
      echo "# (computed by make_results.sh; written to $R/normalization_9x130_$g.txt)"
      echo
    else
      echo "== $R $NORMALIZATION" | tee $R/normalization_9x130_$g.txt
    fi
    for e in fix12 fix16 reco16; do
      inpar fillplot macros/kaon/kaon_sensitivity.C $R/sens_msfall3_9x130_${g}_eme_$e "@$LIST" \
          $NGEN $SIGMA_EFF 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\""
      inpar fillplot macros/kaon/kaon_sensitivity.C $R/sens_pdfbins_msfall3_9x130_${g}_eme_$e "@$LIST" \
          $NGEN $SIGMA_EFF 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\"" $PDFBAND_XK $PDFBAND_Q2
    done
    # slide-like x_K bins, all electrons on this sample (reco12: the check that it is reco)
    for e in truth reco fix12 fix16 reco16 reco12; do
      inpar fillplot macros/kaon/kaon_sensitivity.C $R/sens_pdfbinslide_msfall3_9x130_${g}_eme_$e "@$LIST" \
          $NGEN $SIGMA_EFF 1 0.6 0.05 0.95 0.05 0.010 2.5 "\"$e\"" "\"electron\"" $PDFBAND_XK_SLIDE $PDFBAND_Q2
    done
  done
  wait
  # check: reco12 (the rule written out) = reco (EICrecon's ReconstructedElectrons), bin row by bin row
  for g in old new; do
    S=$R/sens_pdfbinslide_msfall3_9x130_$g
    READS="${S}_eme_reco12.txt ${S}_eme_reco.txt" pyrun "$R/check_reco12_vs_reco_9x130_$g.txt" \
        macros/kaon/compare_sens_tables.py $R/check_reco12_vs_reco_9x130_$g.txt ${S}_eme_reco12.txt ${S}_eme_reco.txt
  done
  # x_K u_v^K band per mode, then the electrons side by side
  pdfband $R msfall3_9x130 pdfbins pdfband 0 "fix12 fix16 reco16"
  C=$R/band_compare_msfall3_9x130
  READS="$R15/pdfband_msfall3_9x130_eme_truth.txt $R15/pdfband_msfall3_9x130_eme_reco.txt" \
      pyrun "$C.txt $C.png $C.pdf" macros/kaon/band_compare.py $C "true e=$R15/pdfband_msfall3_9x130_eme_truth.txt" \
      "reco e=$R15/pdfband_msfall3_9x130_eme_reco.txt" "fixed reco e, E/p 0.9-1.2=$R/pdfband_msfall3_9x130_eme_fix12.txt" \
      "fixed reco e, E/p 0.9-1.6=$R/pdfband_msfall3_9x130_eme_fix16.txt" "reco e, E/p 0.9-1.6=$R/pdfband_msfall3_9x130_eme_reco16.txt"
  # the same with the slide-like x_K bins
  pdfband $R msfall3_9x130 pdfbinslide pdfbandslide 0 "truth reco fix12 fix16 reco16"
  C=$R/band_compare_slide_msfall3_9x130
  B=$R/pdfbandslide_msfall3_9x130_eme
  READS="${B}_truth.txt ${B}_reco.txt ${B}_fix12.txt ${B}_fix16.txt ${B}_reco16.txt" \
      pyrun "$C.txt $C.png $C.pdf" macros/kaon/band_compare.py $C "true e=${B}_truth.txt" "reco e=${B}_reco.txt" \
      "fixed reco e, E/p 0.9-1.2=${B}_fix12.txt" "fixed reco e, E/p 0.9-1.6=${B}_fix16.txt" \
      "reco e, E/p 0.9-1.6=${B}_reco16.txt"
  # overlaid bands, slide-like bins (user, 2026-12-24): per electron the bins drawn with minMC 10 and 3 (light: minMC 3
  # behind, dark: minMC 10; colours kBlue-10, kBlue-7); then the five electrons with minMC 3 (widest first: reco
  # kOrange+1, fix12 kAzure+2, reco16 kViolet+1, fix16 kCyan+1, true kGray+2; fix16 kGreen+2 until 2026-12-27, too
  # close to the green dashed DSE-SCI curve)
  S=$R/sens_pdfbinslide_msfall3_9x130
  declare -A ENAME=([truth]="true e^{-}" [reco]="reco e^{-}" [fix12]="fixed reco e^{-} (E/p 0.9-1.2)" \
      [fix16]="fixed reco e^{-} (E/p 0.9-1.6)" [reco16]="reco e^{-} (E/p 0.9-1.6)")
  for e in truth reco fix12 fix16 reco16; do
    F="${S}_old_eme_$e.txt|${S}_new_eme_$e.txt"
    pdfband_multi $R/pdfbandslide_msfall3_9x130_eme_${e}_minmc "${ENAME[$e]}, minMC 10 vs 3" \
        "#geq 3 MC events/bin|3|590|$F;#geq 10 MC events/bin|10|593|$F"
  done
  M="reco e^{-}|3|801|${S}_old_eme_reco.txt|${S}_new_eme_reco.txt"
  M+=";fixed, E/p 0.9-1.2|3|862|${S}_old_eme_fix12.txt|${S}_new_eme_fix12.txt"
  M+=";reco, E/p 0.9-1.6|3|881|${S}_old_eme_reco16.txt|${S}_new_eme_reco16.txt"
  M+=";fixed, E/p 0.9-1.6|3|433|${S}_old_eme_fix16.txt|${S}_new_eme_fix16.txt"
  M+=";true e^{-}|3|922|${S}_old_eme_truth.txt|${S}_new_eme_truth.txt"
  pdfband_multi $R/pdfbandslide_msfall3_9x130_eme_5e "scattered e^{-}: true, reco, fixed reco" "$M"
fi

# ===== 19 Q2 distribution with the ePIC electron acceptance =====
# q2_eacc.C, q2_reco.C (2026-12-31, user: the Q2 distribution from ~0.1 GeV^2 with a geometric cut on the electron that
# follows the ePIC geometry, for the true and the reconstructed electron). Pythia8 9x130 samples of
# scripts/gen/q2_samples.sh: photoproduction (true Q2 0.05-1 GeV^2; real-photon cross section, too high near 1 GeV^2) and
# NC DIS (Q2 > 1 GeV^2, mHatMin = 0, pTHatMinDiverge = 0.5), joined at Q2 = 1, W > 5 GeV. Electron cuts (epic ec774d8
# compact files): A |eta_e| < 3.5 (tracker + ECal), B -3.5 < eta_e < 1.3 (backward + barrel ECal).
#   q2_eacc_9x130: generator level, true electron (1,000,000 DIS + 1,000,000 photoproduction events)
#   q2_reco_9x130: simulated (new B0 geometry epic-26.11.0, EICrecon of the eic_xl nightly 2026-11-27, afterburner, slimmed
#     with the calorimeter collections), Q2 from the reconstructed electron (matched track, EICrecon e, fixed e with
#     E/p 0.9-1.6 as in section 17) against the true one; cross sections from the generator trees of the simulated events
if want 19; then
  R=results/19_q2_electron_acceptance
  if [ "$DRY_RUN" != 1 ]; then
    mkdir -p $R
  fi
  precompile macros/dis/q2_eacc.C macros/dis/q2_reco.C
  G=$EIC_DATA/q2_9x130
  inpar fillplot macros/dis/q2_eacc.C $R/q2_eacc_9x130 "$G/gen/q2_dis_9x130_s501.root,$G/gen/q2_photo_9x130_s60?.root"
  FILES="$EIC_DATA/q2dis_9x130_ab/q2dis_9x130_ab_new_s*.eicreconnightly1127.edm4eic.root"
  FILES+=",$EIC_DATA/q2photo_9x130_ab/q2photo_9x130_ab_new_s*.eicreconnightly1127.edm4eic.root"
  inpar fillplot macros/dis/q2_reco.C $R/q2_reco_9x130 "$FILES" "\"$G/hepmc/q2*.root\"" 1.6 5
  wait
fi

# ===== 11b Scattered-electron finding =====
# Without truth: efficiency and choice vs truth (5000 events, old B0)
if want 11; then
  F5=$(for s in $(seq 403 412); do
    printf "%s," "$DIS_9X130/dis_lambda_9x130_old_s$s.eicreconmain1125.edm4eic.root"
  done)
  fillplot macros/kaon/electron_id.C results/11_kaon_sf/electron_id_9x130_old "$F5"
fi

# ===== 10 B0 geometry =====
# Old vs new: sensitive area per station and straight-line coverage maps, from the B0 tracker xml of both epic
# commits (downloaded from GitHub into $EIC_TOP/b0geo, see notes/SUMMARY.md, Reproducing);
# writes b0_coverage_maps{,_beamline}.png (the second with the beam pipe, electron quadrupole and B0 magnet bore)
if want 10; then
  R=results/10_b0_geometry
  COMMAND="python3 scripts/geometry/b0area.py $EIC_TOP/b0geo $R/b0_coverage_maps.png > $R/b0_coverage_maps.txt"
  if [ "$DRY_RUN" = 1 ]; then
    show "$COMMAND" $R/b0_coverage_maps.txt $R/b0_coverage_maps.png $R/b0_coverage_maps_beamline.png
  else
    mkdir -p $R
    echo "== $R/b0_coverage_maps"
    python3 scripts/geometry/b0area.py "$EIC_TOP/b0geo" $R/b0_coverage_maps.png > $R/b0_coverage_maps.txt
  fi
fi
