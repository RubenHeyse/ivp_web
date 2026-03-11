<script lang="ts">
  import { createEventDispatcher } from 'svelte';
  import { lightMode } from '$lib/stores/sim';

  export let azimuth = 0;
  export let polar = Math.PI / 4;

  const dispatch = createEventDispatcher<{
    snap: { azimuth: number; polar: number };
  }>();

  // Named views
  const views = [
    { cubeFaceClass: 'face front', label: 'FRONT', azimuth: 0,              polar: Math.PI / 2.5 },
    { cubeFaceClass: 'face back',  label: 'BACK',  azimuth: Math.PI,        polar: Math.PI / 2.5 },
    { cubeFaceClass: 'face left',  label: 'LEFT',  azimuth: -Math.PI / 2,   polar: Math.PI / 2.5 },
    { cubeFaceClass: 'face right', label: 'RIGHT', azimuth: Math.PI / 2,    polar: Math.PI / 2.5 },
    { cubeFaceClass: 'face top',   label: 'TOP',   azimuth: 0,              polar: 0.05 },
    { cubeFaceClass: '',           label: 'ISO',   azimuth: Math.PI / 4,    polar: Math.PI / 4 },
  ];

  // The cube visual rotates inversely to camera orientation
  // so labels always indicate what the camera is facing
  $: rotX = polar - Math.PI / 2;
  $: rotY = -azimuth;

  let hovered = '';
</script>

<div class="absolute top-3 right-3 z-10 flex flex-col items-end gap-1.5">
  <!-- Orientation cube -->
  <div class="relative" style="width:120px;height:120px;perspective:360px;">
    <div
      class="cube"
      style="transform:rotateX({rotX}rad) rotateY({rotY}rad);
             --face-bg:{$lightMode ? 'rgba(244,244,245,0.82)' : 'rgba(9,9,11,0.70)'};
             --face-border:{$lightMode ? 'rgba(249,115,22,0.65)' : 'rgba(249,115,22,0.50)'};
             --face-color:{$lightMode ? 'rgba(194,65,12,0.95)' : 'rgba(249,115,22,0.90)'};"
    >
      {#each views as v}
        {#if v.cubeFaceClass != ''}
          <button
            class={v.cubeFaceClass}
            on:click={() => dispatch('snap', { azimuth: v.azimuth, polar: v.polar })}
          >
            {v.label}
          </button>
        {/if}
      {/each}
    </div>
  </div>

  <!-- Snap view buttons -->
  <div class="flex flex-col gap-0.5">
    {#each views as v}
      <button
        class="px-1.5 py-0.5 text-[9px] font-mono rounded transition-colors text-right"
        class:bg-orange-500={hovered === v.label}
        class:text-white={hovered === v.label}
        class:text-zinc-600={hovered !== v.label}
        class:hover:text-zinc-300={hovered !== v.label}
        on:mouseenter={() => (hovered = v.label)}
        on:mouseleave={() => (hovered = '')}
        on:click={() => dispatch('snap', { azimuth: v.azimuth, polar: v.polar })}
      >
        {v.label}
      </button>
    {/each}
  </div>
</div>

<style>
  .cube {
    width: 60px;
    height: 60px;
    position: absolute;
    top: 30px;
    left: 30px;
    transform-style: preserve-3d;
    transition: transform 0.05s linear;
  }

  .face {
    position: absolute;
    width: 60px;
    height: 60px;
    display: flex;
    align-items: center;
    justify-content: center;
    font-size: 14px;
    font-family: monospace;
    font-weight: bold;
    border: 2px solid var(--face-border);
    background: var(--face-bg);
    color: var(--face-color);
    backface-visibility: visible;
    cursor: pointer;
    transition: background 0.15s;
  }

  .face:hover {
    background: rgba(249, 115, 22, 0.25);
  }

  .front  { transform: rotateY(0deg)    translateZ(30px); }
  .back   { transform: rotateY(180deg)  translateZ(30px); }
  .left   { transform: rotateY(-90deg)  translateZ(30px); }
  .right  { transform: rotateY(90deg)   translateZ(30px); }
  .top    { transform: rotateX(90deg)   translateZ(30px); }
  .bottom { transform: rotateX(-90deg)  translateZ(30px); }
</style>
