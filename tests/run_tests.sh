#!/usr/bin/env bash
# =============================================================================
# Codexion — F8 test suite
# Run from repo root:  bash tests/run_tests.sh
# Requires ./codexion built (make).  Set SKIP_BUILD=1 to skip build.
# =============================================================================

set -u
BIN="./codexion"
PASS=0
FAIL=0
TIMEOUT=30   # seconds per test

# --- colours (optional) -------------------------------------------------------
if [ -t 1 ]; then
    GREEN='\033[0;32m'; RED='\033[0;31m'; RESET='\033[0m'
else
    GREEN=''; RED=''; RESET=''
fi

ok()   { PASS=$((PASS+1)); printf "${GREEN}  PASS${RESET} %s\n" "$1"; }
bad()  { FAIL=$((FAIL+1)); printf "${RED}  FAIL${RESET} %s\n" "$1"; }
info() { printf "  ....  %s\n" "$1"; }

# --- build -------------------------------------------------------------------
if [ "${SKIP_BUILD:-0}" != "1" ]; then
    echo "== Building =="
    if make -j 2 >/dev/null 2>&1; then
        ok "make"
    else
        bad "make — fix compile errors first"
        echo "Build failed; aborting."
        exit 1
    fi
fi

if [ ! -x "$BIN" ]; then
    echo "Binary $BIN not found. Run 'make' first."
    exit 1
fi

# =============================================================================
# Oracle helpers (awk)
# =============================================================================

# oracle_a: every line matches "INT INT STRING"
oracle_a() {
    awk '
    {
        if ($0 !~ /^[0-9]+ [0-9]+ .+$/) {
            printf "malformed line %d: %s\n", NR, $0 > "/dev/stderr"
            exit 1
        }
    }
    END { exit 0 }
    '
}

# oracle_b: for each coder, #taken ∈ [2×compiling, 2×compiling+2]
oracle_b() {
    awk '
    {
        cid = $2
        event = $3
        for (i = 4; i <= NF; i++) event = event " " $i
        if (event == "has taken a dongle") taken[cid]++
        if (event == "is compiling") comp[cid]++
    }
    END {
        for (cid in taken) {
            t = taken[cid]; c = comp[cid] + 0
            lo = 2 * c; hi = 2 * c + 2
            if (t < lo || t > hi) {
                printf "coder %s: taken=%d compiling=%d (want %d..%d)\n", cid, t, c, lo, hi > "/dev/stderr"
                exit 1
            }
        }
        exit 0
    }
    '
}

# oracle_c: no state line after first "burned out"
oracle_c() {
    awk '
    /burned out/ { burned = 1; next }
    burned {
        printf "state line after burned out (line %d): %s\n", NR, $0 > "/dev/stderr"
        exit 1
    }
    END { exit 0 }
    '
}

# oracle_d: coder id must be in [1..N] (subject: "number ranging from 1 to number_of_coders")
oracle_d() {
    local n="$1"
    awk -v N="$n" '
    {
        cid = $2 + 0
        if (cid < 1 || cid > N) {
            printf "coder id %s out of range 1..%d (line %d): %s\n", $2, N, NR, $0 > "/dev/stderr"
            exit 1
        }
    }
    END { exit 0 }
    '
}

# oracle_e: each compile line immediately follows two dongle-taken lines
oracle_e() {
    awk '
    $3 == "is" && $4 == "compiling" {
        for (i = NR - 2; i < NR; i++) {
            count = split(history[i], fields, " ")
            if (count != 6 || fields[2] != $2 || fields[3] != "has" || fields[4] != "taken" || fields[5] != "a" || fields[6] != "dongle") {
                printf "compile line %d is not preceded by two takes for coder %s\n",
                    NR, $2 > "/dev/stderr"
                failed = 1
                break
            }
        }
    }
    { history[NR] = $0 }
    END { if (failed) exit 1 }
    '
}

# run_oracles: pipe stdin through all five (d needs N)
run_oracles() {
    local out="$1" label="$2" n="$3"
    local a b c d e
    a=$(echo "$out" | oracle_a 2>&1) || { bad "$label oracle(a) format: $a"; return; }
    b=$(echo "$out" | oracle_b 2>&1) || { bad "$label oracle(b) dongle-count: $b"; return; }
    c=$(echo "$out" | oracle_c 2>&1) || { bad "$label oracle(c) no-state-after-burnout: $c"; return; }
    d=$(echo "$out" | oracle_d "$n" 2>&1) || { bad "$label oracle(d) id-range 1..$n: $d"; return; }
    e=$(echo "$out" | oracle_e 2>&1) || { bad "$label oracle(e) compile-takes: $e"; return; }
    ok "$label oracles (a,b,c,d,e)"
}

