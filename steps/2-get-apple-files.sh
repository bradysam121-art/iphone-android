#!/bin/sh
set -e
cd "$(dirname "$0")/.."
. tools/env.sh
T=$(pwd)/tools
U=https://updates.cdn-apple.com/2025FallFCS/fullrestores/122-77002/0281BFC6-38ED-485A-A8BE-8871861174B1/iPhone_4.7_P3_16.7.16_20H392_Restore.ipsw
UP=https://updates.cdn-apple.com/2025FallFCS/fullrestores/122-76738/B6C604B4-548E-401F-BBFF-916E3FFDF235/iPhone_5.5_P3_16.7.16_20H392_Restore.ipsw
UX=https://updates.cdn-apple.com/2025FallFCS/fullrestores/122-77006/1158E502-D76D-4226-AA06-ED5E30CD1111/iPhone10,3,iPhone10,6_16.7.16_20H392_Restore.ipsw
mkdir -p apple/ipsw apple/ipsw-plus apple/ipsw-x apple/brcm apple/apple
cd apple/ipsw
ipsw extract --remote --kernel -o . $U
ipsw extract --remote --files --ranged --pattern C-4357 -o . $U
ipsw extract --remote --files --ranged --pattern 'firmware/multitouch|/multitouch/' -o . $U
cd ../ipsw-plus
ipsw extract --remote --files --ranged --pattern 'C-4357|/multitouch/' -o . $UP
cd ../ipsw-x
ipsw extract --remote --files --ranged --pattern 'C-4357' -o . $UX
ipsw extract --remote --pattern 'D221_Multitouch.im4p' -o . $UX
cd ..
(cd ipsw && ipsw extract --remote --pattern adc-nike -o . $U)
(cd ipsw-plus && ipsw extract --remote --pattern adc-nike -o . $UP)
ipsw img4 im4p extract -o isp-t8015-d20.bin "$(find ipsw -name adc-nike-d20.im4p | head -1)"
ipsw img4 im4p extract -o isp-t8015-d21.bin "$(find ipsw-plus -name adc-nike-d21.im4p | head -1)"
KC=$(find ipsw -name 'kernelcache.release.iPhone10,1_4' | head -1)
python3 "$T/kext_sect.py" "$KC" fffffff0053f0840 __DATA __firmware apple/t8015-smartio.bin
python3 "$T/kext_sect.py" "$KC" fffffff005032040 __TEXT __const gfx.raw
tail -c +10 gfx.raw > apple/gfx-t8015.bin
rm gfx.raw
python3 "$T/mkz2fw.py" "$(find ipsw -name D20.mtprops | head -1)" 'C1F5D,3' apple/dfrmtfw-d20-c1f5d-3.bin
cp "$(find ipsw -name D20.mtprops | head -1)" D20.mtprops
cp "$(find ipsw-plus -name D21.mtprops | head -1)" D21.mtprops
MX=$(find ipsw-x -name D221_Multitouch.im4p | head -1)
ipsw img4 im4p extract -o D221_Multitouch.bin "$MX"
python3 "$T/mkhidspi.py" D221_Multitouch.bin apple 'C1R1FC0,1' 'C1R1FC0,2' 'C1R1FC0,2-W3'
W=$(dirname "$(find ipsw -name apollok.trx | head -1)")
WP=$(dirname "$(find ipsw-plus -name pegasusk.trx | head -1)")
WX=$(dirname "$(find ipsw-x -name herculesk.trx | head -1)")
for b in apollok apolloe pegasusk pegasuse herculesk herculese; do
  case $b in apollo*) D=$W ;; pegasus*) D=$WP ;; *) D=$WX ;; esac
  cp "$D/$b.trx" "brcm/brcmfmac4357-pcie.apple,$b.bin"
  cp "$D/$b.clmb" "brcm/brcmfmac4357-pcie.apple,$b.clm_blob"
  cp "$D/$b.txcb" "brcm/brcmfmac4357-pcie.apple,$b.txcap_blob"
  cp "$D/P-${b}_M-GINS_V-u__m-6.1.txt" "brcm/brcmfmac4357-pcie.apple,$b.txt"
done
UM=https://updates.cdn-apple.com/2025FallFCS/fullrestores/122-77369/9704B32E-FACF-4595-93E4-E35EDD25E793/iPad_64bit_TouchID_15.8.8_19H422_Restore.ipsw
mkdir -p ipsw-mini4 brcm4k
(cd ipsw-mini4 && ipsw extract --remote --files --ranged --pattern 'C-4350__s-C[245]/(P-)?zinfandel|multitouch/J96' -o . $UM)
python3 "$T/mkz2fw.py" "$(find ipsw-mini4 -name J96.mtprops | head -1)" 'C1F14,4' apple/j96-fwstart.z2fw
WM=$(dirname "$(dirname "$(find ipsw-mini4 -path '*C-4350__s-C4*' -name zinfandela.trx | head -1)")")
N=brcm4k/brcmfmac4350c2-pcie.apple
for s in C2 C4 C5 ''; do
  D=$WM/C-4350__s-${s:-C4}
  for b in zinfandela zinfandelb; do
    t=$b${s:+-$s}
    cp "$D/$b.trx" "$N,$t.bin"
    cp "$D/$b.clmb" "$N,$t.clm_blob"
    cp "$D/$b.txcb" "$N,$t.txcap_blob"
    for f in "$D"/P-${b}_M-*.txt; do
      n=$(basename "$f" .txt); m=${n#*_M-}; m=${m%%_V-*}; v=${n#*_V-}; v=${v%%__m-*}; r=${n#*__m-}
      cp "$f" "$N,$t-$m-$v-$r.txt"
      cp "$f" "$N,$t-$m-$v.txt"
      cp "$f" "$N,$t-$m.txt"
    done
  done
done
(cd brcm4k && ls) | sed 's|^|brcm/|' > fw-4k.txt
echo apple/j96-fwstart.z2fw >> fw-4k.txt
ls -l apple brcm D20.mtprops D21.mtprops
echo "apple files done"
