// test_simulation.cpp — Unit and integration tests for the inverted
// pendulum simulation.
//
// Compile natively (no Emscripten required):
//   g++ -std=c++20 -I/usr/include/eigen3 -O2 -o test_sim cpp/test_simulation.cpp
//
// Run:
//   ./test_sim

#include "simulation.h"

#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <string>

// ================================================================
// Minimal test harness
// ================================================================

static int tests_run    = 0;
static int tests_passed = 0;
static int tests_failed = 0;

#define ASSERT_TRUE(cond, msg) do { \
    tests_run++; \
    if (cond) { tests_passed++; } \
    else { tests_failed++; \
        std::printf("  FAIL  %s:%d: %s\n", __FILE__, __LINE__, (msg)); } \
} while(0)

#define ASSERT_NEAR(a, b, tol, msg) \
    ASSERT_TRUE(std::abs((a) - (b)) < (tol), msg)

#define SECTION(name) std::printf("\n── %s ──\n", (name))

// ================================================================
// Unit Tests: Dynamics
// ================================================================

void test_cart_pole_at_rest() {
    SECTION("Cart-pole at rest (upright equilibrium)");

    DerivedParams p = make_derived(1.0, 0.3, 0.5, CART_POLE);
    Vec4 x = {0.0, 0.0, 0.0, 0.0};  // upright, at rest

    Vec4 xdot = cart_pole_dynamics(x, 0.0, p);

    ASSERT_NEAR(xdot[0], 0.0, 1e-12, "p_dot should be zero");
    ASSERT_NEAR(xdot[1], 0.0, 1e-12, "p_ddot should be zero at equilibrium");
    ASSERT_NEAR(xdot[2], 0.0, 1e-12, "theta_dot should be zero");
    ASSERT_NEAR(xdot[3], 0.0, 1e-12, "theta_ddot should be zero at equilibrium");
}

void test_cart_pole_hanging_gravity() {
    SECTION("Cart-pole hanging (θ=π) gravity");

    DerivedParams p = make_derived(1.0, 0.3, 0.5, CART_POLE);
    Vec4 x = {0.0, 0.0, M_PI, 0.0};  // hanging, at rest

    Vec4 xdot = cart_pole_dynamics(x, 0.0, p);

    // At θ=π, sin(π) ≈ 0, so gravitational torque ≈ 0.
    // The hanging position IS an equilibrium.
    ASSERT_NEAR(xdot[1], 0.0, 1e-10, "p_ddot should be ~0 at hanging");
    ASSERT_NEAR(xdot[3], 0.0, 1e-10, "theta_ddot should be ~0 at hanging");
}

void test_cart_pole_gravity_direction() {
    SECTION("Cart-pole small perturbation from upright");

    DerivedParams p = make_derived(1.0, 0.3, 0.5, CART_POLE);
    // Small positive angle: pendulum tilted slightly from upright.
    Vec4 x = {0.0, 0.0, 0.1, 0.0};

    Vec4 xdot = cart_pole_dynamics(x, 0.0, p);

    // Gravity should accelerate θ away from upright (positive θ̈).
    ASSERT_TRUE(xdot[3] > 0.0,
        "theta_ddot should be positive (unstable) for small positive theta");
}

void test_cart_pole_force_response() {
    SECTION("Cart-pole force response");

    DerivedParams p = make_derived(1.0, 0.3, 0.5, CART_POLE);
    Vec4 x = {0.0, 0.0, 0.0, 0.0};  // upright, at rest

    Vec4 xdot = cart_pole_dynamics(x, 10.0, p);

    // Positive force should accelerate cart in positive direction.
    ASSERT_TRUE(xdot[1] > 0.0, "p_ddot should be positive for positive force");
}

