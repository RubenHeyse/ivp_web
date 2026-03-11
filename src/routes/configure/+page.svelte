<script lang="ts">
  import { simParams, lightMode, activePresetId } from '$lib/stores/sim';
  import { goto } from '$app/navigation';
  import { get } from 'svelte/store';
  import { onMount } from 'svelte';
  import katex from 'katex';
  import 'katex/dist/katex.min.css';
  import type { Preset } from '$lib/types';

  // Local editable copy of params
  let M = $simParams.M;
  let m = $simParams.m;
  let l = $simParams.l;

  // Cosmetic state
  let cartColor = '#52525b';
  let poleColor = '#f97316';
  let bobColor = '#a1a1aa';

  // Keep params in sync
  $: {
    simParams.update((p) => ({ ...p, M, m, l }));
  }

  function goBack() {
    goto('/');
  }

  // ── Preset management ─────────────────────────────────────────
  let presets: Preset[] = [];
  let newPresetName = '';
  let presetError = '';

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

  function selectPreset(preset: Preset) {
    activePresetId.set(preset.id);
    M = preset.params.M;
    m = preset.params.m;
    l = preset.params.l;
    simParams.set({ ...preset.params });
  }

  async function createPreset() {
    const name = newPresetName.trim();
    if (!name) { presetError = 'Name required'; return; }
    presetError = '';
    const currentParams = get(simParams);
    const res = await fetch('/api/presets', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ name, params: currentParams })
    });
    if (res.ok) {
      newPresetName = '';
      await loadPresets();
      // Select the newly created preset
      const created = presets.find((p) => p.name === name);
      if (created) activePresetId.set(created.id);
    }
  }

  // ── SVG diagram layout ──────────────────────────────────────
  const VB_W = 900;
  const VB_H = 600;

  const RAIL_Y = 420;
  const RAIL_W = 360;
  const CART_W = 100;
  const CART_H = 46;
  const WHEEL_R = 10;
  const WHEEL_OFFSET = 8;

  $: cartY = RAIL_Y - WHEEL_R - WHEEL_OFFSET;
  $: cartTop = cartY - CART_H;
  $: pivotX = VB_W / 2;
  $: pivotY = cartTop;

  $: polePx = 80 + ((l - 0.2) / 1.3) * 200;
  $: bobX = pivotX;
  $: bobY = pivotY - polePx;
  const BOB_R = 14;
  const POLE_W = 5;

  // ── Leader line definitions ─────────────────────────────────
  $: leaderM = {
    ax: pivotX + CART_W / 2, ay: cartY - CART_H / 2,
    mx: pivotX + CART_W / 2 + 40, my: cartY - CART_H / 2,
    lx: pivotX + CART_W / 2 + 50, ly: cartY - CART_H / 2
  };

  $: leaderMass = {
    ax: pivotX - POLE_W, ay: pivotY - polePx / 2,
    mx: pivotX - 60, my: pivotY - polePx / 2,
    lx: pivotX - 70, ly: pivotY - polePx / 2
  };

  $: leaderLen = {
    topY: bobY + BOB_R,
    botY: pivotY,
    x: pivotX + 30
  };

  let focusedInput: string | null = null;

  function clamp(val: number, min: number, max: number): number {
    return Math.max(min, Math.min(max, val));
  }

  function handleInput(param: 'M' | 'm' | 'l', value: string) {
    const num = parseFloat(value);
    if (isNaN(num)) return;
    if (param === 'M') M = clamp(num, 0.2, 5.0);
    else if (param === 'm') m = clamp(num, 0.05, 2.0);
    else if (param === 'l') l = clamp(num, 0.2, 1.5);
  }

  let saving = false;
  let saveStatus: 'idle' | 'saved' | 'error' = 'idle';

  async function saveToPreset() {
    const presetId = get(activePresetId);
    if (!presetId) {
      saveStatus = 'error';
      return;
    }
    saving = true;
    try {
      const currentParams = get(simParams);
      const res = await fetch('/api/presets', {
        method: 'PUT',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ id: presetId, params: currentParams })
      });
      saveStatus = res.ok ? 'saved' : 'error';
      if (res.ok) await loadPresets();
    } catch {
      saveStatus = 'error';
    }
    saving = false;
    if (saveStatus === 'saved') {
      setTimeout(() => { saveStatus = 'idle'; }, 2000);
    }
  }

  // ── Derived / calculated parameters ─────────────────────────
  $: comDist = l / 2;
  $: inertia = (1 / 3) * m * l * l;
  $: totalMass = M + m;
  $: naturalFreq = Math.sqrt((m * 9.81 * comDist) / inertia);
  $: naturalPeriod = (2 * Math.PI) / naturalFreq;

  // KaTeX rendered equations
  const eqCom = katex.renderToString('d_{\\text{com}} = \\dfrac{l}{2}', { throwOnError: false });
  const eqInertia = katex.renderToString('I = \\dfrac{1}{3}\\,m\\,l^{2}', { throwOnError: false });
  const eqTotalMass = katex.renderToString('M_{\\text{tot}} = M + m', { throwOnError: false });
  const eqNatFreq = katex.renderToString('\\omega_n = \\sqrt{\\dfrac{m\\,g\\,d_{\\text{com}}}{I}}', { throwOnError: false });
  const eqNatPeriod = katex.renderToString('T_n = \\dfrac{2\\pi}{\\omega_n}', { throwOnError: false });

  type DerivedParam = { equation: string; label: string; value: string; unit: string };
  $: derivedParams = [
    { equation: eqCom,       label: 'COM distance',       value: comDist.toFixed(3),      unit: 'm' },
    { equation: eqInertia,   label: 'Moment of inertia',  value: inertia.toFixed(4),      unit: 'kg m\u00B2' },
    { equation: eqTotalMass, label: 'Total mass',          value: totalMass.toFixed(2),    unit: 'kg' },
    { equation: eqNatFreq,   label: 'Natural frequency',   value: naturalFreq.toFixed(3),  unit: 'rad/s' },
    { equation: eqNatPeriod, label: 'Natural period',       value: naturalPeriod.toFixed(3), unit: 's' }
  ] as DerivedParam[];
