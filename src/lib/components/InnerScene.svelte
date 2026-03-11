<script lang="ts">
  import { T, useTask, useThrelte } from '@threlte/core';
  import { OrbitControls } from '@threlte/extras';
  import { get } from 'svelte/store';
  import { onDestroy } from 'svelte';
  import { WebGLPathTracer } from 'three-gpu-pathtracer';
  import {
    pendulumType, followCart, cameraHomeTrigger,
    cameraAngles, simState, cameraSnapTarget, lightMode, rayTracing, isRunning
  } from '$lib/stores/sim';
  import PendulumMesh from './PendulumMesh.svelte';
  import FurutaMesh from './FurutaMesh.svelte';
  import PokeHand from './PokeHand.svelte';
  import type { SimState } from '$lib/types';

  export let state: SimState;
  export let pendulumLength: number;
  export let pokeKey = 0;
  export let pokeDir = 1;
  export let pokeBobX = 0;
  export let pokeBobY = 1;

  const { renderer, scene, autoRender } = useThrelte();

  // Reactively update Three.js clear colour when light mode changes
  $: renderer.setClearColor($lightMode ? 0xe8e8ec : 0x09090b, 1);

  let orbitControls: any = undefined;
  let prevHomeTrigger = get(cameraHomeTrigger);

  // ── Path tracer state ────────────────────────────────────────────────────
  // eslint-disable-next-line @typescript-eslint/no-explicit-any
  let pathTracer: any = null;
  let ptSceneSet = false;   // whether setScene() has been called this session

  // Initialise / tear down the path tracer when the toggle changes
  $: {
    if ($rayTracing && !pathTracer) {
      pathTracer = new WebGLPathTracer(renderer);
      pathTracer.bounces             = 4;
      pathTracer.multipleImportanceSampling = true;
      pathTracer.dynamicLowRes       = true;
      pathTracer.lowResScale         = 0.25;
      pathTracer.renderScale         = 0.8;
      pathTracer.rasterizeScene      = true;  // fast first frame
      ptSceneSet = false;
      // Disable Threlte's auto-rendering so it doesn't overwrite path-traced output
      autoRender.set(false);
    } else if (!$rayTracing && pathTracer) {
      pathTracer.dispose();
      pathTracer = null;
      ptSceneSet = false;
      // Re-enable Threlte's auto-rendering
      autoRender.set(true);
    }
  }

  // When the simulation starts running, disable ray tracing
  $: if ($isRunning && $rayTracing) rayTracing.set(false);

  onDestroy(() => {
    if (pathTracer) { pathTracer.dispose(); pathTracer = null; autoRender.set(true); }
  });

  useTask(() => {
    if (!orbitControls) return;

    // Handle home camera reset
    const homeTrig = get(cameraHomeTrigger);
    if (homeTrig !== prevHomeTrigger) {
      prevHomeTrigger = homeTrig;
      orbitControls.object.position.set(0, 2.2, 8);
      orbitControls.target.set(0, 0.8, 0);
      orbitControls.update();
      ptSceneSet = false; // camera moved → re-sync path tracer
    }

    // Handle snap-to-view from orientation cube
    const snap = get(cameraSnapTarget);
    if (snap !== null) {
      const dist = orbitControls.object.position.distanceTo(orbitControls.target);
      const x = dist * Math.sin(snap.polar) * Math.sin(snap.azimuth);
      const y = dist * Math.cos(snap.polar);
      const z = dist * Math.sin(snap.polar) * Math.cos(snap.azimuth);
      orbitControls.object.position.set(
        orbitControls.target.x + x,
        orbitControls.target.y + y,
        orbitControls.target.z + z
      );
      orbitControls.update();
      cameraSnapTarget.set(null);
      ptSceneSet = false;
    }

    // Follow cart — keep orbit target centred on cart x position
    if (get(followCart)) {
      const p = get(simState).p;
      orbitControls.target.set(p, 0.8, 0);
      orbitControls.update();
    }

    // Publish current camera angles for the orientation cube overlay
    cameraAngles.set({
      azimuth: orbitControls.getAzimuthalAngle(),
      polar:   orbitControls.getPolarAngle()
    });

    // ── Path tracing ───────────────────────────────────────────────────────
    if (pathTracer && !get(isRunning)) {
      if (!ptSceneSet) {
        pathTracer.setScene(scene, orbitControls.object);
        ptSceneSet = true;
      } else {
        // Camera may have moved (orbit/pan) — keep path tracer in sync
        pathTracer.updateCamera();
      }
      pathTracer.renderSample();
    }
  });

  // Grid colours react to light mode
  $: gridCenter = $lightMode ? '#b8b8bd' : '#27272a';
  $: gridLine   = $lightMode ? '#cacacf' : '#1c1c1f';
</script>

<!-- Camera -->
<T.PerspectiveCamera makeDefault position={[0, 2.2, 8]} fov={42}>
  <OrbitControls
    bind:ref={orbitControls}
    target={[0, 0.8, 0]}
    enablePan={true}
    enableDamping
    dampingFactor={0.08}
    maxPolarAngle={Math.PI / 2.05}
    minDistance={3}
    maxDistance={18}
  />
</T.PerspectiveCamera>

<!-- Lights -->
<T.AmbientLight intensity={$lightMode ? 0.7 : 0.35} />
<T.DirectionalLight
  position={[6, 12, 8]}
  intensity={$lightMode ? 1.0 : 1.4}
  castShadow
  shadow.mapSize.width={2048}
  shadow.mapSize.height={2048}
/>
<T.DirectionalLight position={[-4, 4, -4]} intensity={0.3} color="#7dd3fc" />

<!-- Cart spotlight -->
<T.PointLight
  position={[state.p, 3.5, 0.8]}
  intensity={35}
  color="#fff4e0"
  distance={5}
  decay={2}
/>

<!-- Ground grid — remounted on theme change so colours update -->
{#key $lightMode}
  <T.GridHelper args={[24, 48, gridCenter, gridLine]} position={[0, 0, 0]} />
{/key}

<!-- Physics mesh — switches with pendulumType store -->
{#if $pendulumType === 'cart-pole'}
  <PendulumMesh {state} {pendulumLength} />
{:else}
  <FurutaMesh {state} {pendulumLength} />
{/if}

<!-- Poke hand -->
{#if pokeKey > 0}
  {#key pokeKey}
    <PokeHand bobX={pokeBobX} bobY={pokeBobY} dir={pokeDir} />
  {/key}
{/if}
