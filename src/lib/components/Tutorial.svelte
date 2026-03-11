<script lang="ts">
  import { createEventDispatcher, onMount } from 'svelte';
  import { tweened } from 'svelte/motion';
  import { cubicOut } from 'svelte/easing';

  const dispatch = createEventDispatcher<{ close: void }>();

  let step = 0;

  interface TutorialStep {
    target?: string;
    title: string;
    body: string;
    position?: 'top' | 'bottom' | 'left' | 'right';
  }

  const steps: TutorialStep[] = [
    {
      title: 'Welcome to VEO-SIM',
      body: "This workbench simulates an inverted pendulum controlled by LQR and energy-based swingup. Let's walk through the interface.",
    },
    {
      target: 'start-btn',
      title: 'Start / Pause',
      body: 'Click START to begin the simulation. The pendulum swings up from rest, then the controller catches it upright.',
      position: 'bottom',
    },
    {
      target: 'mode-badge',
      title: 'Controller Mode',
      body: 'Shows which controller is active: SWG (energy swingup) while gaining energy, LQR (linear-quadratic regulator) once near upright.',
      position: 'bottom',
    },
    {
      target: 'viewport',
      title: '3D Viewport',
      body: 'The live simulation. Click and drag to orbit the camera, scroll to zoom, right-drag to pan.',
      position: 'bottom',
    },
    {
      target: 'telemetry',
      title: 'Telemetry',
      body: 'Real-time charts: cart position (blue), pendulum angle (green), and controller mode (orange).',
      position: 'top',
    },
    {
      target: 'geometry',
      title: 'Geometry Parameters',
      body: 'Adjust physical properties: cart mass (M), pole mass (m), and pole length (l). Changes take effect immediately.',
      position: 'left',
    },
    {
      target: 'lqr',
      title: 'LQR Weights',
      body: "Tune the Q and R matrices. Higher Q penalises state deviations; higher R penalises control effort. Use Bryson's Rule for intuitive max-deviation sliders.",
      position: 'left',
    },
    {
      target: 'stress-test',
      title: 'Stress Test',
      body: 'Set a force with the slider, then click POKE (LQR mode only) to apply an impulse and test robustness.',
      position: 'left',
    },
    {
      target: 'presets',
      title: 'Presets',
      body: 'Save and load parameter presets. Click a name to load it, or type a name and hit SAVE to store current settings.',
      position: 'right',
    },
  ];

  $: current = steps[step];

  const spotX = tweened(0, { duration: 350, easing: cubicOut });
  const spotY = tweened(0, { duration: 350, easing: cubicOut });
  const spotW = tweened(300, { duration: 350, easing: cubicOut });
  const spotH = tweened(150, { duration: 350, easing: cubicOut });

  function updateSpotlight() {
    if (!current.target) {
      spotX.set(window.innerWidth / 2 - 150);
      spotY.set(window.innerHeight / 2 - 75);
      spotW.set(300);
      spotH.set(150);
      return;
    }
    const el = document.querySelector(`[data-tutorial="${current.target}"]`);
    if (el) {
      const r = el.getBoundingClientRect();
      const pad = 8;
      spotX.set(r.left - pad);
      spotY.set(r.top - pad);
      spotW.set(r.width + pad * 2);
      spotH.set(r.height + pad * 2);
    }
  }

  $: step, typeof window !== 'undefined' && updateSpotlight();

  onMount(() => {
    updateSpotlight();
    const onResize = () => updateSpotlight();
    window.addEventListener('resize', onResize);
    return () => window.removeEventListener('resize', onResize);
  });

  function next() {
    if (step < steps.length - 1) step++;
    else dispatch('close');
  }
  function prev() {
    if (step > 0) step--;
  }

  // Tooltip box size estimate for overflow clamping
  const TIP_W = 280;
  const TIP_H = 170;
  const MARGIN = 12;

  function clampX(x: number): number {
    return Math.max(MARGIN, Math.min(x, window.innerWidth - TIP_W - MARGIN));
  }
  function clampY(y: number): number {
    return Math.max(MARGIN, Math.min(y, window.innerHeight - TIP_H - MARGIN));
  }

  $: tooltipStyle = computeTooltipStyle(current.position, $spotX, $spotY, $spotW, $spotH);

  function computeTooltipStyle(
    pos: string | undefined,
    sx: number, sy: number, sw: number, sh: number
  ): string {
    const gap = 16;
    const base = 'min-width:220px;max-width:300px;';
    if (!pos || !current.target) {
      return `left:50%;top:50%;transform:translate(-50%,-50%);${base}`;
    }
    let left: number, top: number;
    switch (pos) {
      case 'bottom':
        left = clampX(sx + sw / 2 - TIP_W / 2);
        top  = clampY(sy + sh + gap);
        break;
      case 'top':
        left = clampX(sx + sw / 2 - TIP_W / 2);
        top  = clampY(sy - gap - TIP_H);
        break;
      case 'left':
        left = clampX(sx - gap - TIP_W);
        top  = clampY(sy + sh / 2 - TIP_H / 2);
        break;
      case 'right':
        left = clampX(sx + sw + gap);
        top  = clampY(sy + sh / 2 - TIP_H / 2);
        break;
      default:
        return `left:50%;top:50%;transform:translate(-50%,-50%);${base}`;
    }
    return `left:${left}px;top:${top}px;${base}`;
  }
