<script lang="ts">
  import { T } from '@threlte/core';
  import { spring } from 'svelte/motion';
  import { lightMode } from '$lib/stores/sim';
  import type { SimState } from '$lib/types';

  export let state: SimState;
  export let pendulumLength: number;

  $: cartX  = state.p;
  $: theta  = state.theta;
  $: isLQR  = state.mode === 1;

  // Smooth emissive intensity transition on mode switch
  const emissive = spring(0.0, { stiffness: 0.08, damping: 0.85 });
  $: emissive.set(isLQR ? 2.0 : 0.0);

  // Cart dimensions (metres) — must match jolt-simulation.ts
  const CART_WIDTH = 0.6;
  const CART_HEIGHT = 0.28;
  const CART_DEPTH = 0.36;

  // Wheel properties (metres)
  const WHEEL_RADIUS = 0.07;
  const WHEEL_THICKNESS = 0.06;
  const WHEEL_Y_OFFSET = 0.04;
  const WHEEL_X_SPREAD = 0.2;
  const WHEEL_SEGMENTS = 20;
  const pivotY = CART_HEIGHT + WHEEL_Y_OFFSET;

  // Pole visual properties
  const POLE_RADIUS = 0.024;
  const POLE_SEGMENTS = 12;
  const BOB_RADIUS = 0.075;
  const BOB_SEGMENTS = 24;
  const PIVOT_PIN_RADIUS = 0.035;
  const PIVOT_PIN_SEGMENTS = 12;

  // Rail geometry
  const RAIL_LENGTH = 12;
  const RAIL_HEIGHT = 0.03;
  const RAIL_DEPTH = 0.12;

  // Bumper geometry
  const BUMPER_WIDTH = 0.06;
  const BUMPER_HEIGHT = 0.14;
  const BUMPER_DEPTH = 0.2;
  const BUMPER_GLOW = 3;

  // Rail: silver in dark mode, dark gray in light mode
  $: railColor = $lightMode ? '#4a4a4f' : '#c0c0c0';
  // Cart: lighter gray in light mode
  $: cartColor = $lightMode ? '#a1a1aa' : '#3f3f46';
  $: bumperColor = $lightMode ? '#ff2626' : "#ef4444";

  // Rail limits — bumper animation using spring easing
  const RAIL_HALF = 5.5;
  const LIMIT_ZONE = 1.2;

  const leftBumper  = spring(0.0, { stiffness: 0.25, damping: 0.5 });
  const rightBumper = spring(0.0, { stiffness: 0.25, damping: 0.5 });

  $: {
    const distLeft  = cartX - (-RAIL_HALF);
    const distRight = RAIL_HALF - cartX;
    leftBumper.set(distLeft  < LIMIT_ZONE ? 1 - distLeft  / LIMIT_ZONE : 0);
    rightBumper.set(distRight < LIMIT_ZONE ? 1 - distRight / LIMIT_ZONE : 0);
  }
</script>

<!-- Rail -->
<T.Mesh position={[0, WHEEL_Y_OFFSET, 0]}>
  <T.BoxGeometry args={[RAIL_LENGTH, RAIL_HEIGHT, RAIL_DEPTH]} />
  <T.MeshStandardMaterial color={railColor} roughness={0.5} metalness={0.6} />
</T.Mesh>

<!-- Left rail end-stop -->
<T.Mesh position={[-RAIL_HALF, WHEEL_Y_OFFSET + BUMPER_HEIGHT / 2, 0]}>
  <T.BoxGeometry args={[BUMPER_WIDTH, BUMPER_HEIGHT, BUMPER_DEPTH]} />
  <T.MeshStandardMaterial
    color={bumperColor}
    emissive={bumperColor}
    emissiveIntensity={$leftBumper * BUMPER_GLOW}
    roughness={0.4}
    metalness={0.5}
  />
</T.Mesh>

<!-- Right rail end-stop -->
<T.Mesh position={[RAIL_HALF, WHEEL_Y_OFFSET + BUMPER_HEIGHT / 2, 0]}>
  <T.BoxGeometry args={[BUMPER_WIDTH, BUMPER_HEIGHT, BUMPER_DEPTH]} />
  <T.MeshStandardMaterial
    color={bumperColor}
    emissive={bumperColor}
    emissiveIntensity={$rightBumper * BUMPER_GLOW}
    roughness={0.4}
    metalness={0.5}
  />
</T.Mesh>

<!-- Cart body -->
<T.Mesh position={[cartX, CART_HEIGHT / 2 + WHEEL_Y_OFFSET, 0]} castShadow>
  <T.BoxGeometry args={[CART_WIDTH, CART_HEIGHT, CART_DEPTH]} />
  <T.MeshStandardMaterial color={cartColor} roughness={0.6} metalness={0.3} />
</T.Mesh>

<!-- Wheels — four corners -->
{#each [-WHEEL_X_SPREAD, WHEEL_X_SPREAD] as wx}
  {#each [-CART_DEPTH / 2 - WHEEL_THICKNESS / 2, CART_DEPTH / 2 + WHEEL_THICKNESS / 2] as wz}
    <T.Mesh position={[cartX + wx, WHEEL_Y_OFFSET, wz]} rotation.x={Math.PI / 2}>
      <T.CylinderGeometry args={[WHEEL_RADIUS, WHEEL_RADIUS, WHEEL_THICKNESS, WHEEL_SEGMENTS]} />
      <T.MeshStandardMaterial color="#18181b" roughness={0.8} />
    </T.Mesh>
  {/each}
{/each}

<!-- Pendulum group (pivot at top of cart) -->
<T.Group position={[cartX, pivotY, CART_DEPTH / 2]} rotation.z={theta}>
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

  <!-- Pivot pin -->
  <T.Mesh position={[0, 0, 0]}>
    <T.SphereGeometry args={[PIVOT_PIN_RADIUS, PIVOT_PIN_SEGMENTS, PIVOT_PIN_SEGMENTS]} />
    <T.MeshStandardMaterial color="#71717a" metalness={0.9} roughness={0.2} />
  </T.Mesh>
</T.Group>
