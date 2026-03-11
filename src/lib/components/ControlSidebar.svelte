<script lang="ts">
  import { createEventDispatcher } from 'svelte';
  import type { SimParams } from '$lib/types';
  import katex from 'katex';
  import 'katex/dist/katex.min.css';

  const brysonQEq = katex.renderToString(
    'Q_{ii} = \\dfrac{1}{x_{i,\\text{max}}^{2}}',
    { throwOnError: false, displayMode: false }
  );
  const brysonREq = katex.renderToString(
    'R = \\dfrac{1}{u_{\\text{max}}^{2}}',
    { throwOnError: false, displayMode: false }
  );

  export let params: SimParams;
  export let mode: number = 0;
  export let width = 288; // px — controlled by parent for resizing

  const dispatch = createEventDispatcher<{
    change: SimParams;
    poke: number;
    release: void;
  }>();

  // Local copy for the sliders
  let local = { ...params };
  $: local = { ...params };

  function onInput(key: keyof SimParams, value: number) {
    local = { ...local, [key]: value };
    dispatch('change', { ...local });
  }

  let openSections = { geometry: true, lqr: true, swingup: true, stress: true };

  let pokeForce = 4.0;

  function poke() {
    dispatch('poke', pokeForce);
  }

  // ── LQR cost method ────────────────────────────────────────
  type LqrMethod = 'direct' | 'bryson';
  let lqrMethod: LqrMethod = 'direct';

  // Bryson's rule: max-deviation sliders → Q/R = 1/max²
  let bryson = {
    b_p:     0.5,   // max position deviation (m)
    b_pdot:  2.0,   // max velocity (m/s)
    b_theta: 0.2,   // max angle deviation (rad)
    b_tdot:  2.0,   // max angular velocity (rad/s)
    b_u:     20.0   // max control force (N)
  };

  function applyBryson() {
    const q1 = 1 / (bryson.b_p     * bryson.b_p);
    const q2 = 1 / (bryson.b_pdot  * bryson.b_pdot);
    const q3 = 1 / (bryson.b_theta * bryson.b_theta);
    const q4 = 1 / (bryson.b_tdot  * bryson.b_tdot);
    const r  = 1 / (bryson.b_u     * bryson.b_u);
    local = { ...local, q1, q2, q3, q4, r };
    dispatch('change', { ...local });
  }

  function onBrysonInput(key: keyof typeof bryson, value: number) {
    bryson = { ...bryson, [key]: value };
    applyBryson();
  }

  // When method changes, sync values
  $: if (lqrMethod === 'bryson') applyBryson();

  // ── Slider metadata ────────────────────────────────────────
  type SliderDef = { key: keyof SimParams; label: string; min: number; max: number; step: number; unit: string; tooltip: string };

  const geometrySliders: SliderDef[] = [
    { key: 'M',      label: 'M  cart mass',   min: 0.2,  max: 5.0,   step: 0.05, unit: 'kg', tooltip: 'Mass of the cart platform that slides along the rail' },
    { key: 'm',      label: 'm  pole mass',   min: 0.05, max: 2.0,   step: 0.05, unit: 'kg', tooltip: 'Mass of the pendulum rod (uniform distribution)' },
    { key: 'l',      label: 'l  length',      min: 0.2,  max: 1.5,   step: 0.05, unit: 'm',  tooltip: 'Length of the pendulum rod from pivot to tip' }
  ];

  const lqrSliders: SliderDef[] = [
    { key: 'q1', label: 'Q₁  position',  min: 0.1, max: 500,  step: 0.5,  unit: '', tooltip: 'Penalises cart displacement from centre — higher values keep the cart near the origin' },
    { key: 'q2', label: 'Q₂  velocity',  min: 0.1, max: 100,  step: 0.1,  unit: '', tooltip: 'Penalises cart velocity — higher values reduce cart oscillation' },
    { key: 'q3', label: 'Q₃  angle',     min: 1.0, max: 1000, step: 1.0,  unit: '', tooltip: 'Penalises pendulum angle deviation from upright — the dominant balancing weight' },
    { key: 'q4', label: 'Q₄  ang. vel',  min: 0.1, max: 200,  step: 0.5,  unit: '', tooltip: 'Penalises angular velocity — higher values damp pendulum oscillation' },
    { key: 'r',  label: 'R   control',   min: 0.01, max: 10,  step: 0.01, unit: '', tooltip: 'Control effort penalty — higher values limit the maximum force the controller applies' }
  ];

  type BrysonSliderDef = { key: keyof typeof bryson; label: string; min: number; max: number; step: number; unit: string; tooltip: string };
  const brysonSliders: BrysonSliderDef[] = [
    { key: 'b_p',     label: 'max |p|',    min: 0.05, max: 5.0,  step: 0.05, unit: 'm',   tooltip: 'Maximum acceptable cart position deviation from centre' },
    { key: 'b_pdot',  label: 'max |ṗ|',   min: 0.1,  max: 10.0, step: 0.1,  unit: 'm/s', tooltip: 'Maximum acceptable cart velocity' },
    { key: 'b_theta', label: 'max |θ|',    min: 0.01, max: 1.0,  step: 0.01, unit: 'rad', tooltip: 'Maximum acceptable pendulum angle deviation from upright' },
    { key: 'b_tdot',  label: 'max |θ̇|',  min: 0.1,  max: 10.0, step: 0.1,  unit: 'r/s', tooltip: 'Maximum acceptable pendulum angular velocity' },
    { key: 'b_u',     label: 'max |u|',    min: 1.0,  max: 50.0, step: 0.5,  unit: 'N',   tooltip: 'Maximum acceptable control force applied to cart' }
  ];

  const swingupSliders: SliderDef[] = [
    { key: 'k_swing', label: 'k  gain', min: 0.5, max: 20.0, step: 0.5, unit: '', tooltip: 'Energy-based swing-up gain — higher values swing the pendulum up more aggressively' }
  ];

