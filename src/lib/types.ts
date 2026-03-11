export interface SimState {
  p: number;         // cart position (m)
  p_dot: number;     // cart velocity (m/s)
  theta: number;     // pendulum angle from upright (rad)
  theta_dot: number; // angular velocity (rad/s)
  u: number;         // control force (N)
  mode: number;      // 0 = swingup, 1 = LQR
  energy: number;    // pendulum mechanical energy (J)
}

export interface SimParams {
  M: number;       // cart mass (kg)
  m: number;       // pendulum mass (kg)
  l: number;       // pendulum length (m)
  q1: number;      // LQR Q[0,0] — position weight
  q2: number;      // LQR Q[1,1] — velocity weight
  q3: number;      // LQR Q[2,2] — angle weight
  q4: number;      // LQR Q[3,3] — angular velocity weight
  r: number;       // LQR R weight
  k_swing: number; // swingup energy gain
}

export interface Preset {
  id: number;
  name: string;
  params: SimParams;
}

export type PendulumType = 'cart-pole' | 'furuta';
export type LqrSolver = 'schur' | 'eigen';
