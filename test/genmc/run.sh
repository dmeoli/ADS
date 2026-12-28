#!/bin/bash
###############################################################################
#                                  run.sh                                     #
#                                                                             #
# Runs the harnesses of this directory under the model checker GenMC, in the  #
# models RC11 and IMM: each one must verify as written, and each of its       #
# variants that drops a fence, weakens an order or brings back an old wait    #
# must fail, so that the harness is shown to see what it checks. The binary   #
# is GENMC (default genmc on the PATH); the exit status is that of the first  #
# harness whose outcome is not the expected one, 0 if none.                   #
#                                                                             #
#   test/genmc/run.sh       [GENMC=<path of genmc>]                           #
###############################################################################

cd "$(dirname "$0")" || exit 1
GENMC=${GENMC:-genmc}
status=0

# check <expected: pass or fail> <model> <options of genmc> -- <flags> <file>
# (fail: GenMC reports a violation, of safety or of liveness, not an error
# of the compilation or of the tool)
check() {
 local want=$1 model=$2 out
 shift 2
 if out=$("$GENMC" "--$model" --disable-estimation "$@" 2>&1); then
  got=pass
 elif grep -q 'violation' <<< "$out"; then
  got=fail
 else
  got=error
 fi
 printf '%-4s %-5s %s\n' "$got" "$model" "$*"
 if [ "$got" != "$want" ]; then
  echo "    expected: $want"
  status=1
 fi
}

for model in rc11 imm; do
 check pass "$model" -- hazard.c
 check fail "$model" -- -DNO_FENCE hazard.c
 check pass "$model" -- -DNO_FENCE -DUNLINK=memory_order_seq_cst hazard.c
 check pass "$model" -- epoch.c
 check fail "$model" -- -DNO_FENCE epoch.c
 check pass "$model" --check-liveness -- eventcount.c
 check pass "$model" --check-liveness -- -DRMW_FORM eventcount.c
 check fail "$model" --check-liveness -- -DNO_FENCE eventcount.c
 check fail "$model" --check-liveness -- -DLAGGING_WAIT eventcount.c
 check pass "$model" -- deque.c
 check pass "$model" -- inbox.c
 check pass "$model" -- board.c
 check fail "$model" -- -DRELAXED board.c
 check fail "$model" -- -DRELAXED_FIRST board.c
 check fail "$model" -- -DNO_WORD board.c
 check pass "$model" -- ranges.c
 check fail "$model" -- -DEARLY_STORE ranges.c
 check pass "$model" -- requests.c
 check fail "$model" -- -DRELAXED_REPLY requests.c
done
exit $status