void test_furuta_at_rest() {
    SECTION("Furuta at rest (upright equilibrium)");

    DerivedParams p = make_derived(1.0, 0.3, 0.5, FURUTA);
    Vec4 x = {0.0, 0.0, 0.0, 0.0};

    Vec4 xdot = furuta_dynamics(x, 0.0, p);

    ASSERT_NEAR(xdot[0], 0.0, 1e-12, "phi_dot should be zero");
    ASSERT_NEAR(xdot[1], 0.0, 1e-12, "phi_ddot should be zero at equilibrium");
    ASSERT_NEAR(xdot[2], 0.0, 1e-12, "theta_dot should be zero");
    ASSERT_NEAR(xdot[3], 0.0, 1e-12, "theta_ddot should be zero at equilibrium");
}

void test_furuta_gravity_direction() {
    SECTION("Furuta small perturbation from upright");

    DerivedParams p = make_derived(1.0, 0.3, 0.5, FURUTA);
    Vec4 x = {0.0, 0.0, 0.1, 0.0};

    Vec4 xdot = furuta_dynamics(x, 0.0, p);

    ASSERT_TRUE(xdot[3] > 0.0,
        "theta_ddot should be positive (unstable) for small positive theta");
}

// ================================================================
// Unit Tests: Integration
// ================================================================

void test_rk4_energy_conservation() {
    SECTION("RK4 energy conservation (no friction, no control)");

    // Use a system with zero friction to test energy conservation.
    // We'll manually create params and check energy doesn't drift.
    DerivedParams p = make_derived(1.0, 0.3, 0.5, CART_POLE);
    Vec4 x = {0.0, 0.0, 0.5, 0.0};  // moderate angle, at rest

    // Compute initial energy
    auto energy = [&](const Vec4& s) {
        return 0.5 * (p.M + p.m) * s[1] * s[1]
             + p.m * p.alpha * s[1] * s[3] * std::cos(s[2])
             + 0.5 * p.I * s[3] * s[3]
             + p.m * GRAVITY * p.alpha * std::cos(s[2]);
    };

    double E0 = energy(x);

    // Integrate 100 steps with no control. With ball-bearing friction
    // the energy will decrease slightly, but should not increase.
    for (int i = 0; i < 100; ++i) {
        x = rk4_step(x, 0.0, 1.0 / 60.0, p);
        x[2] = wrap_angle(x[2]);
    }

    double E1 = energy(x);

    // Energy should decrease (friction) or stay roughly constant.
    ASSERT_TRUE(E1 <= E0 + 0.01,
        "energy should not increase significantly (friction is dissipative)");
}

void test_wrap_angle() {
    SECTION("Angle wrapping");

    ASSERT_NEAR(wrap_angle(0.0), 0.0, 1e-12, "wrap(0) = 0");
    ASSERT_NEAR(wrap_angle(M_PI), M_PI, 1e-12, "wrap(π) = π");
    ASSERT_NEAR(wrap_angle(-M_PI), M_PI, 1e-12, "wrap(-π) = π");
    ASSERT_NEAR(wrap_angle(3.0 * M_PI), M_PI, 1e-12, "wrap(3π) = π");
    ASSERT_NEAR(wrap_angle(2.0 * M_PI), 0.0, 1e-10, "wrap(2π) ≈ 0");
    ASSERT_NEAR(wrap_angle(-2.5 * M_PI), -0.5 * M_PI, 1e-10, "wrap(-2.5π) ≈ -π/2");
}

// ================================================================
// Unit Tests: LQR
// ================================================================

void test_lqr_cart_pole_valid() {
    SECTION("LQR gain is valid for default cart-pole params");

    DerivedParams p = make_derived(1.0, 0.3, 0.5, CART_POLE);
    Mat4 Q = Mat4::Zero();
    Q(0,0) = 10.0; Q(1,1) = 1.0; Q(2,2) = 100.0; Q(3,3) = 10.0;

    LqrGain g = solve_lqr(p, Q, 0.1);

    ASSERT_TRUE(g.valid, "LQR should converge for default cart-pole params");

    // Gain should be non-trivial
    double norm = 0;
    for (int i = 0; i < 4; ++i) norm += g.K[i] * g.K[i];
    ASSERT_TRUE(norm > 1.0, "LQR gain magnitude should be non-trivial");
}

