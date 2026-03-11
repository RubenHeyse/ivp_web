<script lang="ts">
  export let params: Record<string, string> = {};
  import ControlSidebar from '$lib/components/ControlSidebar.svelte';
  import MainMenu from '$lib/components/MainMenu.svelte';
  import PresetSidebar from '$lib/components/PresetSidebar.svelte';
  import Scene from '$lib/components/Scene.svelte';
  import Telemetry from '$lib/components/Telemetry.svelte';
  import Tutorial from '$lib/components/Tutorial.svelte';
  import type { SimulationInstance } from '$lib/simulation/wasm-loader';
  import { applyParams, createSimulation } from '$lib/simulation/wasm-loader';
  import { controllerMode, isRunning, lightMode, pendulumType, rayTracing, showMainMenu, simParams, simState, wasmReady } from '$lib/stores/sim';
  import type { SimParams } from '$lib/types';
  import { Moon, Sun } from 'lucide-svelte';
  import { onDestroy, onMount } from 'svelte';
  import { get } from 'svelte/store';


  let sim: SimulationInstance | null = null;
  let telemetryComp: Telemetry;
  let animFrame: number;
  let wasmError = '';
  let frameCount = 0;
  let showTutorial = false;
  let splashVisible = true;
  let splashFading = false;
  let showMenuOnReady = true;

  // Fixed timestep
  const DT = 1 / 60;
  const MAX_STEPS_PER_FRAME = 4;

  onMount(async () => {
    try {
      sim = await createSimulation();
      applyParams(sim, get(simParams));
      wasmReady.set(true);
      // Apply initial controller mode (LQR-only starts near upright)
      if (get(controllerMode) === 'lqr-only') {
        for (let i = 0; i < 600; i++) {
          sim!.step(DT);
          if (sim!.getState().mode === 1) break;
        }
        const state = sim!.getState();
        simState.set(state);
      }
      splashFading = true;
      setTimeout(() => {
        splashVisible = false;
        if (showMenuOnReady) {
          showMainMenu.set(true);
          showMenuOnReady = false;
        }
      }, 600);
      startLoop();
    } catch (e) {
      wasmError = String(e);
    }
  });

  onDestroy(() => {
    cancelAnimationFrame(animFrame);
    window.removeEventListener('mousemove', onResize);
    window.removeEventListener('mouseup', stopResize);
  });

  // ── Game loop ─────────────────────────────────────────────────
  function startLoop() {
    let accumulator = 0;
    let lastTime = performance.now();

    function loop(now: number) {
      const frameDt = Math.min((now - lastTime) / 1000, 0.1);
      lastTime = now;

      if ($isRunning && sim) {
        accumulator += frameDt;
        let steps = 0;

        while (accumulator >= DT && steps < MAX_STEPS_PER_FRAME) {
          sim.step(DT);
          accumulator -= DT;
          steps++;
        }

        if (steps > 0) {
          const state = sim.getState();
          simState.set(state);
          telemetryComp?.addPoint(state, frameCount++);
        }
      }

      animFrame = requestAnimationFrame(loop);
    }

    animFrame = requestAnimationFrame(loop);
  }

  // ── Controls ──────────────────────────────────────────────────
  function handleParamChange(e: CustomEvent<SimParams>) {
    simParams.set(e.detail);
    if (sim) applyParams(sim, e.detail);
  }

  function handleParamRelease() {
    // Re-solve CARE only when the slider is released,
    // not on every intermediate drag value.
    sim?.solveLqr();
  }

  function handlePresetLoad(e: CustomEvent<SimParams>) {
    simParams.set(e.detail);
    if (sim) {
      applyParams(sim, e.detail);
      sim.solveLqr();
    }
  }

  let pokeKey = 0;
  let pokeDir = 1;
  let pokeBobX = 0;
  let pokeBobY = 1;

  // Cart geometry — must match PendulumMesh.svelte and cpp/simulation.cpp
  const CART_HEIGHT = 0.28;
  const WHEEL_Y_OFFSET = 0.04;
  const PIVOT_Y = CART_HEIGHT + WHEEL_Y_OFFSET; // top of cart = hinge point

  function handlePoke(e: CustomEvent<number>) {
    sim?.poke(e.detail);
    const st = get(simState);
    const l  = get(simParams).l;
    pokeBobX = st.p + l * Math.sin(st.theta);
    pokeBobY = PIVOT_Y + l * Math.cos(st.theta);
    pokeDir  = e.detail >= 0 ? 1 : -1;
    pokeKey++;
  }

  function handleReset() {
    sim?.reset();
    if (get(controllerMode) === 'lqr-only' && sim) {
      // Fast-forward through the swing-up phase off-screen
      for (let i = 0; i < 600; i++) {
        sim.step(DT);
        if (sim.getState().mode === 1) break; // LQR caught it
      }
    }
    const state = sim?.getState();
    if (state) simState.set(state);
    frameCount = 0;
    telemetryComp?.clearData();
  }

  function toggleRun() {
    isRunning.update((v) => !v);
  }

  function toggleLight() {
    lightMode.update((v) => !v);
  }

  // ── React to controller mode changes ─────────────────────────
  // When the user switches mode in the MainMenu, reset the sim
  // so the initial angle matches the selection.
  let prevControllerMode = get(controllerMode);
  $: if ($controllerMode !== prevControllerMode) {
    prevControllerMode = $controllerMode;
    if (sim) handleReset();
  }

  // ── React to pendulum type changes ──────────────────────────
  let prevPendulumType = get(pendulumType);
  $: if ($pendulumType !== prevPendulumType) {
    prevPendulumType = $pendulumType;
    if (sim) {
      sim.setPendulumType($pendulumType === 'furuta' ? 1 : 0);
      handleReset();
    }
  }

  // ── Derived ───────────────────────────────────────────────────
  $: thetaDeg = ($simState.theta * 180) / Math.PI;

  // ── Panel resize state ────────────────────────────────────────
  let leftWidth = 288;        // PresetSidebar (px)
  let rightWidth = 288;       // ControlSidebar (px)
  let telemetryHeight = 208;  // Telemetry strip (px)

  type ResizeType = 'left' | 'right' | 'telemetry' | null;
  let resizing: ResizeType = null;
  let resizeStartX = 0;
  let resizeStartY = 0;
  let resizeStartValue = 0;

  function startResize(type: ResizeType, e: MouseEvent) {
    resizing = type;
    resizeStartX = e.clientX;
    resizeStartY = e.clientY;
    resizeStartValue =
      type === 'left' ? leftWidth :
      type === 'right' ? rightWidth :
      telemetryHeight;
    window.addEventListener('mousemove', onResize);
    window.addEventListener('mouseup', stopResize);
  }

  function onResize(e: MouseEvent) {
    if (!resizing) return;
    if (resizing === 'left') {
      leftWidth = Math.max(120, Math.min(400, resizeStartValue + (e.clientX - resizeStartX)));
    } else if (resizing === 'right') {
      rightWidth = Math.max(160, Math.min(500, resizeStartValue - (e.clientX - resizeStartX)));
    } else {
      telemetryHeight = Math.max(80, Math.min(400, resizeStartValue - (e.clientY - resizeStartY)));
    }
  }

  function stopResize() {
    resizing = null;
    window.removeEventListener('mousemove', onResize);
    window.removeEventListener('mouseup', stopResize);
  }