</script>

<!-- svelte-ignore a11y-click-events-have-key-events a11y-no-static-element-interactions -->
<div class="fixed inset-0 z-50" on:click|self={() => dispatch('close')}>
  <!-- Dark overlay with spotlight hole -->
  <svg class="absolute inset-0 w-full h-full pointer-events-none">
    <defs>
      <mask id="tut-mask">
        <rect width="100%" height="100%" fill="white" />
        <rect
          x={$spotX} y={$spotY}
          width={$spotW} height={$spotH}
          rx="8" ry="8"
          fill="black"
        />
      </mask>
    </defs>
    <rect width="100%" height="100%" fill="rgba(0,0,0,0.75)" mask="url(#tut-mask)" />
  </svg>

  <!-- Spotlight border glow -->
  <div
    class="absolute rounded-lg pointer-events-none"
    style="left:{$spotX}px;top:{$spotY}px;width:{$spotW}px;height:{$spotH}px;
           box-shadow:0 0 0 2px rgba(249,115,22,0.5),0 0 20px rgba(249,115,22,0.2);"
  />

  <!-- Tooltip card -->
  <div
    class="absolute z-[60] bg-[#0a0a0d] border border-zinc-700 rounded-lg p-4 shadow-2xl pointer-events-auto"
    style={tooltipStyle}
  >
    <!-- Explicit close button (TODO 3) -->
    <button
      on:click={() => dispatch('close')}
      class="absolute top-2 right-2 w-5 h-5 flex items-center justify-center rounded
             text-zinc-500 hover:text-zinc-200 hover:bg-zinc-800 transition-colors text-[11px]"
      aria-label="Close tutorial"
    >&#x2715;</button>

    <p class="text-xs font-mono tracking-widest text-orange-400 uppercase mb-1 pr-6">{current.title}</p>
    <p class="text-xs text-zinc-400 leading-relaxed mb-3">{current.body}</p>
    <div class="flex items-center justify-between">
      <span class="text-[10px] text-zinc-600 font-mono">{step + 1} / {steps.length}</span>
      <div class="flex gap-1.5">
        {#if step > 0}
          <button
            on:click={prev}
            class="px-3 py-1 text-[11px] font-mono bg-zinc-800 hover:bg-zinc-700 border border-zinc-700 rounded transition-colors"
          >PREV</button>
        {/if}
        <button
          on:click={next}
          class="px-3 py-1 text-[11px] font-mono bg-orange-500 hover:bg-orange-400 border border-orange-400 text-white rounded transition-colors"
        >{step === steps.length - 1 ? 'DONE' : 'NEXT'}</button>
      </div>
    </div>
  </div>
</div>
