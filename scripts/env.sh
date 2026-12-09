# env.sh
#
# Locations used by the scripts. Source it; any variable set before is kept (override it that way).
#
# Variables (exported)
#   EIC_TOP         folder with the software builds and the eic-shell launcher:
#                     $EIC_TOP/eic-shell, $EIC_TOP/epic/install (local epic build),
#                     $EIC_TOP/EICrecon/install (local EICrecon build)
#   EIC_WORK        where jobs write while running. EOS is NOT visible inside eic-shell, so jobs write to the local
#                   disk of the lxplus node (stay on the same node until the files are copied!) and are copied to
#                   EIC_DATA afterwards.
#   EIC_DATA        final storage of the ROOT files (EOS).
#   EIC_REPO        this repository (default: the folder above this file).
#   SIF             container image for eic-shell (see the history below). Unset SIF to use the current nightly.
#   EIC_ROOT_SETUP  ROOT outside eic-shell (LCG view; for the analysis macros).
#
# Container image history (SIF)
#   The CVMFS "nightly" changes every day and broke the local builds (2026-11-25: EICrecon_pr3116 could not load
#   libalgocore.so.1.0), so it was pinned to the nightly of 2026-11-24 (eic_xl:nightly at that date; EICrecon main
#   ff59ecf inside). Builds made in it: EICrecon_main_1125, epic_43f427e_n1124, epic_ec774d8_n1124.
#   Previous: /cvmfs/singularity.opensciencegrid.org/.images/c1/0bb172faa0530ae962270aaf50ccd2e8baa7e97b832e5785460a70dcd03e00 (11-24)
#   2026-11-30: the 2026-11-24 image was deleted from CVMFS. Now the nightly of 2026-11-27 (EICrecon aa1da54 with
#   #3116, epic-26.11.0 = new B0; old B0 build epic_43f427e_n1127).
#   Since 2026-11-30 (afternoon): the permanent snapshot (squashfs, 4.7 GB, mksquashfs of the CVMFS image, var/tmp
#   excluded) — CVMFS deletes nightlies after ~a week. Same content as the 11-27 nightly on CVMFS:
#     /cvmfs/singularity.opensciencegrid.org/.images/9f/28b30659de303f27ed3d968e68bda7fd2c571bd91bb9d1155d775a14a95dd1

# ===== Folders =====
export EIC_TOP=${EIC_TOP:-$HOME/private/eic}
export EIC_WORK=${EIC_WORK:-/tmp/$USER/eic_work}
export EIC_DATA=${EIC_DATA:-/eos/user/${USER:0:1}/$USER/eic}
export EIC_REPO=${EIC_REPO:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}

# ===== Software =====
export SIF=${SIF:-$EIC_DATA/containers/eic_xl_nightly_2026-11-27.sqfs}
export EIC_ROOT_SETUP=${EIC_ROOT_SETUP:-/cvmfs/sft.cern.ch/lcg/views/LCG_107/x86_64-el9-gcc13-opt/setup.sh}
