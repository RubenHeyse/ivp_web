<script lang="ts">
  import { Canvas } from '@threlte/core';
  import InnerScene from './InnerScene.svelte';
  import OrientationCube from './OrientationCube.svelte';
  import { cameraAngles, cameraSnapTarget } from '$lib/stores/sim';
  import type { SimState } from '$lib/types';

  export let state: SimState;
  export let pendulumLength: number;
  export let pokeKey = 0;
  export let pokeDir = 1;
  export let pokeBobX = 0;
  export let pokeBobY = 1;

  function handleSnap(e: CustomEvent<{ azimuth: number; polar: number }>) {
    cameraSnapTarget.set(e.detail);
  }
</script>

<div class="w-full h-full relative" data-tutorial="viewport">
  <Canvas>
    <InnerScene
      {state}
      {pendulumLength}
      {pokeKey}
      {pokeDir}
      {pokeBobX}
      {pokeBobY}
    />
  </Canvas>

  <!-- Orientation cube overlay -->
  <OrientationCube
    azimuth={$cameraAngles.azimuth}
    polar={$cameraAngles.polar}
    on:snap={handleSnap}
  />
</div>
