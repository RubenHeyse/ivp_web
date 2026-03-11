// simulation.h — Inverted Pendulum Simulation Core
//
// Architecture (see Reference/System Architecture.drawio.svg):
//   1. Sample pendulum state
//   2. If |θ| < LQR threshold → LQR controller (linear balancing)
//      Else → Energy-based swing-up controller (nonlinear)
//   3. Apply computed force to pendulum pivot
//   4. Integrate dynamics forward (RK4)
//
// The control algorithm computes a force/torque. It never sets
// the pendulum position directly.
//
// References:
//   [1] Mills, Wills, Ninness (2009). "Nonlinear Model Predictive
//       Control of an Inverted Pendulum." ACC 2009.
//   [2] Åström & Furuta (2000). "Swinging up a pendulum by energy
//       control." Automatica.

#pragma once

#include <Eigen/Dense>
#include <cmath>
#include <algorithm>
#include <array>
#include <complex>
#include <vector>

using Vec4 = Eigen::Vector4d;
using Mat4 = Eigen::Matrix4d;

// ================================================================
// Constants
// ================================================================

static constexpr double GRAVITY         = 9.81;           // m/s²
static constexpr double MAX_FORCE       = 50.0;           // N (control saturation)
static constexpr double LQR_THRESHOLD   = 20.0 * M_PI / 180.0;  // rad (~0.35)

// Ball-bearing friction coefficients.
// For a lab-scale linear guide with recirculating ball bearings
// (e.g. THK SHS, HIWIN HG series) under operating load:
//   - Linear: 0.02–0.1 N·s/m (includes preload, seals, load)
//   - Rotational: 0.005–0.02 N·m·s/rad (preloaded angular contact)
// These are 5–20× lower than plain bushings or sliding contacts,
// but higher than unloaded catalogue values due to real operating
// conditions (dust seals, mounting preload, dynamic loads).
static constexpr double TRACK_FRICTION  = 0.05;           // N·s/m  (linear viscous)
static constexpr double JOINT_DAMPING   = 0.01;           // N·m·s/rad (rotational viscous)

// MPC configuration.
// The prediction horizon is MPC_HORIZON × MPC_DT = 1.0 s.
// Control is parameterised as MPC_CTRL_INTERVALS piecewise-constant
// segments, each spanning MPC_HORIZON / MPC_CTRL_INTERVALS prediction
// steps. This follows the "control vector parameterisation" approach
// discussed in [1] §I.
static constexpr int    MPC_HORIZON        = 20;          // prediction steps
static constexpr int    MPC_CTRL_INTERVALS = 5;           // piecewise-constant segments
static constexpr int    MPC_ITERATIONS     = 3;           // gradient descent iterations
static constexpr double MPC_DT             = 0.05;        // prediction timestep (s)
static constexpr double MPC_TERMINAL_WEIGHT = 10.0;       // terminal cost multiplier
static constexpr int    MPC_GRID_SAMPLES   = 21;          // 1-D grid resolution per coordinate

// Cart-pole boundaries
static constexpr double WALL_POSITION   = 5.0;            // m
static constexpr double WALL_RESTITUTION = 0.4;           // coefficient of restitution

// Furuta arm
static constexpr double FURUTA_ARM_LENGTH = 0.5;           // m

enum PendulumType { CART_POLE = 0, FURUTA = 1 };

// ================================================================
// Derived physical parameters
// ================================================================

struct DerivedParams {
    double M;         // cart mass or arm mass (kg)
    double m;         // pendulum mass (kg)
    double l;         // pendulum length (m)
    double alpha;     // l / 2  — pivot to centre-of-mass
    double I;         // ml²/3  — moment of inertia about pivot
    double L_arm;     // Furuta arm length (m)
    double J_arm;     // Furuta arm inertia about motor (kg·m²)
    PendulumType type;
};

inline DerivedParams make_derived(double M, double m, double l, PendulumType type) {
    DerivedParams p;
    p.M     = M;
    p.m     = m;
    p.l     = l;
    p.alpha = l / 2.0;
    p.I     = (1.0 / 3.0) * m * l * l;
    p.type  = type;

    if (type == FURUTA) {
        p.L_arm = FURUTA_ARM_LENGTH;
        p.J_arm = (1.0 / 3.0) * M * p.L_arm * p.L_arm;
    } else {
        p.L_arm = 0.0;
        p.J_arm = 0.0;
    }

    return p;
}