</script>

<aside class="flex flex-col border-l border-zinc-800 bg-[#0a0a0d] overflow-y-auto shrink-0" style:width="{width}px">
  <div class="px-4 py-3 border-b border-zinc-800">
    <span class="text-[10px] tracking-widest text-zinc-500 uppercase">Control Panel</span>
  </div>

  <div class="flex-1 px-4 py-3 space-y-5 overflow-y-auto">

    <!-- ── Geometry ───────────────────────────────────────── -->
    <section data-tutorial="geometry">
      <button
        on:click={() => (openSections.geometry = !openSections.geometry)}
        class="flex items-center justify-between w-full mb-2 group cursor-pointer"
      >
        <p class="text-[10px] tracking-widest text-zinc-500 uppercase group-hover:text-zinc-400 transition-colors">Geometry</p>
        <span class="text-[10px] text-zinc-600 transition-transform" class:rotate-180={openSections.geometry}>▾</span>
      </button>
      {#if openSections.geometry}
      {#each geometrySliders as s}
        <div class="mb-3" title={s.tooltip}>
          <div class="flex justify-between text-xs mb-1">
            <span class="text-zinc-400 font-mono">{s.label}</span>
            <span class="text-orange-400 font-mono tabular-nums">
              {local[s.key].toFixed(s.step < 1 ? 2 : 1)}{s.unit}
            </span>
          </div>
          <input
            type="range"
            class="w-full"
            min={s.min}
            max={s.max}
            step={s.step}
            value={local[s.key]}
            title={s.tooltip}
            on:input={(e) => onInput(s.key, +e.currentTarget.value)}
            on:change={() => dispatch('release')}
          />
        </div>
      {/each}
      {/if}
    </section>

    <div class="border-t border-zinc-800" />

    <!-- ── LQR Weights ────────────────────────────────────── -->
    <section data-tutorial="lqr">
      <button
        on:click={() => (openSections.lqr = !openSections.lqr)}
        class="flex items-center justify-between w-full mb-2 group cursor-pointer"
      >
        <p class="text-[10px] tracking-widest text-zinc-500 uppercase group-hover:text-zinc-400 transition-colors">LQR Weights</p>
        <span class="text-[10px] text-zinc-600 transition-transform" class:rotate-180={openSections.lqr}>▾</span>
      </button>
      {#if openSections.lqr}
      <div class="flex items-center justify-between mb-2">
        <span></span>
        <select
          bind:value={lqrMethod}
          class="text-[10px] font-mono bg-zinc-900 border border-zinc-700 rounded px-1.5 py-0.5 text-zinc-400 focus:outline-none focus:border-orange-500/60 cursor-pointer"
        >
          <option value="direct">Direct Q/R</option>
          <option value="bryson">Bryson's Rule</option>
        </select>
      </div>

      {#if lqrMethod === 'direct'}
        {#each lqrSliders as s}
          <div class="mb-3" title={s.tooltip}>
            <div class="flex justify-between text-xs mb-1">
              <span class="text-zinc-400 font-mono">{s.label}</span>
              <span class="text-orange-400 font-mono tabular-nums">
                {local[s.key].toFixed(s.step < 0.1 ? 3 : 1)}
              </span>
            </div>
            <input
              type="range"
              class="w-full"
              min={s.min}
              max={s.max}
              step={s.step}
              value={local[s.key]}
              title={s.tooltip}
              on:input={(e) => onInput(s.key, +e.currentTarget.value)}
              on:change={() => dispatch('release')}
            />
          </div>
        {/each}
      {:else}
        <div class="flex items-center gap-3 mb-2 text-zinc-500" style="font-size:0.9em;">
          <span>{@html brysonQEq}</span>
          <span class="text-zinc-700">·</span>
          <span>{@html brysonREq}</span>
        </div>
        {#each brysonSliders as s}
          <div class="mb-3" title={s.tooltip}>
            <div class="flex justify-between text-xs mb-1">
              <span class="text-zinc-400 font-mono">{s.label}</span>
              <span class="text-orange-400 font-mono tabular-nums">
                {bryson[s.key].toFixed(2)}{s.unit}
              </span>
            </div>
            <input
              type="range"
              class="w-full"
              min={s.min}
              max={s.max}
              step={s.step}
              value={bryson[s.key]}
              title={s.tooltip}
              on:input={(e) => onBrysonInput(s.key, +e.currentTarget.value)}
              on:change={() => dispatch('release')}
            />
          </div>
        {/each}
      {/if}
      {/if}
    </section>

    <div class="border-t border-zinc-800" />

    <!-- ── Swingup ─────────────────────────────────────────── -->
    <section>
      <button
        on:click={() => (openSections.swingup = !openSections.swingup)}
        class="flex items-center justify-between w-full mb-2 group cursor-pointer"
      >
        <p class="text-[10px] tracking-widest text-zinc-500 uppercase group-hover:text-zinc-400 transition-colors">Swing-up</p>
        <span class="text-[10px] text-zinc-600 transition-transform" class:rotate-180={openSections.swingup}>▾</span>
      </button>
      {#if openSections.swingup}
      {#each swingupSliders as s}
        <div class="mb-3" title={s.tooltip}>
          <div class="flex justify-between text-xs mb-1">
            <span class="text-zinc-400 font-mono">{s.label}</span>
            <span class="text-orange-400 font-mono tabular-nums">
              {local[s.key].toFixed(1)}
            </span>
          </div>
          <input
            type="range"
            class="w-full"
            min={s.min}
            max={s.max}
            step={s.step}
            value={local[s.key]}
            title={s.tooltip}
            on:input={(e) => onInput(s.key, +e.currentTarget.value)}
          />
        </div>
      {/each}
      {/if}
    </section>

    <div class="border-t border-zinc-800" />

    <!-- ── Stress Test ─────────────────────────────────────── -->
    <section data-tutorial="stress-test">
      <button
        on:click={() => (openSections.stress = !openSections.stress)}
        class="flex items-center justify-between w-full mb-2 group cursor-pointer"
      >
        <p class="text-[10px] tracking-widest text-zinc-500 uppercase group-hover:text-zinc-400 transition-colors">Stress Test</p>
        <span class="text-[10px] text-zinc-600 transition-transform" class:rotate-180={openSections.stress}>▾</span>
      </button>
      {#if openSections.stress}
      <div class="mb-3" title="Horizontal impulse applied directly to the pendulum bob">
        <div class="flex justify-between text-xs mb-1">
          <span class="text-zinc-400 font-mono">Force</span>
          <span class="text-orange-400 font-mono tabular-nums">
            {pokeForce > 0 ? '→' : pokeForce < 0 ? '←' : '·'} {Math.abs(pokeForce).toFixed(1)} N
          </span>
        </div>
        <input
          type="range"
          class="w-full"
          min={-20}
          max={20}
          step={0.5}
          bind:value={pokeForce}
          title="Horizontal impulse applied directly to the pendulum bob"
        />
      </div>
      <button
        on:click={poke}
        disabled={mode !== 1}
        title={mode === 1 ? 'Apply a disturbance impulse to the pendulum bob' : 'Only available when LQR controller is active'}
        class="w-full py-2 text-xs font-mono border rounded transition-colors"
        class:bg-zinc-800={mode === 1}
        class:hover:bg-zinc-700={mode === 1}
        class:border-zinc-700={mode === 1}
        class:hover:border-orange-500={mode === 1}
        class:bg-zinc-900={mode !== 1}
        class:border-zinc-800={mode !== 1}
        class:text-zinc-600={mode !== 1}
        class:cursor-not-allowed={mode !== 1}
      >
        {mode === 1 ? 'POKE' : 'POKE — LQR only'}
      </button>
      {/if}
    </section>

  </div>
</aside>
