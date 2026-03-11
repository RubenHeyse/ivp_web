# Simulation Walkthrough: Inverted Pendulum System

## Assumptions

1. **Rigid body**: The pendulum is a uniform rigid rod of length $l$ and mass $m$, with no deformation.
2. **Planar motion**: All motion is constrained to a single plane (vertical for cart-pole, horizontal for Furuta).
3. **Ball-bearing friction**: Viscous friction at the track/pivot models loaded ball-bearing guides. Track friction $b_p = 0.05 \text{ N·s/m}$ (linear viscous), joint damping $b_\theta = 0.01 \text{ N·m·s/rad}$ (rotational viscous). These values are in the loaded operating range for recirculating ball-bearing linear guides (e.g. THK SHS, HIWIN HG series) and preloaded angular-contact bearings.
4. **Point-mass cart**: The cart has mass $M$ and zero spatial extent; it translates horizontally only.
5. **Uniform gravitational field**: $g = 9.81 \text{ m/s}^2$, acting vertically downward, constant over the workspace.
6. **Uniform rod mass distribution**: The centre of mass lies at $\alpha = l/2$ from the pivot, and the moment of inertia about the pivot is $I = \frac{1}{3}ml^2$.
7. **Single scalar control input**: A horizontal force $u$ applied directly to the cart (or torque to the Furuta arm), bounded by $|u| \leq U_{\max} = 50 \text{ N}$.
8. **Angle convention**: $\theta = 0$ is the upright (inverted) equilibrium; $\theta = \pi$ is the natural hanging position.
9. **Small-angle linearisation validity**: The LQR controller is designed around $\theta = 0$ and is only engaged when $|\theta| < 20°$.
10. **Continuous control**: The controller output is computed once per integration timestep and held constant throughout that step (zero-order hold).

---

## 1. System Definition

### 1.1 Cart-Pole

Consider a cart of mass $M$ free to translate horizontally along a rail. A uniform rigid rod of mass $m$ and length $l$ is attached to the cart by a pivot. A horizontal force $u$ is applied to the cart.

The generalised coordinates are:

- $p$: horizontal position of the cart
- $\theta$: angle of the rod measured from the vertical upright position (counterclockwise positive)

### 1.2 Furuta (Rotary) Pendulum

A horizontal arm of length $L_{\text{arm}}$ and mass $M$ is driven by a motor at its base. A pendulum rod of mass $m$ and length $l$ hangs from the arm tip. The motor applies torque $\tau$ to the arm.

The generalised coordinates are:

- $\phi$: arm angle (horizontal rotation)
- $\theta$: pendulum angle from upright

Both configurations share the state vector:

$$
\mathbf{x} = \begin{bmatrix} p \\ \dot{p} \\ \theta \\ \dot{\theta} \end{bmatrix}
$$

where $p$ is cart position (cart-pole) or arm angle $\phi$ (Furuta).

---

## 2. Deriving the Equations of Motion via the Lagrangian

### 2.1 Kinetic Energy (Cart-Pole)

**Cart kinetic energy:**

$$
T_{\text{cart}} = \frac{1}{2} M \dot{p}^2
$$

**Rod kinetic energy** (using the parallel axis theorem about the pivot, which is at the cart):

The position of the rod's centre of mass (at distance $\alpha = l/2$ from the pivot) is:

$$
x_{\text{com}} = p + \alpha \sin\theta, \qquad y_{\text{com}} = \alpha \cos\theta
$$

Its velocity components are:

$$
\dot{x}_{\text{com}} = \dot{p} + \alpha \dot{\theta} \cos\theta, \qquad \dot{y}_{\text{com}} = -\alpha \dot{\theta} \sin\theta
$$

The translational kinetic energy of the rod's centre of mass is:

$$
T_{\text{rod,trans}} = \frac{1}{2} m \left( \dot{x}_{\text{com}}^2 + \dot{y}_{\text{com}}^2 \right)
$$

Expanding:

$$
\dot{x}_{\text{com}}^2 + \dot{y}_{\text{com}}^2 = \dot{p}^2 + 2\alpha \dot{p}\dot{\theta}\cos\theta + \alpha^2\dot{\theta}^2\cos^2\theta + \alpha^2\dot{\theta}^2\sin^2\theta
$$

$$
= \dot{p}^2 + 2\alpha \dot{p}\dot{\theta}\cos\theta + \alpha^2\dot{\theta}^2
$$

The rotational kinetic energy about the centre of mass is:

$$
T_{\text{rod,rot}} = \frac{1}{2} I_{\text{com}} \dot{\theta}^2 = \frac{1}{2} \left(\frac{1}{12}ml^2\right) \dot{\theta}^2
$$

