<script lang="ts">
  import { HTML } from '@threlte/extras';
  import { tweened } from 'svelte/motion';
  import { backOut, cubicIn, linear } from 'svelte/easing';
  import { onMount } from 'svelte';

  export let bobX: number;
  export let bobY: number;
  // dir > 0 → approaches from left, finger points right
  // dir < 0 → approaches from right, finger points left
  export let dir: number;

  // Render the 24×24 viewBox at 3× → 72×72 px.
  // Lucide pointer finger tip is at (8, 2) in viewBox → (24, 6) in rendered pixels.
  //
  // CSS transform on the SVG is "rotate(r) scaleX(-1)".
  // In CSS, rightmost transform applies first, so the order is:
  //   1. scaleX(-1) around centre (36,36): (24,6) → (48,6)
  //   2a. rotate(-90°) CCW: (48,6) → (72−6, 48) = (66, 48)  [right-pointing]
  //   2b. rotate(+90°) CW:  (48,6) → (6, 72−48) = (6,  24)  [left-pointing]
  const SIZE = 72;
  const TIP_RIGHT = { x: 66, y: 48 } as const;
  const TIP_LEFT  = { x: 6,  y: 24 } as const;

  $: tip      = dir > 0 ? TIP_RIGHT : TIP_LEFT;
  $: rotation = dir > 0 ? -90 : 90;

  // xOffset: extra pixels on top of the base tip-aligned translate.
  //   dir > 0: start far left (−200), settle at 0 → tip at bob
  //   dir < 0: start far right (+200), settle at 0 → tip at bob
  const xOffset = tweened(dir > 0 ? -200 : 200, { duration: 0 });
  const opacity  = tweened(0,                    { duration: 0 });

  onMount(async () => {
    // Approach — backOut gives a springy overshoot so the finger visibly "pokes" past the bob
    opacity.set(1, { duration: 220, easing: linear });
    await xOffset.set(0, { duration: 800, easing: backOut });

    // Brief impact pause
    await new Promise<void>(r => setTimeout(r, 160));

    // Retract
    opacity.set(0, { duration: 440, easing: linear });
    xOffset.set(dir > 0 ? 130 : -130, { duration: 440, easing: cubicIn });
  });

  // Translate so the rotated tip lands exactly on the HTML anchor (= bob world position).
  $: tx = -tip.x + $xOffset;
  $: ty = -tip.y;
</script>

<!--
  HTML positions its content at the 3D world position projected to 2D screen space.
  The inner transform aligns the finger tip to that anchor point.
-->
<HTML position={[bobX, bobY, 0]}>
  <div
    style:transform="translate({tx}px, {ty}px)"
    style:opacity={$opacity}
    style:will-change="transform, opacity"
    style:pointer-events="none"
    style:filter="drop-shadow(0 0 4px #fff) drop-shadow(0 0 12px #fff) drop-shadow(0 0 28px rgba(200,220,255,0.6))"
  >
    <svg
      width={SIZE}
      height={SIZE}
      viewBox="0 0 24 24"
      fill="none"
      stroke="white"
      stroke-width="1"
      stroke-linecap="round"
      stroke-linejoin="round"
      style:transform="rotate({rotation+180}deg) scaleX(-1)"
      style:transform-origin="center"
      style:display="block"
    >
      <path d="M22 14a8 8 0 0 1-8 8"/>
      <path d="M18 11v-1a2 2 0 0 0-2-2a2 2 0 0 0-2 2"/>
      <path d="M14 10V9a2 2 0 0 0-2-2a2 2 0 0 0-2 2v1"/>
      <path d="M10 9.5V4a2 2 0 0 0-2-2a2 2 0 0 0-2 2v10"/>
      <path d="M18 11a2 2 0 1 1 4 0v3a8 8 0 0 1-8 8h-2c-2.8 0-4.5-.86-5.99-2.34l-3.6-3.6a2 2 0 0 1 2.83-2.82L7 15"/>
    </svg>
  </div>
</HTML>
