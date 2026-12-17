#!/usr/bin/env python3
"""
Formal Z3 SMT Verification for ZND-12 (Q16.16 Saturating Fixed-Point Arithmetic)
Author: R. Morbeck (Merun Labs, Brasilia, DF, Brazil) | ORCID: 0009-0009-8291-4263
License: MIT

Decouples exact mathematical verification into fast, complete, zero-assumption Z3 proofs:
  [0] Counterexample (SAT, QF_BV 32-bit): Naive 32-bit Q16 multiply silently flips sign.
  [1] Theorem 1 (UNSAT, Int + QF_BV 64-bit): 64-bit intermediate (a*b + 2^15) NEVER overflows
      int64 over all 2^64 pairs, AND arithmetic right-shift (>> 16) equals exact mathematical
      floor(x / 65536) for EVERY 64-bit signed integer x (2^64 states).
  [2] Theorem 2 (UNSAT, Int): q16_mac_sat intermediate (rounded + c) NEVER overflows int64
      over all 2^96 (a, b, c) triples.
  [3] Theorem 3 (UNSAT, Int): q16_lerp_exact(a, b, t) NEVER overflows int64 and is ALWAYS
      bounded within [min(a, b), max(a, b)] with exact endpoints t=0 -> a, t=65536 -> b
      across ALL 2^64 x 65537 inputs.
  [4] Theorem 4 (UNSAT, QF_BV 64-bit): 3-tap normalized FIR [0.25, 0.50, 0.25] NEVER
      overflows int32 across ALL 2^96 (x0, x1, x2) triples.
"""
import time
from z3 import BitVec, BitVecVal, Int, IntVal, SignExt, If, Solver, Or, And, sat, unsat

INT32_MIN = -(1 << 31)
INT32_MAX = (1 << 31) - 1
INT64_MIN = -(1 << 63)
INT64_MAX = (1 << 63) - 1