</script>

<div
  class="flex h-screen bg-[#09090b] select-none overflow-hidden"
  class:light-mode={$lightMode}
  style:color={$lightMode ? '#18181b' : '#f4f4f5'}
>
  <!-- ── Main content: diagram with leader lines ──────────── -->
  <div class="flex-1 flex flex-col">
    <!-- Header -->
    <header
      class="flex items-center justify-between px-6 py-3 border-b shrink-0"
      style:background-color={$lightMode ? '#ffffff' : '#09090b'}
      style:border-color={$lightMode ? '#e4e4e7' : '#27272a'}
    >
      <div class="flex items-center gap-4">
        <button
          on:click={goBack}
          class="text-[11px] font-mono px-3 py-1.5 rounded border transition-colors"
          style:background-color={$lightMode ? '#f4f4f5' : '#18181b'}
          style:border-color={$lightMode ? '#d1d5db' : '#3f3f46'}
          style:color={$lightMode ? '#374151' : '#a1a1aa'}
        >&larr; BACK</button>
        <h1
          class="text-xs font-mono tracking-[0.2em] uppercase"
          style:color={$lightMode ? '#71717a' : '#a1a1aa'}
        >Pendulum Configuration</h1>
      </div>
      <div class="flex items-center gap-2">
        <button
          on:click={saveToPreset}
          disabled={saving || !$activePresetId}
          title={$activePresetId ? 'Save current parameters to the active preset' : 'No preset selected — load a preset first'}
          class="text-[11px] font-mono px-3 py-1.5 rounded border transition-colors"
          class:bg-orange-500={saveStatus === 'idle' && !!$activePresetId}
          class:border-orange-400={saveStatus === 'idle' && !!$activePresetId}
          class:text-white={saveStatus === 'idle' && !!$activePresetId}
          class:hover:bg-orange-400={saveStatus === 'idle' && !!$activePresetId}
          class:opacity-40={!$activePresetId}
          class:cursor-not-allowed={!$activePresetId}
          style:background-color={saveStatus !== 'idle' ? (saveStatus === 'saved' ? '#22c55e' : '#ef4444') : (!$activePresetId ? ($lightMode ? '#f4f4f5' : '#18181b') : undefined)}
          style:border-color={saveStatus !== 'idle' ? (saveStatus === 'saved' ? '#22c55e' : '#ef4444') : (!$activePresetId ? ($lightMode ? '#d1d5db' : '#3f3f46') : undefined)}
          style:color={!$activePresetId ? ($lightMode ? '#9ca3af' : '#52525b') : undefined}
        >
          {#if saving}
            SAVING...
          {:else if saveStatus === 'saved'}
            SAVED
          {:else if saveStatus === 'error'}
            {$activePresetId ? 'ERROR' : 'NO PRESET'}
          {:else}
            SAVE
          {/if}
        </button>
        <span
          class="text-[10px] font-mono"
          style:color={$lightMode ? '#9ca3af' : '#52525b'}
        >Geometric Parameters</span>
      </div>
    </header>

    <!-- Diagram area -->
    <div class="flex-1 relative overflow-hidden flex items-center justify-center">
      <svg
        viewBox="0 0 {VB_W} {VB_H}"
        class="w-full h-full max-w-[900px] max-h-[600px]"
        xmlns="http://www.w3.org/2000/svg"
      >
        <!-- Background grid (subtle) -->
        <defs>
          <pattern id="grid" width="40" height="40" patternUnits="userSpaceOnUse">
            <path d="M 40 0 L 0 0 0 40" fill="none" stroke={$lightMode ? '#e4e4e7' : '#18181b'} stroke-width="0.5" />
          </pattern>
          <filter id="glow" x="-20%" y="-20%" width="140%" height="140%">
            <feGaussianBlur stdDeviation="3" result="blur" />
            <feMerge>
              <feMergeNode in="blur" />
              <feMergeNode in="SourceGraphic" />
            </feMerge>
          </filter>
          <filter id="dotGlow" x="-100%" y="-100%" width="300%" height="300%">
            <feGaussianBlur stdDeviation="2" result="blur" />
            <feMerge>
              <feMergeNode in="blur" />
              <feMergeNode in="SourceGraphic" />
            </feMerge>
          </filter>
        </defs>

        <rect width="100%" height="100%" fill="url(#grid)" />

        <!-- ── Rail ──────────────────────────────────────── -->
        <line
          x1={VB_W / 2 - RAIL_W / 2} y1={RAIL_Y}
          x2={VB_W / 2 + RAIL_W / 2} y2={RAIL_Y}
          stroke={$lightMode ? '#a1a1aa' : '#3f3f46'}
          stroke-width="3"
          stroke-linecap="round"
        />
        <line
          x1={VB_W / 2 - RAIL_W / 2} y1={RAIL_Y - 12}
          x2={VB_W / 2 - RAIL_W / 2} y2={RAIL_Y + 6}
          stroke="#ef4444"
          stroke-width="2.5"
          stroke-linecap="round"
        />
        <line
          x1={VB_W / 2 + RAIL_W / 2} y1={RAIL_Y - 12}
          x2={VB_W / 2 + RAIL_W / 2} y2={RAIL_Y + 6}
          stroke="#ef4444"
          stroke-width="2.5"
          stroke-linecap="round"
        />

        <!-- ── Wheels ────────────────────────────────────── -->
        <circle cx={pivotX - CART_W / 3} cy={RAIL_Y - WHEEL_R} r={WHEEL_R} fill="none" stroke={$lightMode ? '#71717a' : '#52525b'} stroke-width="2" />
        <circle cx={pivotX + CART_W / 3} cy={RAIL_Y - WHEEL_R} r={WHEEL_R} fill="none" stroke={$lightMode ? '#71717a' : '#52525b'} stroke-width="2" />

        <!-- ── Cart body ─────────────────────────────────── -->
        <rect
          x={pivotX - CART_W / 2}
          y={cartTop}
          width={CART_W}
          height={CART_H}
          rx="4"
          fill={cartColor}
          stroke={$lightMode ? '#71717a' : '#71717a'}
          stroke-width="1"
          filter="url(#glow)"
          opacity="0.9"
        />
        <rect
          x={pivotX - CART_W / 2}
          y={cartTop}
          width={CART_W}
          height={CART_H}
          rx="4"
          fill="none"
          stroke={$lightMode ? '#60a5fa' : '#38bdf8'}
          stroke-width="0.8"
          opacity="0.4"
        />

        <!-- ── Pole ──────────────────────────────────────── -->
        <line
          x1={pivotX}
          y1={pivotY}
          x2={pivotX}
          y2={bobY}
          stroke={poleColor}
          stroke-width={POLE_W}
          stroke-linecap="round"
          filter="url(#glow)"
        />
        <line
          x1={pivotX}
          y1={pivotY}
          x2={pivotX}
          y2={bobY}
          stroke={$lightMode ? '#60a5fa' : '#38bdf8'}
          stroke-width="0.8"
          opacity="0.3"
        />

        <!-- ── Pivot joint ───────────────────────────────── -->
        <circle cx={pivotX} cy={pivotY} r="6" fill={$lightMode ? '#d4d4d8' : '#3f3f46'} stroke={poleColor} stroke-width="1.5" />

        <!-- ── Bob ───────────────────────────────────────── -->
        <circle
          cx={bobX}
          cy={bobY}
          r={BOB_R}
          fill={bobColor}
          stroke={$lightMode ? '#60a5fa' : '#38bdf8'}
          stroke-width="1"
          filter="url(#glow)"
          opacity="0.9"
        />

        <!-- ════════════════════════════════════════════════ -->
        <!-- ── Leader Lines ──────────────────────────────── -->
        <!-- ════════════════════════════════════════════════ -->

        <!-- M (cart mass) → right -->
        <circle cx={leaderM.ax} cy={leaderM.ay} r="3" fill="#f97316" filter="url(#dotGlow)" />
        <polyline
          points="{leaderM.ax},{leaderM.ay} {leaderM.mx},{leaderM.my}"
          fill="none"
          stroke={$lightMode ? '#71717a' : '#52525b'}
          stroke-width="1"
          stroke-dasharray="3,2"
        />
        <foreignObject
          x={leaderM.lx}
          y={leaderM.ly - 18}
          width="180"
          height="36"
        >
          <div class="flex items-center gap-2">
            <span class="text-[11px] font-mono tracking-wide" style:color={$lightMode ? '#374151' : '#a1a1aa'}>
              M
            </span>
            <input
              type="number"
              step="0.05"
              min="0.2"
              max="5.0"
              value={M}
              on:focus={() => (focusedInput = 'M')}
              on:blur={() => (focusedInput = null)}
              on:input={(e) => handleInput('M', e.currentTarget.value)}
              class="w-[72px] px-2 py-1 text-[12px] font-mono rounded border text-right tabular-nums outline-none transition-colors"
              style:background-color={$lightMode ? '#f4f4f5' : '#18181b'}
              style:border-color={focusedInput === 'M' ? '#f97316' : ($lightMode ? '#d4d4d8' : '#3f3f46')}
              style:color={$lightMode ? '#18181b' : '#f4f4f5'}
            />
            <span class="text-[10px] font-mono" style:color={$lightMode ? '#9ca3af' : '#52525b'}>kg</span>
          </div>
        </foreignObject>

        <!-- m (pole mass) → left -->
        <circle cx={leaderMass.ax + POLE_W} cy={leaderMass.ay} r="3" fill="#f97316" filter="url(#dotGlow)" />
        <polyline
          points="{leaderMass.ax},{leaderMass.ay} {leaderMass.mx},{leaderMass.my}"
          fill="none"
          stroke={$lightMode ? '#71717a' : '#52525b'}
          stroke-width="1"
          stroke-dasharray="3,2"
        />
        <foreignObject
          x={leaderMass.lx - 180}
          y={leaderMass.ly - 18}
          width="180"
          height="36"
        >
          <div class="flex items-center justify-end gap-2">
            <span class="text-[10px] font-mono" style:color={$lightMode ? '#9ca3af' : '#52525b'}>kg</span>
            <input
              type="number"
              step="0.05"
              min="0.05"
              max="2.0"
              value={m}
              on:focus={() => (focusedInput = 'm')}
              on:blur={() => (focusedInput = null)}
              on:input={(e) => handleInput('m', e.currentTarget.value)}
              class="w-[72px] px-2 py-1 text-[12px] font-mono rounded border text-right tabular-nums outline-none transition-colors"
              style:background-color={$lightMode ? '#f4f4f5' : '#18181b'}
              style:border-color={focusedInput === 'm' ? '#f97316' : ($lightMode ? '#d4d4d8' : '#3f3f46')}
              style:color={$lightMode ? '#18181b' : '#f4f4f5'}
            />
            <span class="text-[11px] font-mono tracking-wide" style:color={$lightMode ? '#374151' : '#a1a1aa'}>
              m
            </span>
          </div>
        </foreignObject>

        <!-- l (length) → dimension line on right side -->
        <line
          x1={leaderLen.x - 6} y1={leaderLen.topY}
          x2={leaderLen.x + 6} y2={leaderLen.topY}
          stroke={$lightMode ? '#71717a' : '#52525b'}
          stroke-width="1"
        />
        <line
          x1={leaderLen.x - 6} y1={leaderLen.botY}
          x2={leaderLen.x + 6} y2={leaderLen.botY}
          stroke={$lightMode ? '#71717a' : '#52525b'}
          stroke-width="1"
        />
        <line
          x1={leaderLen.x} y1={leaderLen.topY}
          x2={leaderLen.x} y2={leaderLen.botY}
          stroke={$lightMode ? '#71717a' : '#52525b'}
          stroke-width="1"
          stroke-dasharray="3,2"
        />
        <polygon
          points="{leaderLen.x},{leaderLen.topY} {leaderLen.x - 3},{leaderLen.topY + 6} {leaderLen.x + 3},{leaderLen.topY + 6}"
          fill={$lightMode ? '#71717a' : '#52525b'}
        />
        <polygon
          points="{leaderLen.x},{leaderLen.botY} {leaderLen.x - 3},{leaderLen.botY - 6} {leaderLen.x + 3},{leaderLen.botY - 6}"
          fill={$lightMode ? '#71717a' : '#52525b'}
        />
        <circle cx={leaderLen.x} cy={(leaderLen.topY + leaderLen.botY) / 2} r="3" fill="#f97316" filter="url(#dotGlow)" />
        <line
          x1={leaderLen.x}
          y1={(leaderLen.topY + leaderLen.botY) / 2}
          x2={leaderLen.x + 40}
          y2={(leaderLen.topY + leaderLen.botY) / 2}
          stroke={$lightMode ? '#71717a' : '#52525b'}
          stroke-width="1"
          stroke-dasharray="3,2"
        />
        <foreignObject
          x={leaderLen.x + 46}
          y={(leaderLen.topY + leaderLen.botY) / 2 - 18}
          width="180"
          height="36"
        >
          <div class="flex items-center gap-2">
            <span class="text-[11px] font-mono tracking-wide italic" style:color={$lightMode ? '#374151' : '#a1a1aa'}>
              l
            </span>
            <input
              type="number"
              step="0.05"
              min="0.2"
              max="1.5"
              value={l}
              on:focus={() => (focusedInput = 'l')}
              on:blur={() => (focusedInput = null)}
              on:input={(e) => handleInput('l', e.currentTarget.value)}
              class="w-[72px] px-2 py-1 text-[12px] font-mono rounded border text-right tabular-nums outline-none transition-colors"
              style:background-color={$lightMode ? '#f4f4f5' : '#18181b'}
              style:border-color={focusedInput === 'l' ? '#f97316' : ($lightMode ? '#d4d4d8' : '#3f3f46')}
              style:color={$lightMode ? '#18181b' : '#f4f4f5'}
            />
            <span class="text-[10px] font-mono" style:color={$lightMode ? '#9ca3af' : '#52525b'}>m</span>
          </div>
        </foreignObject>

        <!-- ── Labels / annotations ──────────────────────── -->
        <text x={VB_W / 2} y={RAIL_Y + 30} text-anchor="middle" font-size="10" font-family="monospace" fill={$lightMode ? '#9ca3af' : '#3f3f46'}>
          RAIL
        </text>
        <text x={pivotX} y={cartTop + CART_H / 2 + 4} text-anchor="middle" font-size="9" font-family="monospace" fill={$lightMode ? '#d4d4d8' : '#71717a'}>
          CART
        </text>
        <text x={bobX} y={bobY + 4} text-anchor="middle" font-size="8" font-family="monospace" fill={$lightMode ? '#374151' : '#d4d4d8'}>
          BOB
        </text>
      </svg>
    </div>
  </div>

  <!-- ── Right Sidebar ─────────────────────────────────────── -->
  <aside
    class="w-[280px] shrink-0 flex flex-col border-l overflow-y-auto"
    style:background-color={$lightMode ? '#f4f4f5' : '#0a0a0d'}
    style:border-color={$lightMode ? '#e4e4e7' : '#27272a'}
  >
    <!-- ── Preset Selector ──────────────────────────────────── -->
    <div class="px-4 py-3 border-b" style:border-color={$lightMode ? '#e4e4e7' : '#27272a'}>
      <span class="text-[10px] tracking-widest uppercase" style:color={$lightMode ? '#71717a' : '#52525b'}>Preset</span>
    </div>

    <div class="px-4 py-3 space-y-2 border-b" style:border-color={$lightMode ? '#e4e4e7' : '#27272a'}>
      <!-- Existing presets -->
      <div class="space-y-1">
        {#each presets as preset (preset.id)}
          <button
            on:click={() => selectPreset(preset)}
            class="w-full text-left px-2 py-1.5 text-[11px] font-mono rounded border truncate transition-colors"
            class:bg-orange-500={$activePresetId === preset.id}
            class:border-orange-400={$activePresetId === preset.id}
            class:text-white={$activePresetId === preset.id}
            style:background-color={$activePresetId !== preset.id ? ($lightMode ? '#ffffff' : '#18181b') : undefined}
            style:border-color={$activePresetId !== preset.id ? ($lightMode ? '#d4d4d8' : '#3f3f46') : undefined}
            style:color={$activePresetId !== preset.id ? ($lightMode ? '#374151' : '#a1a1aa') : undefined}
          >
            {preset.name}
          </button>
        {:else}
          <p class="text-[10px] italic" style:color={$lightMode ? '#9ca3af' : '#52525b'}>No presets saved.</p>
        {/each}
      </div>

      <!-- Create new preset -->
      <div class="flex gap-1 pt-1">
        <input
          type="text"
          placeholder="New preset..."
          bind:value={newPresetName}
          on:keydown={(e) => e.key === 'Enter' && createPreset()}
          class="flex-1 px-2 py-1.5 text-[11px] font-mono rounded border outline-none transition-colors"
          style:background-color={$lightMode ? '#ffffff' : '#18181b'}
          style:border-color={$lightMode ? '#d4d4d8' : '#3f3f46'}
          style:color={$lightMode ? '#18181b' : '#f4f4f5'}
          class:focus:border-orange-500={true}
        />
        <button
          on:click={createPreset}
          class="px-2 py-1.5 text-[10px] font-mono bg-orange-500/20 hover:bg-orange-500/30 border border-orange-500/40 rounded text-orange-400 transition-colors"
        >NEW</button>
      </div>
      {#if presetError}
        <p class="text-[10px] text-red-400">{presetError}</p>
      {/if}
    </div>

    <!-- ── Appearance ───────────────────────────────────────── -->
    <div class="px-4 py-3 border-b" style:border-color={$lightMode ? '#e4e4e7' : '#27272a'}>
      <span class="text-[10px] tracking-widest uppercase" style:color={$lightMode ? '#71717a' : '#52525b'}>Appearance</span>
    </div>

    <div class="px-4 py-4 space-y-5 border-b" style:border-color={$lightMode ? '#e4e4e7' : '#27272a'}>
      <div>
        <label class="flex items-center justify-between mb-2">
          <span class="text-[11px] font-mono" style:color={$lightMode ? '#52525b' : '#a1a1aa'}>Cart Colour</span>
          <div class="flex items-center gap-2">
            <input type="color" bind:value={cartColor} class="w-6 h-6 rounded border-none cursor-pointer" style="padding:0" />
            <span class="text-[10px] font-mono tabular-nums" style:color={$lightMode ? '#9ca3af' : '#52525b'}>{cartColor}</span>
          </div>
        </label>
      </div>
      <div>
        <label class="flex items-center justify-between mb-2">
          <span class="text-[11px] font-mono" style:color={$lightMode ? '#52525b' : '#a1a1aa'}>Pole Colour</span>
          <div class="flex items-center gap-2">
            <input type="color" bind:value={poleColor} class="w-6 h-6 rounded border-none cursor-pointer" style="padding:0" />
            <span class="text-[10px] font-mono tabular-nums" style:color={$lightMode ? '#9ca3af' : '#52525b'}>{poleColor}</span>
          </div>
        </label>
      </div>
      <div>
        <label class="flex items-center justify-between mb-2">
          <span class="text-[11px] font-mono" style:color={$lightMode ? '#52525b' : '#a1a1aa'}>Bob Colour</span>
          <div class="flex items-center gap-2">
            <input type="color" bind:value={bobColor} class="w-6 h-6 rounded border-none cursor-pointer" style="padding:0" />
            <span class="text-[10px] font-mono tabular-nums" style:color={$lightMode ? '#9ca3af' : '#52525b'}>{bobColor}</span>
          </div>
        </label>
      </div>
    </div>

    <!-- ── Calculated Parameters (Data Grid) ────────────────── -->
    <div class="px-4 py-3 border-b" style:border-color={$lightMode ? '#e4e4e7' : '#27272a'}>
      <span class="text-[10px] tracking-widest uppercase" style:color={$lightMode ? '#71717a' : '#52525b'}>Derived Parameters</span>
    </div>

    <div class="px-4 py-3 flex-1">
      <div
        class="border rounded overflow-hidden"
        style:border-color={$lightMode ? '#e4e4e7' : '#27272a'}
      >
        <!-- Table header -->
        <div
          class="grid grid-cols-[1fr_auto_auto] gap-0 text-[9px] font-mono tracking-widest uppercase border-b"
          style:background-color={$lightMode ? '#f4f4f5' : '#18181b'}
          style:border-color={$lightMode ? '#e4e4e7' : '#27272a'}
          style:color={$lightMode ? '#71717a' : '#52525b'}
        >
          <span class="px-2 py-1.5">Equation</span>
          <span class="px-2 py-1.5 text-right">Value</span>
          <span class="px-2 py-1.5 text-right">Unit</span>
        </div>

        <!-- Table rows -->
        {#each derivedParams as dp, i}
          <div
            class="grid grid-cols-[1fr_auto_auto] gap-0 items-center border-b last:border-b-0"
            style:background-color={i % 2 === 0 ? ($lightMode ? '#ffffff' : '#0a0a0d') : ($lightMode ? '#fafafa' : '#111114')}
            style:border-color={$lightMode ? '#e4e4e7' : '#1a1a1f'}
          >
            <span class="px-2 py-2" style="font-size:0.78em;">
              {@html dp.equation}
            </span>
            <span
              class="px-2 py-2 text-right text-[11px] font-mono tabular-nums"
              style:color="#f97316"
            >{dp.value}</span>
            <span
              class="px-2 py-2 text-right text-[10px] font-mono"
              style:color={$lightMode ? '#9ca3af' : '#52525b'}
            >{dp.unit}</span>
          </div>
        {/each}
      </div>
    </div>
  </aside>
</div>