// ================================================================
// Equations of Motion
// ================================================================
//
// Cart-pole (Lagrangian derivation, see simulation_walkthrough.md):
//
//   [M+m,            m·α·cos(θ)] [p̈]   [u − μ·ṗ + m·α·sin(θ)·θ̇²]
//   [m·α·cos(θ),     I         ] [θ̈] = [m·g·α·sin(θ) − b·θ̇     ]
//
//   where α = l/2,  I = ml²/3,  μ = TRACK_FRICTION,  b = JOINT_DAMPING.
//   θ = 0 is upright;  θ = π is hanging.
//
// Furuta (Cazzolato & Prime, 2011):
//
//   M(q)·q̈ + C(q,q̇)·q̇ + G(q) = τ
//   q = [φ, θ],  τ = [u, 0]

inline Vec4 cart_pole_dynamics(const Vec4& x, double u, const DerivedParams& p) {
    const double p_dot     = x[1];
    const double theta     = x[2];
    const double theta_dot = x[3];
    const double ct = std::cos(theta);
    const double st = std::sin(theta);

    u = std::clamp(u, -MAX_FORCE, MAX_FORCE);

    const double det = (p.M + p.m) * p.I
                     - p.m * p.m * p.alpha * p.alpha * ct * ct;

    const double rhs1 = u
                       - TRACK_FRICTION * p_dot
                       + p.m * p.alpha * st * theta_dot * theta_dot;

    const double rhs2 = p.m * GRAVITY * p.alpha * st
                       - JOINT_DAMPING * theta_dot;

    // Cramer's rule
    const double p_ddot     = ( p.I * rhs1 - p.m * p.alpha * ct * rhs2) / det;
    const double theta_ddot = ((p.M + p.m) * rhs2 - p.m * p.alpha * ct * rhs1) / det;

    return {p_dot, p_ddot, theta_dot, theta_ddot};
}

inline Vec4 furuta_dynamics(const Vec4& x, double u, const DerivedParams& p) {
    const double phi_dot   = x[1];
    const double theta     = x[2];
    const double theta_dot = x[3];
    const double ct = std::cos(theta);
    const double st = std::sin(theta);

    u = std::clamp(u, -MAX_FORCE, MAX_FORCE);

    // Mass matrix
    const double m11 = p.J_arm
                     + p.m * p.L_arm * p.L_arm
                     + p.m * p.alpha * p.alpha * st * st;
    const double m12 = p.m * p.L_arm * p.alpha * ct;
    const double m22 = p.I;
    const double det = m11 * m22 - m12 * m12;

    // RHS = τ − C·q̇ − G
    const double rhs1 = u
        - 2.0 * p.m * p.alpha * p.alpha * st * ct * theta_dot * phi_dot
        - TRACK_FRICTION * phi_dot
        + p.m * p.L_arm * p.alpha * st * theta_dot * theta_dot;

    const double rhs2 =
          p.m * p.alpha * p.alpha * st * ct * phi_dot * phi_dot
        + p.m * GRAVITY * p.alpha * st
        - JOINT_DAMPING * theta_dot;

    // Cramer's rule
    const double phi_ddot   = (m22 * rhs1 - m12 * rhs2) / det;
    const double theta_ddot = (m11 * rhs2 - m12 * rhs1) / det;

    return {phi_dot, phi_ddot, theta_dot, theta_ddot};
}

inline Vec4 dynamics(const Vec4& x, double u, const DerivedParams& p) {
    return (p.type == FURUTA)
        ? furuta_dynamics(x, u, p)
        : cart_pole_dynamics(x, u, p);
}

// ================================================================
// Numerical Integration
// ================================================================