Alternatively, we can express the total rod kinetic energy using the moment of inertia about the pivot:

$$
I = I_{\text{com}} + m\alpha^2 = \frac{1}{12}ml^2 + m\left(\frac{l}{2}\right)^2 = \frac{1}{12}ml^2 + \frac{1}{4}ml^2 = \frac{1}{3}ml^2
$$

Therefore the total kinetic energy is:

$$
T = \frac{1}{2}M\dot{p}^2 + \frac{1}{2}m\dot{p}^2 + m\alpha\dot{p}\dot{\theta}\cos\theta + \frac{1}{2}I\dot{\theta}^2
$$

$$
T = \frac{1}{2}(M + m)\dot{p}^2 + m\alpha\dot{p}\dot{\theta}\cos\theta + \frac{1}{2}I\dot{\theta}^2
$$

### 2.2 Potential Energy

With $\theta = 0$ (upright) as the reference:

$$
V = m g \alpha \cos\theta
$$

Note: when $\theta = 0$, $V = mg\alpha$ (maximum potential energy); when $\theta = \pi$, $V = -mg\alpha$ (minimum). This is consistent with the upright position being the unstable equilibrium.

### 2.3 The Lagrangian

$$
\mathcal{L} = T - V = \frac{1}{2}(M+m)\dot{p}^2 + m\alpha\dot{p}\dot{\theta}\cos\theta + \frac{1}{2}I\dot{\theta}^2 - mg\alpha\cos\theta
$$

### 2.4 Euler-Lagrange Equations

The Euler-Lagrange equation for a generalised coordinate $q_i$ with a generalised force $Q_i$ is:

$$
\frac{d}{dt}\frac{\partial \mathcal{L}}{\partial \dot{q}_i} - \frac{\partial \mathcal{L}}{\partial q_i} = Q_i
$$

**For $q_1 = p$ (generalised force $Q_p = u - b_p \dot{p}$, including track friction):**

$$
\frac{\partial \mathcal{L}}{\partial \dot{p}} = (M+m)\dot{p} + m\alpha\dot{\theta}\cos\theta
$$

$$
\frac{d}{dt}\frac{\partial \mathcal{L}}{\partial \dot{p}} = (M+m)\ddot{p} + m\alpha\ddot{\theta}\cos\theta - m\alpha\dot{\theta}^2\sin\theta
$$

$$
\frac{\partial \mathcal{L}}{\partial p} = 0
$$

Therefore:

$$
(M+m)\ddot{p} + m\alpha\ddot{\theta}\cos\theta - m\alpha\dot{\theta}^2\sin\theta = u - b_p \dot{p}
$$

Rearranging:

$$
(M+m)\ddot{p} + m\alpha\cos\theta\;\ddot{\theta} = u - b_p \dot{p} + m\alpha\sin\theta\;\dot{\theta}^2 \tag{1}
$$

**For $q_2 = \theta$ (generalised force $Q_\theta = -b_\theta\dot{\theta}$, viscous damping):**

$$
\frac{\partial \mathcal{L}}{\partial \dot{\theta}} = m\alpha\dot{p}\cos\theta + I\dot{\theta}
$$

$$
\frac{d}{dt}\frac{\partial \mathcal{L}}{\partial \dot{\theta}} = m\alpha\ddot{p}\cos\theta - m\alpha\dot{p}\dot{\theta}\sin\theta + I\ddot{\theta}
$$

$$
\frac{\partial \mathcal{L}}{\partial \theta} = -m\alpha\dot{p}\dot{\theta}\sin\theta + mg\alpha\sin\theta
$$

Therefore:

$$
m\alpha\ddot{p}\cos\theta - m\alpha\dot{p}\dot{\theta}\sin\theta + I\ddot{\theta} - \left(-m\alpha\dot{p}\dot{\theta}\sin\theta + mg\alpha\sin\theta\right) = -b_\theta\dot{\theta}
$$

The $-m\alpha\dot{p}\dot{\theta}\sin\theta$ terms cancel:

$$
m\alpha\cos\theta\;\ddot{p} + I\;\ddot{\theta} = mg\alpha\sin\theta - b_\theta\dot{\theta} \tag{2}
$$

### 2.5 Matrix Form

Equations (1) and (2) can be written as:

$$
\begin{bmatrix} M+m & m\alpha\cos\theta \\ m\alpha\cos\theta & I \end{bmatrix} \begin{bmatrix} \ddot{p} \\ \ddot{\theta} \end{bmatrix} = \begin{bmatrix} u - b_p \dot{p} + m\alpha\sin\theta\;\dot{\theta}^2 \\ mg\alpha\sin\theta - b_\theta\dot{\theta} \end{bmatrix}
$$