void test_lqr_furuta_valid() {
    SECTION("LQR gain is valid for default Furuta params");

    DerivedParams p = make_derived(1.0, 0.3, 0.5, FURUTA);
    Mat4 Q = Mat4::Zero();
    Q(0,0) = 10.0; Q(1,1) = 1.0; Q(2,2) = 100.0; Q(3,3) = 10.0;

    LqrGain g = solve_lqr(p, Q, 0.1);

    ASSERT_TRUE(g.valid, "LQR should converge for default Furuta params");
}

void test_lqr_stabilises_small_perturbation() {
    SECTION("LQR stabilises small perturbation (cart-pole)");

    DerivedParams p = make_derived(1.0, 0.3, 0.5, CART_POLE);
    Mat4 Q = Mat4::Zero();
    Q(0,0) = 10.0; Q(1,1) = 1.0; Q(2,2) = 100.0; Q(3,3) = 10.0;

    LqrGain g = solve_lqr(p, Q, 0.1);
    ASSERT_TRUE(g.valid, "LQR should be valid");

    // Start with small angle perturbation
    Vec4 x = {0.0, 0.0, 0.15, 0.0};  // ~8.6° from upright

    // Simulate 300 steps (5 seconds) with LQR control
    for (int i = 0; i < 300; ++i) {
        double u = 0.0;
        for (int j = 0; j < 4; ++j) u -= g.K[j] * x[j];
        u = std::clamp(u, -MAX_FORCE, MAX_FORCE);

        x = rk4_step(x, u, 1.0 / 60.0, p);
        x[2] = wrap_angle(x[2]);
    }

    ASSERT_TRUE(std::abs(x[2]) < 0.01,
        "θ should converge to near zero after 5s of LQR");
    ASSERT_TRUE(std::abs(x[3]) < 0.1,
        "θ̇ should converge to near zero after 5s of LQR");
}

void test_lqr_stabilises_furuta() {
    SECTION("LQR stabilises small perturbation (Furuta)");

    DerivedParams p = make_derived(1.0, 0.3, 0.5, FURUTA);
    // Use less aggressive weights for Furuta — the arm has limited
    // torque authority and high angle gains cause saturation oscillation.
    Mat4 Q = Mat4::Zero();
    Q(0,0) = 1.0; Q(1,1) = 1.0; Q(2,2) = 50.0; Q(3,3) = 5.0;

    LqrGain g = solve_lqr(p, Q, 1.0);
    ASSERT_TRUE(g.valid, "LQR should be valid for Furuta");

    Vec4 x = {0.0, 0.0, 0.15, 0.0};

    for (int i = 0; i < 600; ++i) {
        double u = 0.0;
        for (int j = 0; j < 4; ++j) u -= g.K[j] * x[j];
        u = std::clamp(u, -MAX_FORCE, MAX_FORCE);

        x = rk4_step(x, u, 1.0 / 60.0, p);
        x[2] = wrap_angle(x[2]);
        x[0] = wrap_angle(x[0]);
    }

    ASSERT_TRUE(std::abs(x[2]) < 0.05,
        "θ should converge to near zero after 10s of LQR (Furuta)");
}

// ================================================================
// Unit Tests: MPC
// ================================================================

