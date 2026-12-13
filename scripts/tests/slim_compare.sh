#!/bin/bash
# analysis-level comparison of the slimming test: standard (A) vs slimmed (B), same 500 events
cd ~/private/eic/eic-B0-detector && source scripts/env.sh && source $EIC_ROOT_SETUP >/dev/null 2>&1
T=/tmp/gninio/slimcmp; rm -rf $T; mkdir -p $T
git ls-files macros | tar -cf - -T - | tar -x -C $T
cp macros/kaon/kaon_sensitivity.C $T/macros/kaon/   # working-tree version (new bins, signal definition, efficiency line)
cd $T
D=/tmp/gninio/slimlinks; mkdir -p $D; for v in A B; do ln -sfn $EIC_DATA/slimtest/slim_$v.edm4eic.root $D/msf_9x130_slim${v}_new_s700.edm4eic.root; done
filt() { grep -vE "no dictionary|^Processing|ACLiC|^Info in|TNetXNGFile|SetEntryBase|SetLocalEntry|^$" | sed "s|$D/msf_9x130_slim[AB]_new_s700.edm4eic.root|FILE|g; s|out_[AB]/|out/|g"; }
for v in A B; do
  F=$D/msf_9x130_slim${v}_new_s700.edm4eic.root
  mkdir -p out_$v
  for e in truth reco; do
    root -l -b -q "macros/kaon/kaon_sensitivity.C+(\"$F\",\"out_$v/sens_$e\",500,0.808447,1,0.6,0.05,0.95,0.05,0.010,2.5,\"$e\",\"electron\")" 2>&1 | filt > out_$v/sens_$e.txt
    root -l -b -q "macros/kaon/kaon_kinematics.C+(\"$F\",\"out_$v/kin_$e\",0.6,2.5,0.010,0.05,0.01,\"$e\")" 2>&1 | filt > out_$v/kin_$e.txt
  done
  root -l -b -q "macros/dis/lambda_dis.C+(\"$F\",\"out_$v/dis\",3,2.5,0.6)" 2>&1 | filt > out_$v/dis.txt
  root -l -b -q "macros/kaon/electron_id.C+(\"$F\",\"out_$v/eid\")" 2>&1 | filt > out_$v/eid.txt
done
root -l -b -q "macros/kaon/compare_acc.C+(\"$D/msf_9x130_slimA_new_s700.edm4eic.root\",\"standard\",\"$D/msf_9x130_slimB_new_s700.edm4eic.root\",\"slimmed\",\"$T/acc_AB\",\"slimming test\")" 2>&1 | grep "p pi- decays"
for f in out_A/*.txt; do b=$(basename $f); if diff -q $f out_B/$b > /dev/null; then echo "$b: IDENTICAL ($(wc -l < $f) lines)"; else echo "$b: DIFFERS"; diff $f out_B/$b | head -12; fi; done
grep -iE " error|crash|segmentation" out_*/*.txt | head -5
sed -n "/^signal cutflow/,/background in the bins/p" out_A/sens_truth.txt
