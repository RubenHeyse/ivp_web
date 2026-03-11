<script lang="ts">
  import { T } from '@threlte/core';
  import { onMount } from 'svelte';
  import { OBJLoader } from 'three/examples/jsm/loaders/OBJLoader.js';
  import * as THREE from 'three';
  import { lightMode } from '$lib/stores/sim';
  import type { SimState } from '$lib/types';

  export let state: SimState;
  export let pendulumLength: number;
  export let objUrl = '/assets/mesh/pendulum.obj';

  $: cartX = state.p;
  $: theta = state.theta;

  // Cart geometry — must match jolt-simulation.ts
  const CART_HEIGHT = 0.28;
  const WHEEL_Y_OFFSET = 0.04;
  const pivotY = CART_HEIGHT + WHEEL_Y_OFFSET;

  let objGroup: THREE.Group | null = null;
  let loadError = '';

  onMount(() => {
    const loader = new OBJLoader();
    loader.load(
      objUrl,
      (group) => {
        // Normalise: scale so the model fits within a 1m bounding box, centre at origin
        const box = new THREE.Box3().setFromObject(group);
        const size = new THREE.Vector3();
        box.getSize(size);
        const maxDim = Math.max(size.x, size.y, size.z);
        if (maxDim > 0) {
          const scale = pendulumLength / maxDim;
          group.scale.setScalar(scale);
        }
        // Apply a default material if none present
        group.traverse((child) => {
          if (child instanceof THREE.Mesh && !child.material) {
            child.material = new THREE.MeshStandardMaterial({ color: 0xf97316, roughness: 0.4, metalness: 0.6 });
          }
        });
        objGroup = group;
      },
      undefined,
      (err) => {
        loadError = `Failed to load OBJ: ${err}`;
        console.warn(loadError);
      }
    );
  });

  $: railColor = $lightMode ? '#4a4a4f' : '#c0c0c0';
  $: cartColor = $lightMode ? '#a1a1aa' : '#3f3f46';
</script>

<!-- Rail -->
<T.Mesh position={[0, WHEEL_Y_OFFSET, 0]}>
  <T.BoxGeometry args={[12, 0.03, 0.12]} />
  <T.MeshStandardMaterial color={railColor} roughness={0.5} metalness={0.6} />
</T.Mesh>

<!-- Cart body -->
<T.Mesh position={[cartX, CART_HEIGHT / 2 + WHEEL_Y_OFFSET, 0]} castShadow>
  <T.BoxGeometry args={[0.6, CART_HEIGHT, 0.36]} />
  <T.MeshStandardMaterial color={cartColor} roughness={0.6} metalness={0.3} />
</T.Mesh>

<!-- Custom OBJ model mounted at pivot, rotated by theta -->
{#if objGroup}
  <T.Group position={[cartX, pivotY, 0]} rotation.z={theta}>
    <T is={objGroup} />
  </T.Group>
{:else if loadError}
  <!-- Fallback: simple cylinder if OBJ failed to load -->
  <T.Group position={[cartX, pivotY, 0]} rotation.z={theta}>
    <T.Mesh position={[0, pendulumLength / 2, 0]} castShadow>
      <T.CylinderGeometry args={[0.024, 0.024, pendulumLength, 12]} />
      <T.MeshStandardMaterial color="#ef4444" roughness={0.4} metalness={0.6} />
    </T.Mesh>
  </T.Group>
{/if}
