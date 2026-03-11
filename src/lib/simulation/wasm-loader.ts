import type { SimState, SimParams } from '$lib/types';

export interface SimulationInstance {
  step(dt: number): void;
  setParams(
    M: number, m: number, l: number,
    q1: number, q2: number, q3: number, q4: number,
    r: number, k_swing: number
  ): void;
  solveLqr(): void;
  setPendulumType(type: number): void;
  getPendulumType(): number;
  poke(delta_theta_dot: number): void;
  reset(): void;
  getState(): SimState;
  isLqrValid(): boolean;
}

/** Load the Emscripten-compiled C++ simulation module via <script> tag. */
async function loadSimFactory(): Promise<{ new (): SimulationInstance }> {
  await new Promise<void>((resolve, reject) => {
    if ((globalThis as Record<string, unknown>).SimFactory) {
      resolve();
      return;
    }
    const script = document.createElement('script');
    script.src = '/wasm/simulation.js';
    script.onload = () => resolve();
    script.onerror = () => reject(new Error('Failed to load /wasm/simulation.js'));
    document.head.appendChild(script);
  });

  const factory = (globalThis as Record<string, unknown>).SimFactory as
    (opts?: Record<string, unknown>) => Promise<Record<string, unknown>>;
  const Module = await factory();
  return Module.Simulation as { new (): SimulationInstance };
}

export async function createSimulation(): Promise<SimulationInstance> {
  const SimClass = await loadSimFactory();
  return new SimClass();
}

export function applyParams(sim: SimulationInstance, p: SimParams): void {
  sim.setParams(p.M, p.m, p.l, p.q1, p.q2, p.q3, p.q4, p.r, p.k_swing);
}