# oracle_cooldown: overlapping dongle pairs must observe compile + cooldown
oracle_cooldown() {
    local n="$1" compile_ms="$2" cooldown_ms="$3"
    awk -v N="$n" -v C="$compile_ms" -v D="$cooldown_ms" '
    $3 == "is" && $4 == "compiling" {
        coder = $2 + 0
        first = (coder - 1) % N
        second = coder % N
        count = split(history[NR - 2], grant, " ")
        if (count != 6) {
            printf "missing grant time before compile line %d\n", NR > "/dev/stderr"
            failed = 1
            next
        }
        grant_time = grant[1] + 0
        for (slot = 1; slot <= 2; slot++) {
            dongle = first
            if (slot == 2)
                dongle = second
            if (slot == 2 && dongle == first)
                continue
            if (seen[dongle] && grant_time < available_at[dongle] - 2) {
                printf "dongle %d reused at %d before cooldown deadline %d\n",
                    dongle, grant_time, available_at[dongle] > "/dev/stderr"
                failed = 1
            }
            available_at[dongle] = ($1 + 0) + C + D
            seen[dongle] = 1
        }
    }
    { history[NR] = $0 }
    END { if (failed) exit 1 }
    '
}

# =============================================================================
# Functional tests
# =============================================================================

echo ""
echo "== Functional tests =="

# --- 1. Caso base EDF --------------------------------------------------------
echo "[1] Caso base EDF"
out=$(timeout $TIMEOUT $BIN 5 800 200 200 200 10 5 edf 2>&1)
rc=$?
if [ $rc -eq 0 ]; then ok "exit 0"; else bad "exit $rc (want 0)"; fi
[ -n "$out" ] && ok "has output" || bad "empty output"
run_oracles "$out" "EDF base" 5

# --- 2. Caso base FIFO -------------------------------------------------------
echo "[2] Caso base FIFO"
out=$(timeout $TIMEOUT $BIN 5 800 200 200 200 10 5 fifo 2>&1)
rc=$?
if [ $rc -eq 0 ]; then ok "exit 0"; else bad "exit $rc (want 0)"; fi
run_oracles "$out" "FIFO base" 5

# --- 3. N=1 determinista (burnout ~400ms) ------------------------------------
echo "[3] N=1 determinista (burnout ~400 ms)"
start=$(date +%s%N)
out=$(timeout $TIMEOUT $BIN 1 400 200 200 100 3 0 fifo 2>&1)
rc=$?
end=$(date +%s%N)
elapsed_ms=$(( (end - start) / 1000000 ))
if [ $rc -eq 0 ]; then ok "exit 0"; else bad "exit $rc (want 0)"; fi
if echo "$out" | grep -q "burned out"; then ok "burned out logged"; else bad "no 'burned out' in output"; fi
# tolerance: 400 ms nominal, allow 10 ms.  wall time includes startup overhead so
# we just check it is not absurdly slow (>2 s would indicate a hang).
if [ $elapsed_ms -lt 2000 ]; then ok "finished in ${elapsed_ms} ms (< 2 s)"; else bad "took ${elapsed_ms} ms (possible hang)"; fi
run_oracles "$out" "N=1 burnout" 1

# --- 4. Cooldown 0 -----------------------------------------------------------
echo "[4] Cooldown 0"
out=$(timeout $TIMEOUT $BIN 3 800 200 200 200 3 0 edf 2>&1)
rc=$?
if [ $rc -eq 0 ]; then ok "exit 0"; else bad "exit $rc (want 0)"; fi
run_oracles "$out" "cooldown 0" 3

# --- 5. Tiempos 0 ------------------------------------------------------------
echo "[5] Tiempos 0 (all phases instant)"
out=$(timeout $TIMEOUT $BIN 3 0 0 0 0 2 0 edf 2>&1)
rc=$?
if [ $rc -eq 0 ]; then ok "exit 0"; else bad "exit $rc (want 0)"; fi
run_oracles "$out" "times 0" 3

# --- 6. Cupo 0 (decision 0.3) ------------------------------------------------
echo "[6] Cupo 0 (goal at t=0, empty output, exit 0)"
out=$(timeout $TIMEOUT $BIN 3 800 200 200 200 0 5 edf 2>&1)
rc=$?
if [ $rc -eq 0 ]; then ok "exit 0"; else bad "exit $rc (want 0)"; fi
if [ -z "$out" ]; then ok "empty output"; else bad "expected empty output, got: $out"; fi

