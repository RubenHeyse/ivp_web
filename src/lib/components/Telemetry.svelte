<script lang="ts">
  import {
    Chart,
    LineController,
    LineElement,
    PointElement,
    LinearScale,
    CategoryScale,
    Legend,
    Tooltip
  } from 'chart.js';
  import { onMount } from 'svelte';
  import type { SimState } from '$lib/types';

  Chart.register(LineController, LineElement, PointElement, LinearScale, CategoryScale, Legend, Tooltip);

  const WINDOW = 400;

  let canvas: HTMLCanvasElement;
  let chart: Chart;
  let frameIdx = 0;

  // Dataset visibility state
  type DatasetKey = 'position' | 'angle' | 'force' | 'mode';
  let visible: Record<DatasetKey, boolean> = {
    position: true,
    angle: true,
    force: true,
    mode: true
  };

  const datasetMeta: { key: DatasetKey; label: string; color: string }[] = [
    { key: 'position', label: 'p (m)',  color: '#60a5fa' },
    { key: 'angle',    label: 'θ (°)',  color: '#34d399' },
    { key: 'force',    label: 'u (N)',  color: '#f472b6' },
    { key: 'mode',     label: 'Mode',   color: '#f97316' }
  ];

  function toggleDataset(key: DatasetKey) {
    visible[key] = !visible[key];
    if (!chart) return;
    const idx = datasetMeta.findIndex((d) => d.key === key);
    if (idx >= 0) {
      chart.setDatasetVisibility(idx, visible[key]);
      chart.update('none');
    }
  }

  onMount(() => {
    chart = new Chart(canvas, {
      type: 'line',
      data: {
        labels: [] as number[],
        datasets: [
          {
            label: 'p (m)',
            data: [] as number[],
            borderColor: '#60a5fa',
            borderWidth: 1.5,
            pointRadius: 0,
            tension: 0.1
          },
          {
            label: 'θ (°)',
            data: [] as number[],
            borderColor: '#34d399',
            borderWidth: 1.5,
            pointRadius: 0,
            tension: 0.1
          },
          {
            label: 'u (N)',
            data: [] as number[],
            borderColor: '#f472b6',
            borderWidth: 1.5,
            pointRadius: 0,
            tension: 0.1,
            yAxisID: 'yForce'
          },
          {
            label: 'Mode',
            data: [] as number[],
            borderColor: '#f97316',
            borderWidth: 1.5,
            pointRadius: 0,
            stepped: true,
            yAxisID: 'yMode'
          }
        ]
      },
      options: {
        animation: false,
        responsive: true,
        maintainAspectRatio: false,
        interaction: { mode: 'index', intersect: false },
        scales: {
          x: {
            display: false
          },
          y: {
            position: 'left',
            min: -180,
            max: 180,
            grid: { color: '#27272a' },
            ticks: { color: '#71717a', font: { size: 10, family: 'monospace' } },
            border: { color: '#3f3f46' }
          },
          yForce: {
            position: 'left',
            min: -60,
            max: 60,
            display: false,
            grid: { display: false }
          },
          yMode: {
            position: 'right',
            min: -0.2,
            max: 1.2,
            grid: { display: false },
            ticks: {
              color: '#71717a',
              font: { size: 10, family: 'monospace' },
              callback: (v) => (v === 0 ? 'SWG' : v === 1 ? 'LQR' : '')
            },
            border: { color: '#3f3f46' }
          }
        },
        plugins: {
          legend: { display: false },
          tooltip: {
            backgroundColor: '#18181b',
            borderColor: '#3f3f46',
            borderWidth: 1,
            titleColor: '#71717a',
            bodyColor: '#d4d4d8',
            bodyFont: { family: 'monospace' }
          }
        }
      }
    });

    return () => chart.destroy();
  });

  // Called imperatively from the game loop (avoids store subscription overhead)
  export function addPoint(state: SimState, idx: number): void {
    if (!chart) return;

    const labels = chart.data.labels as number[];
    labels.push(idx);
    (chart.data.datasets[0].data as number[]).push(state.p);
    (chart.data.datasets[1].data as number[]).push(state.theta * (180 / Math.PI));
    (chart.data.datasets[2].data as number[]).push(state.u);
    (chart.data.datasets[3].data as number[]).push(state.mode);

    if (labels.length > WINDOW) {
      labels.shift();
      chart.data.datasets.forEach((d) => (d.data as number[]).shift());
    }

    chart.update('none');
  }

  export function clearData(): void {
    if (!chart) return;
    frameIdx = 0;
    chart.data.labels = [];
    chart.data.datasets.forEach((d) => (d.data = []));
    chart.update('none');
  }
</script>

<div class="flex flex-col w-full h-full gap-1">
  <!-- Filter toggles -->
  <div class="flex items-center gap-2 shrink-0">
    {#each datasetMeta as d}
      <button
        on:click={() => toggleDataset(d.key)}
        class="flex items-center gap-1.5 px-2 py-0.5 text-[10px] font-mono rounded border transition-colors"
        style:border-color={visible[d.key] ? d.color : '#3f3f46'}
        style:background-color={visible[d.key] ? d.color + '18' : 'transparent'}
        style:color={visible[d.key] ? d.color : '#52525b'}
      >
        <span
          class="w-2 h-2 rounded-sm shrink-0"
          style:background-color={visible[d.key] ? d.color : '#3f3f46'}
        ></span>
        {d.label}
      </button>
    {/each}
  </div>
  <!-- Chart -->
  <div class="flex-1 min-h-0">
    <canvas bind:this={canvas} />
  </div>
</div>
