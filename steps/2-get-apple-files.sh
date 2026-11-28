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
KC=$(find ipsw -name 'kernelcache.release.iPhone10,1_4' | head -1)
python3 "$T/kext_sect.py" "$KC" fffffff0053f0840 __DATA __firmware apple/t8015-smartio.bin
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
ls -l apple brcm D20.mtprops D21.mtprops
echo "apple files done"