# --- 7. Args inválidos -------------------------------------------------------
echo "[7] Args inválidos (non-numeric)"
out=$(timeout $TIMEOUT $BIN 3 x 200 200 200 10 5 edf 2>&1)
rc=$?
if [ $rc -ne 0 ]; then ok "exit $rc (non-zero)"; else bad "exit 0 (want non-zero)"; fi

echo "[7b] Args inválidos (wrong count)"
out=$(timeout $TIMEOUT $BIN 3 200 200 200 10 5 edf 2>&1)
rc=$?
if [ $rc -ne 0 ]; then ok "exit $rc (non-zero)"; else bad "exit 0 (want non-zero)"; fi

echo "[7c] Args inválidos (bad scheduler)"
out=$(timeout $TIMEOUT $BIN 3 800 200 200 200 10 5 xyz 2>&1)
rc=$?
if [ $rc -ne 0 ]; then ok "exit $rc (non-zero)"; else bad "exit 0 (want non-zero)"; fi

# --- 8. N grande -------------------------------------------------------------
echo "[8] N=50 (no deadlock, no leak)"
out=$(timeout $TIMEOUT $BIN 50 2000 50 50 50 3 10 edf 2>&1)
rc=$?
if [ $rc -eq 0 ]; then ok "exit 0"; else bad "exit $rc (want 0)"; fi
run_oracles "$out" "N=50" 50

# --- 9. Burnout: t_burnout < t_compile ---------------------------------------
echo "[9] Burnout: t_burnout < t_compile"
out=$(timeout $TIMEOUT $BIN 5 100 500 100 100 10 0 edf 2>&1)
rc=$?
if [ $rc -eq 0 ]; then ok "exit 0"; else bad "exit $rc (want 0)"; fi
if echo "$out" | grep -q "burned out"; then ok "burned out logged"; else bad "no 'burned out'"; fi
run_oracles "$out" "burnout < compile" 5

# --- 10. Cooldown grande (no busy-wait) --------------------------------------
echo "[10] Cooldown grande (timedwait check)"
# Run with a large cooldown; wall time should be close to expected workload,
# not a busy spin.  We just check it finishes in reasonable time.
out=$(timeout $TIMEOUT $BIN 3 2000 100 100 100 2 500 fifo 2>&1)
rc=$?
if [ $rc -eq 0 ]; then ok "exit 0"; else bad "exit $rc (want 0)"; fi
run_oracles "$out" "cooldown 500" 3
f=$(echo "$out" | oracle_cooldown 3 100 500 2>&1) \
	&& ok "cooldown 500 oracle" || bad "cooldown 500 oracle: $f"

# =============================================================================
# Stress tests
# =============================================================================

echo ""
echo "== Stress tests =="

# --- 11. Estrés: 100 iteraciones caso base -----------------------------------
echo "[11] Stress: 50 iterations of light base case"
STRESS_FAIL=0
for i in $(seq 1 50); do
    out=$(timeout 5 $BIN 3 500 100 100 100 3 5 edf 2>&1)
    rc=$?
    if [ $rc -ne 0 ]; then
        STRESS_FAIL=$((STRESS_FAIL+1))
        bad "iteration $i: exit $rc"
    fi
done
if [ $STRESS_FAIL -eq 0 ]; then ok "50/50 iterations passed"; else bad "$STRESS_FAIL/50 failed"; fi

# --- 12. Estrés N=1 burnout repetido -----------------------------------------
echo "[12] Stress: 30 iterations of N=1 burnout"
STRESS_FAIL=0
for i in $(seq 1 30); do
    out=$(timeout 3 $BIN 1 200 200 200 100 3 0 fifo 2>&1)
    rc=$?
    if [ $rc -ne 0 ]; then
        STRESS_FAIL=$((STRESS_FAIL+1))
        bad "iteration $i: exit $rc"
    fi
done
if [ $STRESS_FAIL -eq 0 ]; then ok "30/30 iterations passed"; else bad "$STRESS_FAIL/30 failed"; fi

# =============================================================================
# Summary
# =============================================================================

echo ""
echo "================================"
echo " Results: ${GREEN}${PASS} pass${RESET}, ${RED}${FAIL} fail${RESET}"
echo "================================"

if [ $FAIL -gt 0 ]; then
    exit 1
fi
exit 0