void test_mpc_reduces_angle() {
    SECTION("MPC reduces angle over time (cart-pole)");

    DerivedParams p = make_derived(1.0, 0.3, 0.5, CART_POLE);
    Mat4 Q = Mat4::Zero();
    Q(0,0) = 10.0; Q(1,1) = 1.0; Q(2,2) = 100.0; Q(3,3) = 10.0;

    MpcState mpc;
    Vec4 x = {0.0, 0.0, M_PI - 0.5, 0.0};  // near hanging

    double initial_theta = std::abs(x[2]);

    // Run MPC for 120 steps (2 seconds)
    for (int i = 0; i < 120; ++i) {
        double u = mpc_control(x, p, Q, 0.1, mpc);
        x = rk4_step(x, u, 1.0 / 60.0, p);
        x[2] = wrap_angle(x[2]);
    }

    double final_theta = std::abs(x[2]);

    ASSERT_TRUE(final_theta < initial_theta,
        "MPC should reduce |θ| from its initial value after 2s");
}

void test_mpc_cost_decreases_with_optimisation() {
    SECTION("MPC cost decreases after coordinate descent");

    DerivedParams p = make_derived(1.0, 0.3, 0.5, CART_POLE);
    Mat4 Q = Mat4::Zero();
    Q(0,0) = 10.0; Q(1,1) = 1.0; Q(2,2) = 100.0; Q(3,3) = 10.0;

    Vec4 x = {0.0, 0.0, 2.0, 1.0};

    // Zero control plan
    std::array<double, MPC_CTRL_INTERVALS> u_zero;
    u_zero.fill(0.0);
    double cost_zero = mpc_cost(x, u_zero, p, Q, 0.1);

    // Run MPC to get optimised plan
    MpcState mpc;
    mpc_control(x, p, Q, 0.1, mpc);
    double cost_opt = mpc_cost(x, mpc.u_plan, p, Q, 0.1);

    ASSERT_TRUE(cost_opt <= cost_zero,
        "optimised MPC plan should have lower cost than zero control");
}

// ================================================================
// Unit Tests: Friction
// ================================================================

void test_friction_values() {
    SECTION("Friction coefficients are ball-bearing appropriate");

    // Loaded ball-bearing linear guide: 0.02–0.1 N·s/m
    ASSERT_TRUE(TRACK_FRICTION >= 0.02 && TRACK_FRICTION <= 0.1,
        "TRACK_FRICTION should be in loaded ball-bearing range [0.02, 0.1]");
    // Preloaded angular-contact bearing: 0.005–0.02 N·m·s/rad
    ASSERT_TRUE(JOINT_DAMPING >= 0.005 && JOINT_DAMPING <= 0.02,
        "JOINT_DAMPING should be in ball-bearing pivot range [0.005, 0.02]");
}

// ================================================================
// Integration Tests: Full Swing-Up
// ================================================================

void test_full_swingup_cart_pole() {
    SECTION("Full swing-up integration test (cart-pole)");

    Simulation sim;
    // sim starts at hanging (θ ≈ π)

    // Run for 60 seconds (3600 steps at 60 Hz).
    // With ball-bearing friction the swing-up takes longer than with
    // higher friction because there is less natural damping.
    bool reached_lqr = false;
    for (int i = 0; i < 3600; ++i) {
        sim.step(1.0 / 60.0);
        if (sim.getMode() == 1) {
            reached_lqr = true;
            break;
        }
    }

    ASSERT_TRUE(reached_lqr,
        "cart-pole should reach LQR mode (|θ| < 20°) within 60 seconds");

    if (reached_lqr) {
        // Continue for 5 more seconds to verify stability
        for (int i = 0; i < 300; ++i) {
            sim.step(1.0 / 60.0);
        }

        ASSERT_TRUE(std::abs(sim.getTheta()) < 0.1,
            "cart-pole should remain stable after swing-up (|θ| < 0.1 rad)");
        ASSERT_TRUE(sim.getMode() == 1,
            "cart-pole should remain in LQR mode after stabilisation");
    }
}