def main():
    print("Z3 Formal Verification Suite — ZND-12 (Q16.16 Fixed-Point)")

    # [0] Counterexample (SAT): Naive 32-bit multiply silently flips sign
    t0 = time.perf_counter()
    a32, b32 = BitVec("a32", 32), BitVec("b32", 32)
    s0 = Solver()
    naive32 = (a32 * b32) >> 16
    s0.add(a32 >= BitVecVal(65536, 32), b32 >= BitVecVal(65536, 32), naive32 < BitVecVal(0, 32))
    res0 = s0.check()
    dt0 = (time.perf_counter() - t0) * 1000
    assert res0 == sat
    m0 = s0.model()
    print(f"[0] Naive 32-bit Q16 sign-flip counterexample: {res0} ({dt0:.1f} ms) -> a={m0[a32].as_signed_long()}, b={m0[b32].as_signed_long()}")

    # [1a] Theorem 1a (UNSAT, Int): (a*b + 2^15) never overflows int64 over all int32 x int32
    t0 = time.perf_counter()
    ai, bi, ci = Int("a"), Int("b"), Int("c")
    s1a = Solver()
    s1a.add(ai >= INT32_MIN, ai <= INT32_MAX, bi >= INT32_MIN, bi <= INT32_MAX)
    prod_r = ai * bi + IntVal(1 << 15)
    s1a.add(Or(prod_r > INT64_MAX, prod_r < INT64_MIN))
    res1a = s1a.check()
    dt1a = (time.perf_counter() - t0) * 1000
    assert res1a == unsat
    print(f"[1a] Theorem 1a (q16_mul_sat int64 no-overflow over 2^64): {res1a} ({dt1a:.1f} ms)")

    # [1b] Theorem 1b (UNSAT, QF_BV 64-bit): arithmetic x >> 16 == exact floor(x / 65536) for ALL 2^64 int64
    t0 = time.perf_counter()
    x64 = BitVec("x64", 64)
    s1b = Solver()
    q64 = x64 >> 16  # Z3 '>>' on BitVec is arithmetic shift right
    # Exact floor property: q*65536 <= x < (q+1)*65536 (checked in 80-bit exact BV to prevent q*65536 wrap)
    q80 = SignExt(16, q64)
    x80 = SignExt(16, x64)
    lo80 = q80 * BitVecVal(65536, 80)
    hi80 = (q80 + BitVecVal(1, 80)) * BitVecVal(65536, 80)
    s1b.add(Or(x80 < lo80, x80 >= hi80))
    res1b = s1b.check()
    dt1b = (time.perf_counter() - t0) * 1000
    assert res1b == unsat
    print(f"[1b] Theorem 1b (arithmetic >>16 == exact floor(/65536) over all 2^64 int64): {res1b} ({dt1b:.1f} ms)")

    # [2] Theorem 2 (UNSAT, Int): q16_mac_sat intermediate (floor((a*b+2^15)/2^16) + c) never overflows int64
    t0 = time.perf_counter()
    s2 = Solver()
    s2.add(ai >= INT32_MIN, ai <= INT32_MAX, bi >= INT32_MIN, bi <= INT32_MAX, ci >= INT32_MIN, ci <= INT32_MAX)
    q_mac = Int("q_mac")
    s2.add(q_mac * 65536 <= ai * bi + 32768, ai * bi + 32768 < (q_mac + 1) * 65536)
    mac_sum = q_mac + ci
    s2.add(Or(mac_sum > INT64_MAX, mac_sum < INT64_MIN))
    res2 = s2.check()
    dt2 = (time.perf_counter() - t0) * 1000
    assert res2 == unsat
    print(f"[2] Theorem 2 (q16_mac_sat int64 no-overflow over 2^96): {res2} ({dt2:.1f} ms)")

    # [3] Theorem 3 (UNSAT, Int): q16_lerp_exact bounded in [min(a,b), max(a,b)] + exact endpoints + no int64 overflow
    t0 = time.perf_counter()
    ti = Int("t")
    q_step = Int("q_step")
    s3 = Solver()
    s3.add(ai >= INT32_MIN, ai <= INT32_MAX, bi >= INT32_MIN, bi <= INT32_MAX)
    s3.add(ti >= 0, ti <= 65536)
    num = (bi - ai) * ti + 32768
    s3.add(q_step * 65536 <= num, num < (q_step + 1) * 65536)
    lerp_val = ai + q_step
    mn = If(ai <= bi, ai, bi)
    mx = If(ai >= bi, ai, bi)
    s3.add(Or(
        num > INT64_MAX, num < INT64_MIN,
        lerp_val < mn, lerp_val > mx,
        And(ti == 0, lerp_val != ai),
        And(ti == 65536, lerp_val != bi),
    ))
    res3 = s3.check()
    dt3 = (time.perf_counter() - t0) * 1000
    assert res3 == unsat
    print(f"[3a] Theorem 3a (q16_lerp_exact bounds, endpoints & no-overflow over 2^64 x 65537): {res3} ({dt3:.1f} ms)")

    # [3b] Theorem 3b (UNSAT, Int): Strict monotonicity in t (t1 <= t2 => lerp(t1) <= lerp(t2) for a <= b; reversed for a >= b)
    t0 = time.perf_counter()
    t1, t2 = Int("t1"), Int("t2")
    q1, q2 = Int("q1"), Int("q2")
    s3b = Solver()
    s3b.add(ai >= INT32_MIN, ai <= INT32_MAX, bi >= INT32_MIN, bi <= INT32_MAX)
    s3b.add(t1 >= 0, t1 <= t2, t2 <= 65536)
    n1 = (bi - ai) * t1 + 32768
    n2 = (bi - ai) * t2 + 32768
    s3b.add(q1 * 65536 <= n1, n1 < (q1 + 1) * 65536)
    s3b.add(q2 * 65536 <= n2, n2 < (q2 + 1) * 65536)
    v1, v2 = ai + q1, ai + q2
    s3b.add(Or(
        And(ai <= bi, v1 > v2),
        And(ai >= bi, v1 < v2),
    ))
    res3b = s3b.check()
    dt3b = (time.perf_counter() - t0) * 1000
    assert res3b == unsat
    print(f"[3b] Theorem 3b (q16_lerp_exact monotonicity for all t1<=t2 over 2^64 x 65537^2): {res3b} ({dt3b:.1f} ms)")

    # [4] Theorem 4 (UNSAT, QF_BV 64-bit): 3-tap normalized FIR [0.25, 0.50, 0.25] NEVER overflows int32
    t0 = time.perf_counter()
    x0, x1, x2 = BitVec("x0", 32), BitVec("x1", 32), BitVec("x2", 32)
    s4 = Solver()
    acc = (SignExt(32, x0) * BitVecVal(16384, 64)
         + SignExt(32, x1) * BitVecVal(32768, 64)
         + SignExt(32, x2) * BitVecVal(16384, 64))
    y = (acc + BitVecVal(1 << 15, 64)) >> 16
    s4.add(Or(y > BitVecVal(INT32_MAX, 64), y < BitVecVal(INT32_MIN, 64)))
    res4 = s4.check()
    dt4 = (time.perf_counter() - t0) * 1000
    assert res4 == unsat
    print(f"[4] Theorem 4 (3-tap normalized FIR [0.25,0.5,0.25] overflow-free over 2^96): {res4} ({dt4:.1f} ms)")

    print("ALL_Z3_PROOFS_VERIFIED: 1/1 SAT counterexample + 6/6 UNSAT theorems")

if __name__ == "__main__":
    main()
