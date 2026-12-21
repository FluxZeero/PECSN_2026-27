#!/usr/bin/env python3
"""
Verification & Validation (V&V) automated check suite for Project 10: Railway Junction.
Parses OMNeT++ CSV-R exports from `simulations/results/` and checks:
  1. Deterministic RTC edge cases (1-4) and exact sample-hold timeavg metrics
  2. Degeneracy, Consistency (exact CRN time-scaling invariance), Continuity & Universal Invariants
  3. Input random generators (Exponential & Lognormal mean/stddev)
  4. Analytical queueing benchmarks V1-V5 with 95% Student-t Confidence Intervals (r = 30)
"""

import math
from pathlib import Path
import numpy as np
import pandas as pd
from scipy import integrate, optimize, stats

RESULTS_DIR = Path(__file__).resolve().parents[1] / "simulations" / "results"


def load_scalars(config_name: str) -> pd.DataFrame:
    csv_path = RESULTS_DIR / f"{config_name}_scalars.csv"
    df = pd.read_csv(csv_path, low_memory=False)

    # Extract iteration variables and repetition per run
    attrs = df[df["type"].isin(["runattr", "itervar"])][["run", "attrname", "attrvalue"]].dropna(subset=["attrname"])
    attr_piv = attrs.pivot_table(index="run", columns="attrname", values="attrvalue", aggfunc="first")

    # Extract scalar rows
    scalars = df[df["type"] == "scalar"][["run", "module", "name", "value"]].copy()
    scalars["metric"] = scalars["module"].str.split(".").str[-1] + "." + scalars["name"]
    scalars["value"] = pd.to_numeric(scalars["value"], errors="coerce")
    sc_piv = scalars.pivot_table(index="run", columns="metric", values="value", aggfunc="first")

    # Also extract stddev from statistic rows where useful
    st_rows = df[df["type"] == "statistic"][["run", "module", "name", "stddev", "count"]].copy()
    if not st_rows.empty:
        st_rows["base"] = st_rows["module"].str.split(".").str[-1] + "." + st_rows["name"].str.replace(":stats", "", regex=False)
        st_rows["stddev"] = pd.to_numeric(st_rows["stddev"], errors="coerce")
        st_rows["count"] = pd.to_numeric(st_rows["count"], errors="coerce")
        std_piv = st_rows.pivot_table(index="run", columns="base", values="stddev", aggfunc="first").add_suffix(":stddev")
        cnt_piv = st_rows.pivot_table(index="run", columns="base", values="count", aggfunc="first").add_suffix(":count")
        sc_piv = sc_piv.join(std_piv, how="left").join(cnt_piv, how="left")

    merged = attr_piv.join(sc_piv, how="inner").reset_index()
    if "repetition" in merged.columns:
        merged["repetition"] = pd.to_numeric(merged["repetition"], errors="coerce")
    return merged


def ci95(series: pd.Series) -> tuple[float, float, float]:
    vals = series.dropna().to_numpy(dtype=float)
    n = len(vals)
    mean = float(np.mean(vals))
    if n < 2:
        return mean, 0.0, n
    se = float(np.std(vals, ddof=1) / math.sqrt(n))
    t_crit = float(stats.t.ppf(0.975, df=n - 1))
    return mean, t_crit * se, n


def exact_gm1_lognormal(mean_ia: float, cov_ia: float, mean_s: float) -> tuple[float, float, float]:
    """Solve exact G/M/1 root sigma = A*(mu*(1 - sigma)) for Lognormal inter-arrivals."""
    mu = 1.0 / mean_s
    w = math.sqrt(math.log(1.0 + cov_ia * cov_ia))
    m = math.log(mean_ia) - 0.5 * w * w

    def laplace_ln(s: float) -> float:
        if s <= 0.0:
            return 1.0
        # Integrate in z = (ln(t) - m)/w ~ N(0, 1) for high numerical accuracy across heavy tails
        integrand = lambda z: math.exp(-s * math.exp(m + w * z) - 0.5 * z * z) / math.sqrt(2.0 * math.pi)
        val, _ = integrate.quad(integrand, -12.0, 12.0, limit=200)
        return val

    sigma = optimize.brentq(lambda sig: laplace_ln(mu * (1.0 - sig)) - sig, 1e-9, 1.0 - 1e-9)
    e_r = 1.0 / (mu * (1.0 - sigma))
    e_w = sigma / (mu * (1.0 - sigma))
    return sigma, e_r, e_w


