#!/bin/sh
# Собирает front1914.cia из front1914.elf (запускается на GitHub после make).
set -e
apt-get update -qq && apt-get install -y -qq build-essential git >/dev/null
git clone -q --depth 1 --recursive https://github.com/diasurgical/bannertool /tmp/bt
make -C /tmp/bt >/dev/null
git clone -q --depth 1 -b makerom-v0.18.4 https://github.com/3DSGuy/Project_CTR /tmp/ctr
make -C /tmp/ctr/makerom deps >/dev/null
make -C /tmp/ctr/makerom >/dev/null
BT=/tmp/bt/output/linux-x86_64/bannertool
$BT makebanner -i cia/banner.png -a cia/silence.wav -o /tmp/banner.bnr
$BT makesmdh -s "Front 1914" -l "Front 1914" -p "homebrew" -i cia/icon.png -o /tmp/icon.icn
/tmp/ctr/makerom/bin/makerom -f cia -o front1914.cia -elf front1914.elf -rsf cia/app.rsf \
    -icon /tmp/icon.icn -banner /tmp/banner.bnr -target t -DAPP_ENCRYPTED=false
