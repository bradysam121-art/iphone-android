if command -v brew >/dev/null 2>&1; then
  PM=brew
  B=$(brew --prefix)
  PATH=$B/opt/rustup/bin:$PATH
  LLVM=$B/opt/llvm@22/bin/
  LLD=$B/opt/lld@22/bin/
elif [ -x /opt/local/bin/port ]; then
  PM=port
  PATH=/opt/local/bin:/opt/local/sbin:$HOME/.cargo/bin:$PATH
  LLVM=
  for d in $(ls -d /opt/local/libexec/llvm-* 2>/dev/null | sort -t- -k2 -n); do
    [ -x "$d/bin/clang" ] && [ -x "$d/bin/ld.lld" ] && LLVM=$d/bin/
  done
  LLD=$LLVM
elif [ "$(uname -s)" = Linux ]; then
  PM=linux
  LLVM=
  LLD=
else
  PM=none
fi
[ "$PM" = linux ] && PATH=$HOME/.cargo/bin:$PATH
PATH=$(pwd)/bin:$PATH
export PATH PM LLVM LLD
