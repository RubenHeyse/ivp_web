import type { PendulumType, SimParams, SimState } from '$lib/types';
import { writable } from 'svelte/store';

export const simState = writable<SimState>({
  p: 0,
  p_dot: 0,
  theta: Math.PI - 0.01,
  theta_dot: 0,
  u: 0,
  mode: 0,
  energy: 0
});

export const simParams = writable<SimParams>({
  M: 1.0,
  m: 0.3,
  l: 0.5,
  q1: 10.0,
  q2: 1.0,
  q3: 100.0,
  q4: 10.0,
  r: 0.1,
  k_swing: 15.0
});

export const isRunning = writable(false);
export const wasmReady = writable(false);
export const pendulumType = writable<PendulumType>('cart-pole');
export const lightMode = writable(false);
export const followCart = writable(false);
export const cameraHomeTrigger = writable(0);
export const cameraAngles = writable({ azimuth: 0, polar: Math.PI / 4 });
export const lqrSolver = writable<'schur' | 'eigen'>('eigen');
export const cameraSnapTarget = writable<{ azimuth: number; polar: number } | null>(null);
export const rayTracing = writable(false);
export const controllerMode = writable<'lqr-swingup' | 'lqr-only'>('lqr-swingup');
export const showMainMenu = writable(false);
export const activePresetId = writable<number | null>(null);