</script>

<div
  class="flex flex-col h-screen bg-[#09090b] select-none overflow-hidden"
  class:light-mode={$lightMode}
  style:color={$lightMode ? '#18181b' : '#f4f4f5'}
  class:cursor-col-resize={resizing === 'left' || resizing === 'right'}
  class:cursor-row-resize={resizing === 'telemetry'}
>

  <!-- ── Header ──────────────────────────────────────────────── -->
  <header
    class="flex items-center justify-between px-5 py-2.5 border-b shrink-0 z-10"
    style:background-color={$lightMode ? '#ffffff' : '#09090b'}
    style:border-color={$lightMode ? '#e4e4e7' : '#27272a'}
  >
    <div class="flex items-center gap-3">
      <span
        class="w-2 h-2 rounded-full transition-colors duration-300"
        class:bg-orange-500={$isRunning}
        style:background-color={!$isRunning ? ($lightMode ? '#9ca3af' : '#3f3f46') : undefined}
      ></span>
      <h1
        class="text-xs font-mono tracking-[0.2em] uppercase"
        style:color={$lightMode ? '#71717a' : '#a1a1aa'}
      >LQR CONTROL LAB</h1>
      <span
        class="hidden sm:block text-[10px]"
        style:color={$lightMode ? '#d1d5db' : '#3f3f46'}
      >Inverted Pendulum Workbench</span>
    </div>

    <div class="flex items-center gap-2">
      {#if !$wasmReady}
        <span class="text-xs font-mono" style:color={$lightMode ? '#9ca3af' : '#52525b'}>
          {wasmError ? `ERR: ${wasmError}` : 'Loading WASM…'}
        </span>
      {:else}
        <!-- State readout -->
        <div class="hidden md:flex items-center gap-4 text-[11px] font-mono mr-3"
             style:color={$lightMode ? '#71717a' : '#71717a'}>
          <span>p <span class="tabular-nums" style:color={$lightMode ? '#374151' : '#d4d4d8'}>{$simState.p.toFixed(3)}</span> m</span>
          <span>θ <span class="tabular-nums" style:color={$lightMode ? '#374151' : '#d4d4d8'}>{thetaDeg.toFixed(1)}</span>°</span>
          <span>u <span class="tabular-nums" style:color={$lightMode ? '#374151' : '#d4d4d8'}>{$simState.u.toFixed(2)}</span> N</span>
        </div>

        <!-- Mode badge -->
        <span
          data-tutorial="mode-badge"
          title={$simState.mode === 1 ? 'LQR linear-quadratic regulator is actively balancing' : 'Energy-based swing-up controller is pumping the pendulum'}
          class="px-2.5 py-1 rounded text-[10px] font-mono border tracking-widest transition-colors duration-300"
          class:text-white={$simState.mode === 1}
          class:border-orange-500={$simState.mode === 1}
          class:bg-orange-500={$simState.mode === 1}
          style:color={$simState.mode !== 1 ? ($lightMode ? '#9ca3af' : '#52525b') : undefined}
          style:border-color={$simState.mode !== 1 ? ($lightMode ? '#e4e4e7' : '#27272a') : undefined}
        >
          {$simState.mode === 1 ? 'LQR' : '◇ SWG'}
        </span>

        <!-- Light mode toggle -->
        <button
          on:click={toggleLight}
          title="Toggle light mode"
          class="px-2.5 py-1.5 text-[11px] font-mono rounded border transition-colors"
          style:background-color={$lightMode ? '#f4f4f5' : '#18181b'}
          style:border-color={$lightMode ? '#d1d5db' : '#3f3f46'}
          style:color={$lightMode ? '#374151' : '#a1a1aa'}
        >
          {#if $lightMode}
          <Moon size={16}/>
          {:else}
          <Sun size={16}/>
          {/if}
        </button>

        <!-- Ray trace toggle -->
        <button
          on:click={() => rayTracing.update((v) => !v)}
          disabled={$isRunning}
          title={$isRunning ? 'Pause simulation to enable ray tracing' : 'Toggle path-traced rendering (pause required)'}
          class="px-2.5 py-1.5 text-[11px] font-mono rounded border transition-colors"
          class:bg-orange-500={$rayTracing}
          class:border-orange-400={$rayTracing}
          class:text-white={$rayTracing}
          class:opacity-40={$isRunning}
          class:cursor-not-allowed={$isRunning}
          style:background-color={!$rayTracing ? ($lightMode ? '#f4f4f5' : '#18181b') : undefined}
          style:border-color={!$rayTracing ? ($lightMode ? '#d1d5db' : '#3f3f46') : undefined}
          style:color={!$rayTracing ? ($lightMode ? '#374151' : '#a1a1aa') : undefined}
        >Ray</button>

        <!-- Main menu button -->
        <button
          on:click={() => showMainMenu.set(true)}
          title="Open main menu"
          class="px-3 py-1.5 text-[11px] font-mono rounded border transition-colors"
          style:background-color={$lightMode ? '#f4f4f5' : '#18181b'}
          style:border-color={$lightMode ? '#d1d5db' : '#3f3f46'}
          style:color={$lightMode ? '#374151' : '#a1a1aa'}
        >MENU</button>

        <!-- Tutorial button -->
        <button
          on:click={() => (showTutorial = true)}
          title="Start tutorial"
          class="px-3 py-1.5 text-[11px] font-mono bg-orange-500 hover:bg-orange-400 border border-orange-400 text-white rounded transition-colors font-bold"
        >?</button>

        <button
          on:click={handleReset}
          title="Reset the simulation to its initial state and clear telemetry"
          class="px-3 py-1.5 text-[11px] font-mono rounded border transition-colors"
          style:background-color={$lightMode ? '#f4f4f5' : '#18181b'}
          style:border-color={$lightMode ? '#d1d5db' : '#3f3f46'}
          style:color={$lightMode ? '#374151' : '#a1a1aa'}
        >RESET</button>

        <button
          data-tutorial="start-btn"
          on:click={toggleRun}
          title={$isRunning ? 'Pause the physics simulation' : 'Start the physics simulation and swing-up controller'}
          class="px-4 py-1.5 text-[11px] font-mono rounded border transition-colors"
          class:bg-orange-500={!$isRunning}
          class:border-orange-400={!$isRunning}
          class:text-white={!$isRunning}
          class:hover:bg-orange-400={!$isRunning}
          style:background-color={$isRunning ? ($lightMode ? '#f4f4f5' : '#18181b') : undefined}
          style:border-color={$isRunning ? ($lightMode ? '#d1d5db' : '#3f3f46') : undefined}
          style:color={$isRunning ? ($lightMode ? '#374151' : '#a1a1aa') : undefined}
        >
          {$isRunning ? 'PAUSE' : 'START'}
        </button>
      {/if}
    </div>
  </header>

  <!-- ── Main body ───────────────────────────────────────────── -->
  <div class="flex flex-1 overflow-hidden">

    <!-- Left sidebar -->
    <PresetSidebar
      params={$simParams}
      width={leftWidth}
      on:load={handlePresetLoad}
    />

    <!-- Left resize handle -->
    <div
      class="w-1 shrink-0 cursor-col-resize hover:bg-orange-500/40 active:bg-orange-500/60 transition-colors"
      style:background-color={resizing === 'left' ? 'rgba(249,115,22,0.5)' : undefined}
      on:mousedown={(e) => startResize('left', e)}
    />

    <!-- Centre: 3D scene + telemetry -->
    <div class="flex flex-col flex-1 overflow-hidden">

      <!-- 3D viewport -->
      <div class="flex-1 relative overflow-hidden">
        {#if $wasmReady}
          <Scene
            state={$simState}
            pendulumLength={$simParams.l}
            {pokeKey}
            {pokeDir}
            {pokeBobX}
            {pokeBobY}
          />
        {:else}
          <div class="flex items-center justify-center h-full">
            <span class="text-zinc-700 font-mono text-sm">
              {wasmError || 'Initialising…'}
            </span>
          </div>
        {/if}
      </div>

      <!-- Telemetry resize handle -->
      <div
        class="h-1 shrink-0 cursor-row-resize hover:bg-orange-500/40 active:bg-orange-500/60 transition-colors border-t border-zinc-800"
        style:background-color={resizing === 'telemetry' ? 'rgba(249,115,22,0.5)' : undefined}
        on:mousedown={(e) => startResize('telemetry', e)}
      />

      <!-- Telemetry strip -->
      <div
        data-tutorial="telemetry"
        class="shrink-0 px-4 pt-2 pb-3 bg-[#0a0a0d]"
        style:height="{telemetryHeight}px"
      >
        <Telemetry bind:this={telemetryComp} />
      </div>
    </div>

    <!-- Right resize handle -->
    <div
      class="w-1 shrink-0 cursor-col-resize hover:bg-orange-500/40 active:bg-orange-500/60 transition-colors"
      style:background-color={resizing === 'right' ? 'rgba(249,115,22,0.5)' : undefined}
      on:mousedown={(e) => startResize('right', e)}
    />

    <!-- Right sidebar -->
    <ControlSidebar
      params={$simParams}
      mode={$simState.mode}
      width={rightWidth}
      on:change={handleParamChange}
      on:release={handleParamRelease}
      on:poke={handlePoke}
    />
  </div>

  <!-- Tutorial overlay -->
  {#if showTutorial}
    <Tutorial on:close={() => (showTutorial = false)} />
  {/if}

  <!-- Main menu overlay -->
  {#if $showMainMenu}
    <MainMenu on:close={() => showMainMenu.set(false)} />
  {/if}

  <!-- Loading splash screen -->
  {#if splashVisible}
    <div
      class="fixed inset-0 z-50 flex flex-col items-center justify-center bg-[#09090b] transition-opacity duration-500"
      class:opacity-0={splashFading}
      class:pointer-events-none={splashFading}
    >
      <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32" class="w-16 h-16 mb-6 animate-pulse">
        <rect width="32" height="32" rx="6" fill="#09090b" stroke="#27272a" stroke-width="0.5"/>
        <line x1="16" y1="18" x2="16" y2="6" stroke="#f97316" stroke-width="2" stroke-linecap="round"/>
        <circle cx="16" cy="5" r="2.5" fill="#f97316"/>
        <rect x="8" y="18" width="16" height="5" rx="2" fill="#52525b"/>
      </svg>
      <h1 class="text-lg font-mono tracking-[0.3em] uppercase text-zinc-300 mb-3">LQR Control Lab</h1>
      <p class="text-[11px] font-mono text-zinc-600">
        {wasmError ? `Error: ${wasmError}` : 'Initialising physics engine\u2026'}
      </p>
    </div>
  {/if}
</div>
