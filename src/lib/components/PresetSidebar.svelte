<script lang="ts">
  import { createEventDispatcher, onMount } from 'svelte';
  import { followCart, cameraHomeTrigger, activePresetId } from '$lib/stores/sim';
  import type { SimParams, Preset } from '$lib/types';
  
  export let params: SimParams;
  export let open = true;
  export let width = 224; // px — controlled by parent for resizing

  const dispatch = createEventDispatcher<{ load: SimParams }>();

  let presets: Preset[] = [];
  let presetName = '';
  let saveError = '';
  let openSections = { camera: true, presets: true };

  onMount(loadPresets);

  async function loadPresets() {
    try {
      const res = await fetch('/api/presets');
      const data = await res.json();
      presets = Array.isArray(data) ? data : [];
    } catch {
      presets = [];
    }
  }

  async function savePreset() {
    const name = presetName.trim();
    if (!name) { saveError = 'Name required'; return; }
    saveError = '';
    await fetch('/api/presets', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ name, params })
    });
    presetName = '';
    await loadPresets();
  }

  async function deletePreset(id: number) {
    await fetch(`/api/presets?id=${id}`, { method: 'DELETE' });
    await loadPresets();
  }

  function loadPreset(p: Preset) {
    activePresetId.set(p.id);
    dispatch('load', { ...p.params });
  }

  function homeCamera() {
    cameraHomeTrigger.update((n) => n + 1);
  }
</script>

{#if open}
<aside class="flex flex-col border-r border-zinc-800 bg-[#0a0a0d] overflow-y-auto shrink-0" style:width="{width}px">
  <div class="px-4 py-3 border-b border-zinc-800 flex items-center justify-between">
    <span class="text-[10px] tracking-widest text-zinc-500 uppercase">Panel</span>
    <button on:click={() => (open = false)} class="text-zinc-600 hover:text-zinc-400 text-xs">&#x2715;</button>
  </div>

  <div class="flex-1 px-4 py-3 space-y-5 overflow-y-auto">

    <!-- ── Camera Controls ───────────────────────────────────── -->
    <section>
      <button
        on:click={() => (openSections.camera = !openSections.camera)}
        class="flex items-center justify-between w-full mb-2 group cursor-pointer"
      >
        <p class="text-[10px] tracking-widest text-zinc-500 uppercase group-hover:text-zinc-400 transition-colors">Camera</p>
        <span class="text-[10px] text-zinc-600 transition-transform" class:rotate-180={openSections.camera}>▾</span>
      </button>
      {#if openSections.camera}
      <!-- Follow cart toggle -->
      <label class="flex items-center gap-2 mb-2 cursor-pointer group" title="Keep the camera centred on the cart as it moves along the rail">
        <div
          class="relative w-8 h-4 rounded-full transition-colors"
          class:bg-orange-500={$followCart}
          class:bg-zinc-700={!$followCart}
        >
          <input type="checkbox" class="sr-only" bind:checked={$followCart} />
          <div
            class="absolute top-0.5 left-0.5 w-3 h-3 bg-white rounded-full transition-transform shadow"
            class:translate-x-4={$followCart}
          />
        </div>
        <span class="text-xs font-mono text-zinc-400 group-hover:text-zinc-300">Follow cart</span>
      </label>

      <button
        on:click={homeCamera}
        title="Reset the camera to the default front-facing view"
        class="w-full py-1.5 text-[11px] font-mono bg-zinc-900 hover:bg-zinc-800 border border-zinc-700 hover:border-zinc-600 rounded transition-colors text-zinc-300"
      >
        HOME CAMERA
      </button>
      {/if}
    </section>

    <div class="border-t border-zinc-800" />

    <!-- ── Presets ───────────────────────────────────────────── -->
    <section data-tutorial="presets">
      <button
        on:click={() => (openSections.presets = !openSections.presets)}
        class="flex items-center justify-between w-full mb-2 group cursor-pointer"
      >
        <p class="text-[10px] tracking-widest text-zinc-500 uppercase group-hover:text-zinc-400 transition-colors">Presets</p>
        <span class="text-[10px] text-zinc-600 transition-transform" class:rotate-180={openSections.presets}>▾</span>
      </button>
      {#if openSections.presets}

      <!-- Save input -->
      <div class="flex gap-1">
        <input
          type="text"
          placeholder="Preset name..."
          bind:value={presetName}
          on:keydown={(e) => e.key === 'Enter' && savePreset()}
          class="flex-1 bg-zinc-900 border border-zinc-700 rounded px-2 py-1.5 text-xs font-mono text-zinc-200 placeholder-zinc-600 focus:outline-none focus:border-orange-500/60"
        />
        <button
          on:click={savePreset}
          class="px-2 py-1.5 text-xs font-mono bg-orange-500/20 hover:bg-orange-500/30 border border-orange-500/40 rounded text-orange-400 transition-colors"
        >
          SAVE
        </button>
      </div>
      {#if saveError}
        <p class="text-[10px] text-red-400 mt-1">{saveError}</p>
      {/if}

      <!-- Preset list -->
      <div class="space-y-1 mt-2">
        {#each presets as preset (preset.id)}
          <div class="flex items-center gap-1 group">
            <button
              on:click={() => loadPreset(preset)}
              class="flex-1 text-left px-2 py-1.5 text-xs font-mono text-zinc-400 hover:text-zinc-100 bg-zinc-900 hover:bg-zinc-800 border border-zinc-800 hover:border-zinc-700 rounded truncate transition-colors"
            >
              {preset.name}
            </button>
            <button
              on:click={() => deletePreset(preset.id)}
              class="opacity-0 group-hover:opacity-100 p-1 text-zinc-600 hover:text-red-400 transition-all"
              aria-label="Delete preset"
            >
              &#x2715;
            </button>
          </div>
        {:else}
          <p class="text-[10px] text-zinc-700 italic">No presets saved.</p>
        {/each}
      </div>
      {/if}
    </section>
  </div>
</aside>
{:else}
<!-- Collapsed tab -->
<button
  on:click={() => (open = true)}
  class="shrink-0 w-6 flex items-center justify-center border-r border-zinc-800 bg-[#0a0a0d] hover:bg-zinc-900 transition-colors"
>
  <span class="text-[9px] tracking-widest text-zinc-600 [writing-mode:vertical-lr] rotate-180 select-none">PANEL</span>
</button>
{/if}
