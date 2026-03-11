<script lang="ts">
  import { createEventDispatcher } from 'svelte';
  import { pendulumType, controllerMode } from '$lib/stores/sim';
  import type { PendulumType } from '$lib/types';

  const dispatch = createEventDispatcher<{ close: void }>();

  function handleOverlayClick(e: MouseEvent) {
    if (e.target === e.currentTarget) dispatch('close');
  }

  function handleKeydown(e: KeyboardEvent) {
    if (e.key === 'Escape') dispatch('close');
  }
</script>

<svelte:window on:keydown={handleKeydown} />

<!-- svelte-ignore a11y-click-events-have-key-events -->
<!-- svelte-ignore a11y-no-static-element-interactions -->
<div
  class="fixed inset-0 z-40 flex items-center justify-center bg-black/70 backdrop-blur-sm"
  on:click={handleOverlayClick}
>
  <div class="w-full max-w-lg bg-[#0c0c0f] border border-zinc-800 rounded-lg shadow-2xl overflow-hidden">
    <!-- Header -->
    <div class="flex items-center justify-between px-6 py-4 border-b border-zinc-800">
      <h2 class="text-sm font-mono tracking-widest uppercase text-zinc-300">Main Menu</h2>
      <button
        on:click={() => dispatch('close')}
        class="text-zinc-500 hover:text-zinc-300 text-lg leading-none transition-colors"
      >&times;</button>
    </div>

    <div class="px-6 py-5 space-y-6">
      <!-- Pendulum Type Selection -->
      <section>
        <p class="text-[10px] tracking-widest text-zinc-500 uppercase mb-3">Pendulum Type</p>
        <div class="grid grid-cols-2 gap-3">
          <!-- Cart-Pole -->
          <button
            on:click={() => pendulumType.set('cart-pole')}
            class="flex flex-col items-center gap-2 py-4 px-3 text-[11px] font-mono rounded border transition-colors"
            class:bg-orange-500={$pendulumType === 'cart-pole'}
            class:border-orange-400={$pendulumType === 'cart-pole'}
            class:text-white={$pendulumType === 'cart-pole'}
            class:bg-zinc-900={$pendulumType !== 'cart-pole'}
            class:border-zinc-700={$pendulumType !== 'cart-pole'}
            class:text-zinc-400={$pendulumType !== 'cart-pole'}
            class:hover:border-zinc-500={$pendulumType !== 'cart-pole'}
          >
            <!-- Cart-pole wireframe SVG -->
            <svg viewBox="0 0 100 80" class="w-20 h-16" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round">
              <!-- Rail -->
              <line x1="10" y1="62" x2="90" y2="62" opacity="0.4" />
              <!-- Cart body -->
              <rect x="32" y="48" width="24" height="12" rx="2" />
              <!-- Wheels -->
              <circle cx="37" cy="64" r="3" />
              <circle cx="51" cy="64" r="3" />
              <!-- Pivot -->
              <circle cx="44" cy="48" r="1.5" fill="currentColor" />
              <!-- Pole -->
              <line x1="44" y1="48" x2="56" y2="14" stroke-width="2" />
              <!-- Bob -->
              <circle cx="56" cy="14" r="4" />
              <!-- Force arrow -->
              <line x1="60" y1="54" x2="76" y2="54" stroke-width="1" opacity="0.5" />
              <polyline points="73,51 76,54 73,57" stroke-width="1" opacity="0.5" />
              <!-- Label -->
              <text x="72" y="58" font-size="6" fill="currentColor" stroke="none" opacity="0.5" font-family="monospace">F</text>
            </svg>
            <span class="font-bold">Cart-Pole</span>
            <span class="text-[9px] opacity-60">Linear rail with sliding cart</span>
          </button>

          <!-- Furuta -->
          <button
            on:click={() => pendulumType.set('furuta')}
            class="flex flex-col items-center gap-2 py-4 px-3 text-[11px] font-mono rounded border transition-colors"
            class:bg-orange-500={$pendulumType === 'furuta'}
            class:border-orange-400={$pendulumType === 'furuta'}
            class:text-white={$pendulumType === 'furuta'}
            class:bg-zinc-900={$pendulumType !== 'furuta'}
            class:border-zinc-700={$pendulumType !== 'furuta'}
            class:text-zinc-400={$pendulumType !== 'furuta'}
            class:hover:border-zinc-500={$pendulumType !== 'furuta'}
          >
            <!-- Furuta wireframe SVG -->
            <svg viewBox="0 0 100 80" class="w-20 h-16" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round">
              <!-- Base / pedestal -->
              <rect x="38" y="58" width="12" height="8" rx="1" />
              <!-- Motor hub -->
              <circle cx="44" cy="56" r="3" fill="currentColor" opacity="0.3" />
              <!-- Horizontal arm (rotary) -->
              <line x1="44" y1="54" x2="72" y2="42" stroke-width="2" />
              <!-- Elbow joint -->
              <circle cx="72" cy="42" r="2" fill="currentColor" />
              <!-- Vertical pendulum -->
              <line x1="72" y1="42" x2="78" y2="12" stroke-width="2" />
              <!-- Bob -->
              <circle cx="78" cy="12" r="4" />
              <!-- Rotation arc (torque) -->
              <path d="M 36 50 A 12 12 0 0 1 52 50" stroke-width="1" opacity="0.5" />
              <polyline points="50,47 52,50 49,52" stroke-width="1" opacity="0.5" />
              <!-- Label -->
              <text x="32" y="48" font-size="6" fill="currentColor" stroke="none" opacity="0.5" font-family="monospace">&tau;</text>
            </svg>
            <span class="font-bold">Furuta</span>
            <span class="text-[9px] opacity-60">Rotary arm with free pendulum</span>
          </button>
        </div>
      </section>

      <div class="border-t border-zinc-800" />

      <!-- Controller Mode -->
      <section>
        <p class="text-[10px] tracking-widest text-zinc-500 uppercase mb-3">Controller Mode</p>
        <div class="grid grid-cols-2 gap-2">
          <button
            on:click={() => controllerMode.set('lqr-swingup')}
            class="py-3 px-3 text-[11px] font-mono rounded border transition-colors text-left"
            class:bg-orange-500={$controllerMode === 'lqr-swingup'}
            class:border-orange-400={$controllerMode === 'lqr-swingup'}
            class:text-white={$controllerMode === 'lqr-swingup'}
            class:bg-zinc-900={$controllerMode !== 'lqr-swingup'}
            class:border-zinc-700={$controllerMode !== 'lqr-swingup'}
            class:text-zinc-400={$controllerMode !== 'lqr-swingup'}
            class:hover:border-zinc-500={$controllerMode !== 'lqr-swingup'}
          >
            <span class="block font-bold mb-1">LQR + Swing-Up</span>
            <span class="block text-[9px] opacity-70">
              Energy-based swing-up transitions to LQR balancing. Starts hanging.
            </span>
          </button>
          <button
            on:click={() => controllerMode.set('lqr-only')}
            class="py-3 px-3 text-[11px] font-mono rounded border transition-colors text-left"
            class:bg-orange-500={$controllerMode === 'lqr-only'}
            class:border-orange-400={$controllerMode === 'lqr-only'}
            class:text-white={$controllerMode === 'lqr-only'}
            class:bg-zinc-900={$controllerMode !== 'lqr-only'}
            class:border-zinc-700={$controllerMode !== 'lqr-only'}
            class:text-zinc-400={$controllerMode !== 'lqr-only'}
            class:hover:border-zinc-500={$controllerMode !== 'lqr-only'}
          >
            <span class="block font-bold mb-1">LQR Only</span>
            <span class="block text-[9px] opacity-70">
              Starts near upright. Pure LQR balancing without swing-up phase.
            </span>
          </button>
        </div>
      </section>
    </div>

    <!-- Footer -->
    <div class="px-6 py-4 border-t border-zinc-800 flex justify-end">
      <button
        on:click={() => dispatch('close')}
        class="px-6 py-2 text-[11px] font-mono bg-orange-500 hover:bg-orange-400 text-white rounded border border-orange-400 transition-colors"
      >DONE</button>
    </div>
  </div>
</div>
