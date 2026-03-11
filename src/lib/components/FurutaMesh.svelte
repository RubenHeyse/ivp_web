<script lang="ts">
  import { lightMode } from '$lib/stores/sim';
  import type { SimState } from '$lib/types';
  import { T } from '@threlte/core';
  import { spring } from 'svelte/motion';

  export let state: SimState;
  export let pendulumLength: number;

  // State mapping: p = arm angle (phi), theta = pendulum angle from upright
  $: armAngle = state.p;        // phi — horizontal arm rotation
  $: theta    = state.theta;    // pendulum angle from upright
  $: isLQR    = state.mode === 1;

  // Smooth emissive intensity transition on mode switch
  const emissive = spring(0.0, { stiffness: 0.08, damping: 0.85 });
  $: emissive.set(isLQR ? 2.0 : 0.0);

  // ── Base / pedestal ──────────────────────────────────────────
  const BASE_RADIUS    = 0.18;
  const BASE_HEIGHT    = 0.06;
  const BASE_SEGMENTS  = 32;

  const PEDESTAL_RADIUS  = 0.08;
  const PEDESTAL_HEIGHT  = 0.6;
  const PEDESTAL_SEGMENTS = 24;

  // ── Motor housing ────────────────────────────────────────────
  const MOTOR_RADIUS   = 0.1;
  const MOTOR_HEIGHT   = 0.12;
  const MOTOR_SEGMENTS = 24;

  // ── Arm ──────────────────────────────────────────────────────
  const ARM_LENGTH     = 0.5;   // matches L_arm_ in C++
  const ARM_RADIUS     = 0.02;
  const ARM_SEGMENTS   = 12;

  // ── Pendulum ─────────────────────────────────────────────────
  const POLE_RADIUS    = 0.024;
  const POLE_SEGMENTS  = 12;
  const BOB_RADIUS     = 0.075;
  const BOB_SEGMENTS   = 24;

  // ── Joint / pivot ────────────────────────────────────────────
  const JOINT_RADIUS   = 0.035;
  const JOINT_SEGMENTS = 16;

  // ── Derived positions ────────────────────────────────────────
  const motorTop = BASE_HEIGHT + PEDESTAL_HEIGHT + MOTOR_HEIGHT;

  // Colours
  $: baseColor     = $lightMode ? '#a1a1aa' : '#3f3f46';
  $: pedestalColor = $lightMode ? '#71717a' : '#52525b';
  $: motorColor    = $lightMode ? '#4a4a4f' : '#27272a';
</script>

<!-- Base plate -->
<T.Mesh position={[0, BASE_HEIGHT / 2, 0]}>
  <T.CylinderGeometry args={[BASE_RADIUS, BASE_RADIUS * 1.1, BASE_HEIGHT, BASE_SEGMENTS]} />
  <T.MeshStandardMaterial color={baseColor} roughness={0.5} metalness={0.6} />
</T.Mesh>

<!-- Pedestal column -->
<T.Mesh position={[0, BASE_HEIGHT + PEDESTAL_HEIGHT / 2, 0]} castShadow>
  <T.CylinderGeometry args={[PEDESTAL_RADIUS, PEDESTAL_RADIUS, PEDESTAL_HEIGHT, PEDESTAL_SEGMENTS]} />
  <T.MeshStandardMaterial color={pedestalColor} roughness={0.4} metalness={0.7} />
</T.Mesh>

<!-- Motor housing -->
<T.Mesh position={[0, BASE_HEIGHT + PEDESTAL_HEIGHT + MOTOR_HEIGHT / 2, 0]} castShadow>
  <T.CylinderGeometry args={[MOTOR_RADIUS, MOTOR_RADIUS, MOTOR_HEIGHT, MOTOR_SEGMENTS]} />
  <T.MeshStandardMaterial color={motorColor} roughness={0.3} metalness={0.8} />
</T.Mesh>

<!-- Motor top cap (indicator ring) -->
<T.Mesh position={[0, motorTop + 0.005, 0]} rotation.x={-Math.PI / 2}>
  <T.RingGeometry args={[MOTOR_RADIUS * 0.5, MOTOR_RADIUS * 0.85, MOTOR_SEGMENTS]} />
  <T.MeshStandardMaterial color="#f97316" emissive="#f97316" emissiveIntensity={0.3} />
</T.Mesh>

<!-- Rotating group: arm rotates around Y axis at motor top -->
<T.Group position={[0, motorTop, 0]} rotation.y={armAngle}>

  <!-- Motor shaft pivot -->
  <T.Mesh position={[0, 0, 0]}>
    <T.SphereGeometry args={[JOINT_RADIUS, JOINT_SEGMENTS, JOINT_SEGMENTS]} />
    <T.MeshStandardMaterial color="#71717a" metalness={0.9} roughness={0.2} />
  </T.Mesh>

  <!-- Horizontal arm -->
  <T.Mesh position={[ARM_LENGTH / 2, 0, 0]} rotation.z={-Math.PI / 2} castShadow>
    <T.CylinderGeometry args={[ARM_RADIUS, ARM_RADIUS, ARM_LENGTH, ARM_SEGMENTS]} />
    <T.MeshStandardMaterial color="#a1a1aa" roughness={0.4} metalness={0.6} />
  </T.Mesh>

  <!-- Elbow joint at end of arm -->
  <T.Group position={[ARM_LENGTH, 0, 0]}>
    <!-- Elbow pivot -->
    <T.Mesh>
      <T.SphereGeometry args={[JOINT_RADIUS, JOINT_SEGMENTS, JOINT_SEGMENTS]} />
      <T.MeshStandardMaterial color="#71717a" metalness={0.9} roughness={0.2} />
    </T.Mesh>

    <!-- Pendulum swings in the vertical plane perpendicular to the arm -->
    <!-- theta=0 → upright, rotates around the X axis (tangent to arm circle) -->
    <T.Group rotation.x={theta}>
      <!-- Pole -->
      <T.Mesh position={[0, pendulumLength / 2, 0]} castShadow>
        <T.CylinderGeometry args={[POLE_RADIUS, POLE_RADIUS, pendulumLength, POLE_SEGMENTS]} />
        <T.MeshStandardMaterial
          color="#f97316"
          emissive="#f97316"
          emissiveIntensity={$emissive}
          roughness={0.4}
          metalness={0.6}
        />
      </T.Mesh>

      <!-- Bob -->
      <T.Mesh position={[0, pendulumLength, 0]} castShadow>
        <T.SphereGeometry args={[BOB_RADIUS, BOB_SEGMENTS, BOB_SEGMENTS]} />
        <T.MeshStandardMaterial color="#e4e4e7" roughness={0.25} metalness={0.75} />
      </T.Mesh>
    </T.Group>
  </T.Group>
</T.Group>