This is the mass-matrix equation implemented in the `cart_pole_dynamics()` function in `simulation.h`.

### 2.6 Solving for Accelerations (Cramer's Rule)

The determinant of the mass matrix is:

$$
\Delta = (M+m)I - m^2\alpha^2\cos^2\theta
$$

Let:

$$
\text{rhs}_p = u - b_p \dot{p} + m\alpha\sin\theta\;\dot{\theta}^2, \qquad \text{rhs}_\theta = mg\alpha\sin\theta - b_\theta\dot{\theta}
$$

By Cramer's rule:

$$
\ddot{p} = \frac{I \cdot \text{rhs}_p - m\alpha\cos\theta \cdot \text{rhs}_\theta}{\Delta}
$$

$$
\ddot{\theta} = \frac{(M+m) \cdot \text{rhs}_\theta - m\alpha\cos\theta \cdot \text{rhs}_p}{\Delta}
$$

Note that $\Delta > 0$ for all $\theta$ because $(M+m)I > m^2\alpha^2 \geq m^2\alpha^2\cos^2\theta$ (since $I = \frac{1}{3}ml^2 = \frac{4}{3}m\alpha^2$ and $(M+m)\cdot\frac{4}{3}m\alpha^2 > m^2\alpha^2$ when $M > 0$). Thus division is always well-defined.

---

## 3. Numerical Integration (Runge-Kutta 4)

The state evolves according to $\dot{\mathbf{x}} = f(\mathbf{x}, u)$ where:

$$
f(\mathbf{x}, u) = \begin{bmatrix} \dot{p} \\ \ddot{p} \\ \dot{\theta} \\ \ddot{\theta} \end{bmatrix}
$$

The classic fourth-order Runge-Kutta method advances the state by a timestep $\Delta t$:

$$
\mathbf{k}_1 = f(\mathbf{x}_n, u)
$$

$$
\mathbf{k}_2 = f\left(\mathbf{x}_n + \frac{\Delta t}{2}\mathbf{k}_1,\; u\right)
$$

$$
\mathbf{k}_3 = f\left(\mathbf{x}_n + \frac{\Delta t}{2}\mathbf{k}_2,\; u\right)
$$

$$
\mathbf{k}_4 = f\left(\mathbf{x}_n + \Delta t\;\mathbf{k}_3,\; u\right)
$$

$$
\mathbf{x}_{n+1} = \mathbf{x}_n + \frac{\Delta t}{6}\left(\mathbf{k}_1 + 2\mathbf{k}_2 + 2\mathbf{k}_3 + \mathbf{k}_4\right)
$$

This provides $O(\Delta t^4)$ local truncation error, which is sufficient for real-time interactive simulation at typical timesteps ($\Delta t \approx 0.001\text{--}0.01$ s).

The control input $u$ is held constant across the four sub-evaluations (zero-order hold), consistent with Assumption 10.

---

## 4. Control Strategy

The simulation employs a two-phase hybrid control architecture that switches between two modes based on the pendulum angle:

- **Phase 1 — Energy-based swing-up** (Mode 0): Active when $|\theta| \geq 20°$ or LQR gains are invalid
- **Phase 2 — LQR linear balancing** (Mode 1): Active when $|\theta| < 20°$ and valid LQR gains exist

### 4.1 Energy-Based Swing-Up Controller (Mode 0)

**Goal:** Pump energy into the pendulum until its total mechanical energy matches that of the upright equilibrium, at which point the LQR controller takes over.

The total mechanical energy of the pendulum (kinetic + potential, relative to the pivot) is:

$$
E = \frac{1}{2}I\dot{\theta}^2 + mg\alpha\cos\theta
$$

At the upright equilibrium ($\theta = 0$, $\dot{\theta} = 0$):

$$
E_{\text{target}} = mg\alpha
$$

The energy error is $\tilde{E} = E - E_{\text{target}}$.

The swing-up control law (Åström and Furuta, 2000) is:

$$
u = k_{\text{swing}} \cdot \tilde{E} \cdot \cos\theta \cdot \dot{\theta}
$$

**Reasoning from first principles:**

The time derivative of the pendulum energy due to the cart acceleration $\ddot{p}$ is:

$$
\dot{E} = -m\alpha\cos\theta\;\dot{\theta}\;\ddot{p}
$$

(This follows from differentiating $E$ and substituting the equation of motion for $\ddot{\theta}$.)