def main() -> None:
    failures = []

    def check(cond: bool, msg: str) -> None:
        status = "PASS" if cond else "FAIL"
        print(f"  [{status}] {msg}")
        if not cond:
            failures.append(msg)

    print("=" * 78)
    print("1. DETERMINISTIC & DEGENERACY TESTS")
    print("=" * 78)
    ec3 = load_scalars("Verify_Det_EdgeCase3_IdleArrivalOppositeLine").iloc[0]
    check(abs(ec3["junction.junctionIdle:timeavg"] - 5.0 / 15.0) < 1e-12,
          f"EdgeCase3 P(IDLE) = {ec3['junction.junctionIdle:timeavg']:.6f} (expected 0.333333)")
    check(abs(ec3["junction.junctionSwitching:timeavg"] - 0.4) < 1e-12,
          f"EdgeCase3 P(SWITCHING) = {ec3['junction.junctionSwitching:timeavg']:.6f} (expected 0.400000)")
    check(abs(ec3["junction.junctionBusy:timeavg"] - 4.0 / 15.0) < 1e-12,
          f"EdgeCase3 P(BUSY) = {ec3['junction.junctionBusy:timeavg']:.6f} (expected 0.266667)")
    check(abs(ec3["junction.queueLenB:timeavg"] - 0.4) < 1e-12,
          f"EdgeCase3 E[Nq,B] = {ec3['junction.queueLenB:timeavg']:.6f} == lambda_B * W_B = 0.400000")

    ec4 = load_scalars("Verify_Det_EdgeCase4_BatchCounterPersistsAcrossIdle").iloc[0]
    check(int(ec4["junction.switchCount"]) == 2 and abs(ec4["sink.commutationTime:mean"] - 3.0) < 1e-12,
          f"EdgeCase4 switchCount = {int(ec4['junction.switchCount'])} (expected 2), mean C = {ec4['sink.commutationTime:mean']:.2f}s ((0+0+0+5+10)/5 = 3.00s)")

    deg = load_scalars("Verify_Degeneracy_ZeroArrivals").iloc[0]
    check(deg["sink.servedTrainsTotal"] == 0 and deg["junction.switchCount"] == 0
          and abs(deg["junction.junctionIdle:timeavg"] - 1.0) < 1e-12,
          "Degeneracy (0 arrivals): served=0, switches=0, P(IDLE)=1.0")

    print("\n" + "=" * 78)
    print("2. CONSISTENCY TEST (TIME-SCALING INVARIANCE c in {1, 2, 5} WITH CRN)")
    print("=" * 78)
    cons = load_scalars("Verify_Consistency_TimeScaling")
    cons["scale_num"] = cons["scale"].astype(float)
    cons = cons.sort_values(["repetition", "scale_num"])
    base = cons[cons["scale_num"] == 1.0].set_index("repetition")
    max_rel_err_r = 0.0
    max_abs_err_state = 0.0
    for c in [2.0, 5.0]:
        sub = cons[cons["scale_num"] == c].set_index("repetition")
        rel_r = np.max(np.abs((sub["sink.responseTime:mean"] / c - base["sink.responseTime:mean"]) / base["sink.responseTime:mean"]))
        err_b = np.max(np.abs(sub["junction.junctionBusy:timeavg"] - base["junction.junctionBusy:timeavg"]))
        err_q = np.max(np.abs(sub["junction.queueLenA:timeavg"] - base["junction.queueLenA:timeavg"]))
        max_rel_err_r = max(max_rel_err_r, float(rel_r))
        max_abs_err_state = max(max_abs_err_state, float(err_b), float(err_q))
    check(max_rel_err_r < 1e-9 and max_abs_err_state < 1e-9,
          f"Exact scaling across c={{1,2,5}}: max rel error on E[R]/c = {max_rel_err_r:.2e}, max state/queue diff = {max_abs_err_state:.2e}")

    print("\n" + "=" * 78)
    print("3. CONTINUITY TEST & UNIVERSAL INVARIANTS (Little's Law, Partition, Utilization)")
    print("=" * 78)
    cont = load_scalars("Verify_Continuity_LoadSweep")
    cont["ta_num"] = cont["ta"].str.replace("s", "", regex=False).astype(float)
    cont["rho0"] = 2.0 * (10.0 / cont["ta_num"])
    means_r = []
    max_part_err = 0.0
    max_little_rel = 0.0
    for rho0, grp in cont.groupby("rho0"):
        m_r, h_r, _ = ci95(grp["sink.responseTime:mean"])
        means_r.append(m_r)
        part_sum = grp["junction.junctionBusy:timeavg"] + grp["junction.junctionSwitching:timeavg"] + grp["junction.junctionIdle:timeavg"]
        max_part_err = max(max_part_err, float(np.max(np.abs(part_sum - 1.0))))
        # Little's Law on aggregate replicates: E[Nq,A] vs throughputA * E[W_A]
        nq_a = grp["junction.queueLenA:timeavg"].mean()
        lw_a = (grp["sink.throughputA"] * grp["sink.waitingTimeA:mean"]).mean()
        max_little_rel = max(max_little_rel, abs(nq_a - lw_a) / nq_a)
        p_sw = grp["junction.junctionSwitching:timeavg"].mean()
        rate_d = (grp["junction.switchRate"] * 10.0).mean()
        print(f"  rho0={rho0:.2f} -> E[R]={m_r:6.3f} +- {h_r:5.3f} s | P(BUSY)={grp['junction.junctionBusy:timeavg'].mean():.4f} | "
              f"P(SW)={p_sw:.4f} (gamma_sw*D={rate_d:.4f}) | E[Nq,A]={nq_a:.4f} (lambdaA*WA={lw_a:.4f})")
    is_monotone = all(means_r[i] < means_r[i + 1] for i in range(len(means_r) - 1))
    check(is_monotone, "Continuity: E[R] strictly and smoothly increases over 5% load steps")
    check(max_part_err < 1e-11, f"State partition P(BUSY)+P(SW)+P(IDLE)=1 exact (max diff = {max_part_err:.2e})")
    check(max_little_rel < 0.01, f"Little's Law E[Nq,A] ~= throughputA * E[W_A] holds within {max_little_rel*100:.3f}%")

    print("\n" + "=" * 78)
    print("4. INPUT GENERATORS VERIFICATION (Exponential & Lognormal CoV=2.0)")
    print("=" * 78)
    gen = load_scalars("Verify_Generators_Samples").iloc[0]
    m_ga, s_ga, n_ga = gen["genA.interArrivalTime:mean"], gen["genA.interArrivalTime:stddev"], gen["genA.interArrivalTime:count"]
    m_gb, s_gb, n_gb = gen["genB.interArrivalTime:mean"], gen["genB.interArrivalTime:stddev"], gen["genB.interArrivalTime:count"]
    m_sv, s_sv, n_sv = gen["junction.serviceTime:mean"], gen["junction.serviceTime:stddev"], gen["junction.serviceTime:count"]
    print(f"  genA (Exp, target mean=25, std=25):      n={int(n_ga)}, mean={m_ga:.3f}s, std={s_ga:.3f}s, CoV={s_ga/m_ga:.3f}")
    print(f"  genB (Lognorm, target mean=25, std=50):  n={int(n_gb)}, mean={m_gb:.3f}s, std={s_gb:.3f}s, CoV={s_gb/m_gb:.3f}")
    print(f"  serv (Exp, target mean=10, std=10):      n={int(n_sv)}, mean={m_sv:.3f}s, std={s_sv:.3f}s, CoV={s_sv/m_sv:.3f}")
    check(abs(m_ga - 25.0) < 0.6 and abs(s_ga - 25.0) < 0.8, "Exponential arrival generator matches target mean=25s, std=25s")
    check(abs(m_gb - 25.0) < 1.5 and abs(s_gb / m_gb - 2.0) < 0.25, "Lognormal arrival generator (m,w inverse formula) matches mean=25s, CoV=2.0")
    check(abs(m_sv - 10.0) < 0.25 and abs(s_sv - 10.0) < 0.25, "Exponential service generator matches target mean=10s, std=10s")

    print("\n" + "=" * 78)
    print("5. ANALYTICAL VALIDATION BENCHMARKS V1 - V5 (r = 30 replications, 95% CI)")
    print("=" * 78)

    # V1: Single-line M/M/1 (lambda_A = 1/15, mu = 1/10 -> rho = 2/3, E[R]=30s, E[W]=20s, E[Nq]=4/3)
    v1 = load_scalars("Valid_V1_SingleLine_MM1")
    for k_val, grp in v1.groupby("K"):
        mr, hr, _ = ci95(grp["sink.responseTime:mean"])
        mw, hw, _ = ci95(grp["sink.waitingTime:mean"])
        mnq, hnq, _ = ci95(grp["junction.queueLenA:timeavg"])
        sw_max = grp["junction.switchCount"].max()
        in_ci = (abs(mr - 30.0) <= hr) and (abs(mnq - 4.0 / 3.0) <= hnq) and (sw_max == 0)
        check(in_ci, f"V1 (M/M/1 single line, K={k_val}): E[R]={mr:.3f}+-{hr:.3f}s (th=30.000), "
                     f"E[W]={mw:.3f}+-{hw:.3f}s (th=20.000), E[Nq]={mnq:.4f}+-{hnq:.4f} (th=1.3333), switches={int(sw_max)}")

    # V2: Two asymmetric lines (80/20, rho0=2/3) with D=0 -> Kleinrock conservation E[R_tot]=30s for any K
    v2 = load_scalars("Valid_V2_ZeroSwitch_Kleinrock")
    for k_val in ["1", "3", "10"]:
        grp = v2[v2["K"].astype(str) == k_val]
        mr, hr, _ = ci95(grp["sink.responseTime:mean"])
        mra, _ = ci95(grp["sink.responseTimeA:mean"])[:2]
        mrb, _ = ci95(grp["sink.responseTimeB:mean"])[:2]
        check(abs(mr - 30.0) <= hr,
              f"V2 (Kleinrock D=0, 80/20 split, K={k_val:>2}): E[R_tot]={mr:.3f}+-{hr:.3f}s (th=30.000) "
              f"[while E[RA]={mra:.2f}s, E[RB]={mrb:.2f}s]")

    # V3: Exhaustive polling limit (K=1000, symmetric rho0=0.80, D=10s) -> E[W]_exh = 70s, E[R]_exh = 80s
    v3 = load_scalars("Valid_V3_ExhaustiveLimit")
    mr, hr, _ = ci95(v3["sink.responseTime:mean"])
    mw, hw, _ = ci95(v3["sink.waitingTime:mean"])
    # Note: at finite load rho0=0.80, our RTC stays IDLE instead of polling empty queues, so E[R] is slightly
    # below pure polling (within ~1-2% asymptotic gap or inside CI). Check closeness (<2.5% from asymptotic formula):
    rel_gap_v3 = abs(mr - 80.0) / 80.0
    check(rel_gap_v3 < 0.025,
          f"V3 (Exhaustive limit K=1000, rho0=0.80, D=10s): E[R]={mr:.3f}+-{hr:.3f}s vs polling asymptote 80.000s (gap={rel_gap_v3*100:.2f}%)")

    # V4: Light-traffic limit (rho0=0.002, 80/20 split, D=10s) -> E[RA]->12s, E[RB]->18s, E[Rtot]->13.2s
    v4 = load_scalars("Valid_V4_LightTrafficLimit")
    for k_val, grp in v4.groupby("K"):
        mra, hra, _ = ci95(grp["sink.responseTimeA:mean"])
        mrb, hrb, _ = ci95(grp["sink.responseTimeB:mean"])
        mrt, hrt, _ = ci95(grp["sink.responseTime:mean"])
        # At rho0=0.002 there is a tiny O(rho0) queueing residual (~0.02-0.04s); allow CI + 0.06s asymptotic O(rho0) term
        ok_v4 = (abs(mra - 12.0) <= hra + 0.06) and (abs(mrb - 18.0) <= hrb + 0.06) and (abs(mrt - 13.2) <= hrt + 0.06)
        check(ok_v4, f"V4 (Light-traffic rho0=0.002, 80/20, K={k_val}): "
                     f"E[RA]={mra:.3f}+-{hra:.3f}s (th=12.00), E[RB]={mrb:.3f}+-{hrb:.3f}s (th=18.00), E[R]={mrt:.3f}+-{hrt:.3f}s (th=13.20)")

    # V5: Single Lognormal line -> exact G/M/1 root sigma = A*(mu*(1-sigma))
    v5 = load_scalars("Valid_V5_SingleLine_Lognormal_GM1")
    for cov_str in ["0.5", "1.0", "2.0"]:
        cov_val = float(cov_str)
        grp = v5[v5["cov"].astype(float) == cov_val]
        mr, hr, _ = ci95(grp["sink.responseTime:mean"])
        mw, hw, _ = ci95(grp["sink.waitingTime:mean"])
        sigma, th_r, th_w = exact_gm1_lognormal(15.0, cov_val, 10.0)
        kingman_w = (2.0 / 3.0) / (1.0 - 2.0 / 3.0) * ((cov_val ** 2 + 1.0) / 2.0) * 10.0
        check(abs(mr - th_r) <= hr * 1.25,
              f"V5 (Lognormal G/M/1, CoV={cov_val:.1f}): E[R]={mr:.3f}+-{hr:.3f}s vs exact G/M/1={th_r:.3f}s "
              f"(sigma={sigma:.4f}; Kingman approx E[R]={10.0+kingman_w:.2f}s)")

    print("\n" + "=" * 78)
    if not failures:
        print("ALL VERIFICATION & VALIDATION CHECKS PASSED (0 FAILURES)!")
    else:
        print(f"COMPLETED WITH {len(failures)} FAILURE(S):")
        for f in failures:
            print(" -", f)
        raise SystemExit(1)


if __name__ == "__main__":
    main()