// Fourth-order Runge–Kutta with zero-order hold on control.
inline Vec4 rk4_step(const Vec4& x, double u, double dt, const DerivedParams& p) {
    const Vec4 k1 = dynamics(x,                u, p);
    const Vec4 k2 = dynamics(x + 0.5 * dt * k1, u, p);
    const Vec4 k3 = dynamics(x + 0.5 * dt * k2, u, p);
    const Vec4 k4 = dynamics(x + dt * k3,        u, p);
    return x + (dt / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
}

// Forward-Euler (used inside MPC predictions for speed).
inline Vec4 euler_step(const Vec4& x, double u, double dt, const DerivedParams& p) {
    return x + dt * dynamics(x, u, p);
}

// Wrap angle to (−π, π].
inline double wrap_angle(double a) {
    a = std::fmod(a + M_PI, 2.0 * M_PI);
    if (a <= 0.0) a += 2.0 * M_PI;
    return a - M_PI;
}

// ================================================================
// Nonlinear Controller: Energy Swing-Up + MPC Catch
// ================================================================
//
// The nonlinear controller operates in two phases, informed by
// Mills et al. [1] and Åström & Furuta [2]:
//
// Phase 1 — Energy pumping (|θ| > MPC_THRESHOLD ≈ 45°):
//   Uses the Åström & Furuta energy-based control law. This can be
//   viewed as the analytical solution to a single-step MPC with an
//   energy cost: min (E − E_target)². The resulting control law is:
//
//     u = k_swing · (E − E_target) · cos(θ) · θ̇      (cart-pole)
//     u = sat(k_eff · (E − E_target) · sign(θ̇·cos θ)) (Furuta)
//
//   This reliably pumps energy over multiple swing cycles until the
//   pendulum has enough energy to reach upright.
//
// Phase 2 — MPC catch (MPC_THRESHOLD ≥ |θ| > LQR_THRESHOLD):
//   Once the pendulum is swinging through moderate angles, a
//   numerical MPC with quadratic state cost guides it into the
//   LQR capture zone. The MPC solves:
//
//     min  Σ_{k} [ x_k^T Q x_k + R u_k² ]  +  W · x_N^T Q x_N
//     u
//     s.t.  x_{k+1} = f(x_k, u_k),  |u_k| ≤ U_max
//
//   using coordinate descent with a 1-D grid search per interval
//   (control vector parameterisation, [1] §I).

// ── Phase 1: Energy-based swing-up (Åström & Furuta, 2000) ────
//
// The control law pumps energy into the pendulum by exploiting the
// relationship dE/dt ≈ −m·α·cos(θ)·θ̇·p̈. Since p̈ ∝ u, applying
// u = k · (E − E_target) · cos(θ) · θ̇ ensures:
//   - Energy is added when E < E_target
//   - Energy is removed when E > E_target
//   - The force direction reverses each half-swing

// Position centering gains for cart-pole swing-up.
// These keep the cart near center during energy pumping, preventing
// wall collisions that dissipate energy. The gains are small enough
// not to interfere significantly with the energy control.
static constexpr double CENTERING_KP = 1.0;   // position gain (N/m)
static constexpr double CENTERING_KD = 0.5;   // velocity damping (N·s/m)

inline double energy_swingup(
    const Vec4& x,
    const DerivedParams& p,
    double k_swing)
{
    const double pos       = x[0];
    const double vel       = x[1];
    const double theta     = x[2];
    const double theta_dot = x[3];

    const double E = 0.5 * p.I * theta_dot * theta_dot
                   + p.m * GRAVITY * p.alpha * std::cos(theta);
    const double E_target = p.m * GRAVITY * p.alpha;
    const double E_err = E - E_target;

    // Both types use the same proportional energy control law.
    // This ensures k_swing has uniform effect regardless of type.
    double u = k_swing * E_err * std::cos(theta) * theta_dot;

    if (p.type == CART_POLE) {
        // Position centering prevents the cart from hitting the walls.
        u -= CENTERING_KP * pos + CENTERING_KD * vel;
    }

    return std::clamp(u, -MAX_FORCE, MAX_FORCE);
}

// ── MPC utilities (not used in active control loop) ──────────

struct MpcState {
    std::array<double, MPC_CTRL_INTERVALS> u_plan;
    bool initialised;

    MpcState() : initialised(false) { u_plan.fill(0.0); }
};

// Simulate forward and compute quadratic state cost.
// Full MPC implementation for reference and testing — not currently
// used in the active control loop (energy swing-up is preferred).
//
// Cost = Σ_k [ x_k^T Q x_k + R u_k² ] + W · x_N^T Q x_N
inline double mpc_cost(
    const Vec4& x0,
    const std::array<double, MPC_CTRL_INTERVALS>& u_ctrl,
    const DerivedParams& p,
    const Mat4& Q,
    double R)
{
    Vec4 x = x0;
    double cost = 0.0;
    const int steps_per_interval = MPC_HORIZON / MPC_CTRL_INTERVALS;

    for (int k = 0; k < MPC_HORIZON; ++k) {
        int ci = k / steps_per_interval;
        if (ci >= MPC_CTRL_INTERVALS) ci = MPC_CTRL_INTERVALS - 1;
        const double u = u_ctrl[ci];

        x = rk4_step(x, u, MPC_DT, p);

        Vec4 xw = x;
        xw[2] = wrap_angle(xw[2]);

        cost += (xw.transpose() * Q * xw).value() + R * u * u;
    }

    // Terminal cost
    Vec4 xf = x;
    xf[2] = wrap_angle(xf[2]);
    cost += MPC_TERMINAL_WEIGHT * (xf.transpose() * Q * xf).value();

    return cost;
}

// Compute one MPC control action via coordinate descent.
inline double mpc_control(
    const Vec4& state,
    const DerivedParams& p,
    const Mat4& Q,
    double R,
    MpcState& mpc)
{
    if (!mpc.initialised) {
        mpc.u_plan.fill(0.0);
        mpc.initialised = true;
    }

    // Warm start: shift the plan left by one interval so the
    // optimiser starts close to the previous solution.
    for (int i = 0; i < MPC_CTRL_INTERVALS - 1; ++i) {
        mpc.u_plan[i] = mpc.u_plan[i + 1];
    }
    mpc.u_plan[MPC_CTRL_INTERVALS - 1] = 0.0;

    // Coordinate descent: optimise each control interval independently
    // using a 1-D grid search. Repeat for MPC_ITERATIONS passes.
    for (int iter = 0; iter < MPC_ITERATIONS; ++iter) {
        for (int j = 0; j < MPC_CTRL_INTERVALS; ++j) {
            double best_u    = mpc.u_plan[j];
            double best_cost = mpc_cost(state, mpc.u_plan, p, Q, R);

            for (int s = 0; s < MPC_GRID_SAMPLES; ++s) {
                const double trial_u = -MAX_FORCE
                    + (2.0 * MAX_FORCE * s) / (MPC_GRID_SAMPLES - 1);

                mpc.u_plan[j] = trial_u;
                const double c = mpc_cost(state, mpc.u_plan, p, Q, R);

                if (c < best_cost) {
                    best_cost = c;
                    best_u    = trial_u;
                }
            }
            mpc.u_plan[j] = best_u;
        }
    }

    return std::clamp(mpc.u_plan[0], -MAX_FORCE, MAX_FORCE);
}

// ================================================================
// LQR Balancing Controller
// ================================================================
//
// Linearises the dynamics about the upright equilibrium (θ = 0)
// and solves the continuous algebraic Riccati equation (CARE) via
// eigendecomposition of the Hamiltonian matrix.
//
// The gain K is then K = R⁻¹ B^T P,  and the control law is
// u = −K x,  clamped to [−U_max, U_max].

struct LqrGain {
    double K[4];
    bool   valid;

    LqrGain() : valid(false) { K[0] = K[1] = K[2] = K[3] = 0.0; }
};

// Linearise cart-pole about θ = 0.
// Returns (A, B) for ẋ = Ax + Bu.
inline std::pair<Mat4, Vec4> linearise_cart_pole(const DerivedParams& p) {
    const double det0 = (p.M + p.m) * p.I
                      - p.m * p.m * p.alpha * p.alpha;

    Mat4 A = Mat4::Zero();
    A(0, 1) = 1.0;
    A(1, 1) = -TRACK_FRICTION * p.I / det0;
    A(1, 2) = -p.m * p.m * GRAVITY * p.alpha * p.alpha / det0;
    A(2, 3) = 1.0;
    A(3, 1) =  TRACK_FRICTION * p.m * p.alpha / det0;
    A(3, 2) = (p.M + p.m) * p.m * GRAVITY * p.alpha / det0;

    Vec4 B = Vec4::Zero();
    B(1) =  p.I / det0;
    B(3) = -p.m * p.alpha / det0;

    return {A, B};
}

// Linearise Furuta about θ = 0.
// At θ = 0:  sin(θ) → θ,  cos(θ) → 1,  sin²(θ) → 0.
inline std::pair<Mat4, Vec4> linearise_furuta(const DerivedParams& p) {
    const double m11  = p.J_arm + p.m * p.L_arm * p.L_arm;
    const double m12  = p.m * p.L_arm * p.alpha;
    const double m22  = p.I;
    const double det0 = m11 * m22 - m12 * m12;

    Mat4 A = Mat4::Zero();
    A(0, 1) = 1.0;
    A(1, 1) = -TRACK_FRICTION * m22 / det0;
    A(1, 2) = -m12 * p.m * GRAVITY * p.alpha / det0;
    A(1, 3) =  JOINT_DAMPING * m12 / det0;
    A(2, 3) = 1.0;
    A(3, 1) =  TRACK_FRICTION * m12 / det0;
    A(3, 2) =  m11 * p.m * GRAVITY * p.alpha / det0;
    A(3, 3) = -JOINT_DAMPING * m11 / det0;

    Vec4 B = Vec4::Zero();
    B(1) =  m22 / det0;
    B(3) = -m12 / det0;

    return {A, B};
}

inline std::pair<Mat4, Vec4> linearise(const DerivedParams& p) {
    return (p.type == FURUTA)
        ? linearise_furuta(p)
        : linearise_cart_pole(p);
}

// Solve CARE via Hamiltonian eigendecomposition.
//
// The Hamiltonian matrix is:
//
//   H = [ A      −B R⁻¹ B^T ]
//       [ −Q     −A^T        ]
//
// Its 8 eigenvalues come in ±λ pairs. We select the 4 eigenvectors
// with Re(λ) < 0 (stable subspace), stack them as [V₁; V₂], and
// compute P = Re(V₂ V₁⁻¹).
inline LqrGain solve_lqr(const DerivedParams& p, const Mat4& Q, double R) {
    LqrGain result;
    result.valid = false;

    auto [A, B] = linearise(p);

    const double det0 = (p.type == FURUTA)
        ? (p.J_arm + p.m * p.L_arm * p.L_arm) * p.I
          - (p.m * p.L_arm * p.alpha) * (p.m * p.L_arm * p.alpha)
        : (p.M + p.m) * p.I - p.m * p.m * p.alpha * p.alpha;

    if (std::abs(det0) < 1e-10) return result;

    const Mat4 BRBt = (B * B.transpose()) / R;

    // 8×8 Hamiltonian
    Eigen::Matrix<double, 8, 8> H = Eigen::Matrix<double, 8, 8>::Zero();
    H.topLeftCorner<4, 4>()     =  A;
    H.topRightCorner<4, 4>()    = -BRBt;
    H.bottomLeftCorner<4, 4>()  = -Q;
    H.bottomRightCorner<4, 4>() = -A.transpose();

    Eigen::EigenSolver<Eigen::Matrix<double, 8, 8>> es(H, true);
    if (es.info() != Eigen::Success) return result;

    // Collect stable eigenvalue indices (Re(λ) < 0)
    std::vector<int> stable;
    stable.reserve(4);
    for (int i = 0; i < 8; ++i) {
        if (es.eigenvalues()[i].real() < -1e-8)
            stable.push_back(i);
    }
    if (static_cast<int>(stable.size()) != 4) return result;

    // Partition eigenvectors into V₁ (upper) and V₂ (lower)
    Eigen::Matrix<std::complex<double>, 4, 4> V1, V2;
    for (int j = 0; j < 4; ++j) {
        const auto& col = es.eigenvectors().col(stable[j]);
        V1.col(j) = col.head<4>();
        V2.col(j) = col.tail<4>();
    }

    // P = Re(V₂ V₁⁻¹), symmetrised
    const Mat4 P_raw = (V2 * V1.inverse()).real();
    const Mat4 P     = (P_raw + P_raw.transpose()) * 0.5;

    // K = R⁻¹ B^T P
    const Vec4 K_vec = (B.transpose() * P) / R;
    for (int i = 0; i < 4; ++i) result.K[i] = K_vec[i];

    result.valid = true;
    return result;
}

// ================================================================
// Simulation Class
// ================================================================

class Simulation {
public:
    Simulation()
        : M_(1.0), m_(0.3), l_(0.5)
        , q1_(10.0), q2_(1.0), q3_(100.0), q4_(10.0), r_(0.1)
        , k_swing_(15.0)
        , pend_type_(CART_POLE)
        , mode_(0), last_u_(0.0), last_energy_(0.0)
    {
        derived_ = make_derived(M_, m_, l_, pend_type_);
        lqr_ = solve_lqr(derived_, make_Q(), r_);
        reset();
    }

    // Advance physics by dt seconds. Computes one control action,
    // then integrates forward with RK4.
    void step(double dt) {
        Vec4 x(x_[0], x_[1], x_[2], x_[3]);

        const double u = compute_control(x);
        last_u_ = u;

        // RK4 integration
        x = rk4_step(x, u, dt, derived_);

        // Wrap θ to (−π, π]
        x[2] = wrap_angle(x[2]);

        if (pend_type_ == CART_POLE) {
            // Soft wall bounce
            if (std::abs(x[0]) > WALL_POSITION) {
                x[0] = std::copysign(WALL_POSITION, x[0]);
                x[1] *= -WALL_RESTITUTION;
            }
        } else {
            // Furuta: wrap arm angle φ
            x[0] = wrap_angle(x[0]);
        }

        for (int i = 0; i < 4; ++i) x_[i] = x[i];
    }

    // Update all tunable parameters. Does NOT re-solve the CARE.
    // Call solveLqr() separately (e.g. on slider release).
    void setParams(double M, double m, double l,
                   double q1, double q2, double q3, double q4,
                   double r, double k_swing)
    {
        M_ = M; m_ = m; l_ = l;
        q1_ = q1; q2_ = q2; q3_ = q3; q4_ = q4;
        r_ = r; k_swing_ = k_swing;
        derived_ = make_derived(M_, m_, l_, pend_type_);
    }

    // Re-solve the continuous algebraic Riccati equation with current
    // parameters. Separated from setParams so the frontend can call
    // this only when sliders are released, avoiding unnecessary
    // recomputation during dragging.
    void solveLqr() {
        lqr_ = solve_lqr(derived_, make_Q(), r_);
    }

    void setPendulumType(int type) {
        pend_type_ = (type == 1) ? FURUTA : CART_POLE;
        derived_ = make_derived(M_, m_, l_, pend_type_);
        lqr_ = solve_lqr(derived_, make_Q(), r_);
        mpc_.initialised = false;
    }

    int  getPendulumType() const { return static_cast<int>(pend_type_); }
    bool isLqrValid()      const { return lqr_.valid; }

    void poke(double delta_theta_dot) { x_[3] += delta_theta_dot; }

    void reset() {
        x_[0] = 0.0;
        x_[1] = 0.0;
        x_[2] = M_PI - 0.05;  // near hanging
        x_[3] = 1.5;           // initial push to seed swing-up
        mode_ = 0;
        last_u_ = 0.0;
        mpc_.initialised = false;
    }

    // State accessors (for test harness and Emscripten)
    double getP()        const { return x_[0]; }
    double getPDot()     const { return x_[1]; }
    double getTheta()    const { return x_[2]; }
    double getThetaDot() const { return x_[3]; }
    double getU()        const { return last_u_; }
    int    getMode()     const { return mode_; }
    double getEnergy()   const { return last_energy_; }

private:
    // Tunable parameters
    double M_, m_, l_;
    double q1_, q2_, q3_, q4_, r_;
    double k_swing_;

    // Derived
    DerivedParams derived_;
    PendulumType  pend_type_;

    // Controller state
    LqrGain  lqr_;
    MpcState mpc_;
    int      mode_;

    // Diagnostics
    double last_u_;
    double last_energy_;

    // State: [p/φ, ṗ/φ̇, θ, θ̇]
    double x_[4];

    Mat4 make_Q() const {
        Mat4 Q = Mat4::Zero();
        Q(0, 0) = q1_;
        Q(1, 1) = q2_;
        Q(2, 2) = q3_;
        Q(3, 3) = q4_;
        return Q;
    }

    // Control architecture (see System Architecture.drawio.svg):
    //
    //   |θ| ≥ 20°  →  Energy-based swing-up (Åström & Furuta, 2000)
    //   |θ| < 20°  →  LQR linear balancing (CARE via Hamiltonian)
    //
    double compute_control(const Vec4& x) {
        const double theta     = x[2];
        const double theta_dot = x[3];

        // Diagnostics: pendulum mechanical energy
        last_energy_ = 0.5 * derived_.I * theta_dot * theta_dot
                      + derived_.m * GRAVITY * derived_.alpha * std::cos(theta);

        if (lqr_.valid && std::abs(theta) < LQR_THRESHOLD) {
            // ── LQR balancing ──
            mode_ = 1;
            double u = 0.0;
            for (int i = 0; i < 4; ++i) u -= lqr_.K[i] * x[i];
            return std::clamp(u, -MAX_FORCE, MAX_FORCE);
        } else {
            // ── Energy-based swing-up ──
            mode_ = 0;
            return energy_swingup(x, derived_, k_swing_);
        }
    }
};