Since $\ddot{p}$ is roughly proportional to $u$ (for a heavy cart, $\ddot{p} \approx u/(M+m)$), the control law $u \propto \tilde{E} \cdot \cos\theta \cdot \dot{\theta}$ ensures:

- When $E < E_{\text{target}}$ ($\tilde{E} < 0$): the controller adds energy in the direction that increases $E$.
- When $E > E_{\text{target}}$ ($\tilde{E} > 0$): the controller removes energy.
- At equilibrium ($\tilde{E} = 0$): no control effort.

This creates a stable limit cycle that converges the energy to $E_{\text{target}}$, swinging the pendulum higher with each oscillation until it approaches the upright position.

**Position centering (cart-pole only):** During swing-up, the cart can drift towards the track walls. A gentle centering term prevents this:

$$
u_{\text{center}} = -K_p \cdot p - K_d \cdot \dot{p}
$$

with $K_p = 1.0$ N/m and $K_d = 0.5$ N·s/m. This is superimposed on the energy-pumping control without significantly affecting swing-up dynamics.

### 4.2 LQR Balancing Controller (Mode 1)

**Activation condition:** $|\theta| < 20° = \frac{\pi}{9} \text{ rad}$ and a valid LQR gain exists.

Once the pendulum is near the upright position, a Linear Quadratic Regulator (LQR) stabilises it.

#### 4.2.1 Linearisation About the Upright Equilibrium

Setting $\theta \approx 0$ (so $\sin\theta \approx \theta$, $\cos\theta \approx 1$, $\dot{\theta}^2 \approx 0$) in the equations of motion:

$$
\begin{bmatrix} M+m & m\alpha \\ m\alpha & I \end{bmatrix} \begin{bmatrix} \ddot{p} \\ \ddot{\theta} \end{bmatrix} = \begin{bmatrix} u - b_p \dot{p} \\ mg\alpha\theta - b_\theta \dot{\theta} \end{bmatrix}
$$

Define $\Delta_0 = (M+m)I - m^2\alpha^2$ (the determinant at $\theta = 0$). Solving:

$$
\ddot{p} = \frac{I}{\Delta_0} u - \frac{b_p I}{\Delta_0} \dot{p} - \frac{m^2 g \alpha^2}{\Delta_0}\theta
$$

$$
\ddot{\theta} = -\frac{m\alpha}{\Delta_0} u + \frac{b_p m\alpha}{\Delta_0} \dot{p} + \frac{(M+m)mg\alpha}{\Delta_0}\theta
$$

In state-space form $\dot{\mathbf{x}} = A\mathbf{x} + B u$:

$$
A = \begin{bmatrix} 0 & 1 & 0 & 0 \\ 0 & -\frac{b_p I}{\Delta_0} & -\frac{m^2 g \alpha^2}{\Delta_0} & 0 \\ 0 & 0 & 0 & 1 \\ 0 & \frac{b_p m\alpha}{\Delta_0} & \frac{(M+m)mg\alpha}{\Delta_0} & 0 \end{bmatrix}, \qquad B = \begin{bmatrix} 0 \\ \frac{I}{\Delta_0} \\ 0 \\ -\frac{m\alpha}{\Delta_0} \end{bmatrix}
$$

#### 4.2.2 LQR Problem Formulation

The LQR seeks a state-feedback gain $K$ such that the control law $u = -K\mathbf{x}$ minimises the infinite-horizon cost:

$$
J = \int_0^\infty \left( \mathbf{x}^T Q \mathbf{x} + R\, u^2 \right) dt
$$

where $Q = \text{diag}(q_1, q_2, q_3, q_4)$ penalises state deviations and $R = r$ penalises control effort. The default values are:

| Weight  | Variable         | Default | Interpretation                     |
| ------- | ---------------- | ------- | ---------------------------------- |
| $q_1$ | $p$            | 10.0    | Cart position tracking             |
| $q_2$ | $\dot{p}$      | 1.0     | Cart velocity damping              |
| $q_3$ | $\theta$       | 100.0   | Angle deviation (highest priority) |
| $q_4$ | $\dot{\theta}$ | 10.0    | Angular velocity damping           |
| $r$   | $u$            | 0.1     | Control effort (low = aggressive)  |

#### 4.2.3 Solving via the Hamiltonian Eigendecomposition

The optimal gain is $K = R^{-1} B^T P$ where $P$ is the unique positive-definite solution to the Continuous Algebraic Riccati Equation (CARE):

$$
A^T P + P A - P B R^{-1} B^T P + Q = 0
$$

Rather than iterating on this equation directly, the code solves it by eigendecomposition of the $8 \times 8$ Hamiltonian matrix:

$$
H = \begin{bmatrix} A & -BR^{-1}B^T \\ -Q & -A^T \end{bmatrix}
$$