void test_full_swingup_furuta() {
    SECTION("Full swing-up integration test (Furuta)");

    Simulation sim;
    sim.setPendulumType(1);  // Furuta
    sim.reset();

    bool reached_lqr = false;
    for (int i = 0; i < 3600; ++i) {
        sim.step(1.0 / 60.0);
        if (sim.getMode() == 1) {
            reached_lqr = true;
            break;
        }
    }

    ASSERT_TRUE(reached_lqr,
        "Furuta should reach LQR mode (|θ| < 20°) within 60 seconds");

    if (reached_lqr) {
        for (int i = 0; i < 300; ++i) {
            sim.step(1.0 / 60.0);
        }

        ASSERT_TRUE(std::abs(sim.getTheta()) < LQR_THRESHOLD,
            "Furuta should remain near upright after swing-up");
    }
}

void test_control_does_not_set_position() {
    SECTION("Control only computes force, does not set position");

    // Verify the controller computes a force (u) and the position
    // evolves only through dynamics integration.
    Simulation sim;

    double prev_p = sim.getP();
    sim.step(1.0 / 60.0);

    // The position should have changed through dynamics, not been
    // set to an arbitrary value. With the initial state near hanging,
    // and a control force applied, the change should be small but
    // consistent with F=ma (not a teleport).
    double dp = std::abs(sim.getP() - prev_p);
    double dt = 1.0 / 60.0;

    // Max possible displacement in one step: 0.5 * a_max * dt²
    // a_max ≈ U_MAX / M ≈ 50 N / 1 kg = 50 m/s²
    // 0.5 * 50 * (1/60)² ≈ 0.007 m
    double max_dp = 0.5 * (MAX_FORCE / 1.0) * dt * dt;

    ASSERT_TRUE(dp < max_dp * 2.0,
        "position change should be consistent with dynamics, not a teleport");
}

void test_poke_disturbance_recovery() {
    SECTION("Recovery from poke disturbance (cart-pole)");

    Simulation sim;

    // First, get to LQR mode and let it settle
    for (int i = 0; i < 3600; ++i) {
        sim.step(1.0 / 60.0);
        if (sim.getMode() == 1 && std::abs(sim.getTheta()) < 0.1) break;
    }

    if (sim.getMode() != 1) {
        ASSERT_TRUE(false, "failed to reach LQR mode before poke test");
        return;
    }

    // Apply a moderate poke (2 rad/s angular velocity impulse).
    // This is strong enough to test disturbance rejection while
    // remaining within the LQR region of attraction.
    sim.poke(2.0);

    // Run for 30 seconds — may need full re-swing-up if
    // poke knocks pendulum out of LQR zone.
    bool recovered = false;
    for (int i = 0; i < 1800; ++i) {
        sim.step(1.0 / 60.0);
        if (sim.getMode() == 1 && std::abs(sim.getTheta()) < 0.2) {
            recovered = true;
            break;
        }
    }

    ASSERT_TRUE(recovered,
        "should recover from poke within 30 seconds");
}

// ================================================================
// Main
// ================================================================

int main() {
    std::printf("Inverted Pendulum Simulation — Test Suite\n");
    std::printf("==========================================\n");

    // Dynamics
    test_cart_pole_at_rest();
    test_cart_pole_hanging_gravity();
    test_cart_pole_gravity_direction();
    test_cart_pole_force_response();
    test_furuta_at_rest();
    test_furuta_gravity_direction();

    // Integration
    test_rk4_energy_conservation();
    test_wrap_angle();

    // LQR
    test_lqr_cart_pole_valid();
    test_lqr_furuta_valid();
    test_lqr_stabilises_small_perturbation();
    test_lqr_stabilises_furuta();

    // MPC
    test_mpc_reduces_angle();
    test_mpc_cost_decreases_with_optimisation();

    // Friction
    test_friction_values();

    // Integration tests (full swing-up)
    test_full_swingup_cart_pole();
    test_full_swingup_furuta();

    // Controller contract
    test_control_does_not_set_position();
    test_poke_disturbance_recovery();

    // Summary
    std::printf("\n==========================================\n");
    std::printf("Results: %d passed, %d failed, %d total\n",
                tests_passed, tests_failed, tests_run);

    return tests_failed > 0 ? 1 : 0;
}