**Key property:** The eigenvalues of $H$ are symmetric about the imaginary axis. If $\lambda$ is an eigenvalue, then so is $-\lambda$. There are exactly 4 eigenvalues with $\text{Re}(\lambda) < 0$ (the stable eigenvalues).

**Procedure:**

1. Compute all 8 eigenvalues and eigenvectors of $H$.
2. Select the 4 eigenvectors corresponding to eigenvalues with $\text{Re}(\lambda) < 0$.
3. Stack these eigenvectors column-wise and partition into upper and lower $4 \times 4$ blocks:

$$
\begin{bmatrix} V_1 \\ V_2 \end{bmatrix} \quad \text{where } V_1, V_2 \in \mathbb{C}^{4 \times 4}
$$

4. The solution to the CARE is:

$$
P = \text{Re}(V_2 V_1^{-1})
$$

5. Symmetrise to remove numerical noise: $P \leftarrow \frac{1}{2}(P + P^T)$.
6. Compute the gain: $K = R^{-1} B^T P$.

The control law is then $u = -K\mathbf{x}$, clamped to $[-U_{\max}, U_{\max}]$.

**CARE recomputation policy:** The CARE is only solved when the user releases a slider (not during dragging), to avoid unnecessary recomputation of the Hamiltonian eigendecomposition while parameters are being adjusted interactively.

---

## 5. Additional Implementation Details

### 5.1 Code Organisation

All physics and control logic lives in `simulation.h` as a header-only library. This allows:

- **WASM compilation** via `simulation.cpp` (Emscripten bindings, guarded by `#ifdef __EMSCRIPTEN__`)
- **Native compilation** for unit tests via `test_simulation.cpp` (compiled with `g++ -std=c++20`)

### 5.2 Angle Wrapping

After each integration step, $\theta$ is wrapped to $(-\pi, \pi]$ via:

$$
\theta \leftarrow \left((\theta + \pi) \bmod 2\pi\right) - \pi
$$

with the additional correction that if the modulus result is non-positive, $2\pi$ is added before subtracting $\pi$. This ensures a continuous angle representation for the controller.

### 5.3 Cart Boundary Conditions

A soft wall is imposed at $|p| = 5$ m. When the cart hits a wall:

- Position is clamped: $p \leftarrow \text{sign}(p) \cdot 5$
- Velocity is reversed and attenuated: $\dot{p} \leftarrow -0.4\,\dot{p}$

This models an inelastic collision with a coefficient of restitution of 0.4.

### 5.4 Initial Conditions

The simulation starts with the pendulum near the hanging-down position:

$$
\mathbf{x}_0 = \begin{bmatrix} 0 \\ 0 \\ \pi - 0.01 \\ 0 \end{bmatrix}
$$

The small offset from $\pi$ breaks the unstable equilibrium symmetry, allowing the energy controller to begin pumping.

### 5.5 Mode Switching

The controller switches from swing-up (Mode 0) to LQR (Mode 1) when $|\theta| < 20°$ and valid LQR gains exist, and back to swing-up when the pendulum deviates beyond this threshold. There is no hysteresis band; the switch is instantaneous. This works in practice because the LQR is designed with sufficient stability margins to handle the transition dynamics.

### 5.6 Furuta Pendulum Dynamics

The Furuta pendulum uses a different mass matrix that accounts for the rotating arm:

$$
\begin{bmatrix} J_{\text{arm}} + mL_{\text{arm}}^2\sin^2\theta & mL_{\text{arm}}\alpha\cos\theta \\ mL_{\text{arm}}\alpha\cos\theta & I \end{bmatrix} \begin{bmatrix} \ddot{\phi} \\ \ddot{\theta} \end{bmatrix}
$$

where $J_{\text{arm}} = \frac{1}{3}ML_{\text{arm}}^2$ is the arm's moment of inertia and $L_{\text{arm}} = 0.5$ m. The Coriolis terms and gravity coupling differ from the cart-pole case but the control architecture (energy swing-up + LQR) is identical.

### 5.7 Friction Model

Both pendulum configurations use viscous (velocity-proportional) friction:

| Parameter | Value | Description |
| --- | --- | --- |
| $b_p$ (track friction) | 0.05 N·s/m | Linear viscous friction on the cart rail |
| $b_\theta$ (joint damping) | 0.01 N·m·s/rad | Rotational viscous friction at the pivot |

These values are consistent with loaded ball-bearing linear guides and angular-contact bearings under typical operating conditions (including preload, dust seals, and dynamic loads). They are 5–20× lower than plain bushings but higher than unloaded catalogue values.
