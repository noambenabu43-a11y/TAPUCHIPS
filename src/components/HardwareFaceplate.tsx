import React, { useRef, useCallback } from 'react';

interface HardwareFaceplateProps {
  effect: number;          // 0.0 .. 10.0
  dryWet: number;          // 0.0 .. 100.0
  bypass: boolean;         // false = active (lamp bright), true = bypassed (lamp dim)
  delayChain: boolean;     // true = ON (LED bright), false = OFF (LED dim)
  autoGain: boolean;       // true = volume leveling ON (LED bright), false = OFF
  panRate: number;         // 0.10 .. 10.0 Hz (default 2.314 Hz)
  reverbIn: number;        // 0 .. 100 % (default 100%)
  onEffectChange: (value: number) => void;
  onDryWetChange: (value: number) => void;
  onBypassToggle: () => void;
  onDelayChainToggle: () => void;
  onAutoGainToggle: () => void;
  onPanRateChange: (value: number) => void;
  onReverbInChange: (value: number) => void;
}

const PAN_MIN = 0.1;
const PAN_MAX = 10.0;
const PAN_SKEW = 0.48;

function panRateToNorm(hz: number): number {
  const linear = Math.max(0, Math.min(1, (hz - PAN_MIN) / (PAN_MAX - PAN_MIN)));
  return Math.pow(linear, PAN_SKEW);
}

function normToPanRate(norm: number): number {
  const n = Math.max(0, Math.min(1, norm));
  const val = PAN_MIN + (PAN_MAX - PAN_MIN) * Math.pow(n, 1 / PAN_SKEW);
  return Math.round(val * 1000) / 1000;
}

const DEG_TO_RAD = Math.PI / 180;
const START_ANGLE = -135; // 7:30 o'clock relative to 12 o'clock (0 deg)
const END_ANGLE = 135;    // 4:30 o'clock relative to 12 o'clock

function polarToCartesian(cx: number, cy: number, r: number, angleDegFromTop: number) {
  const rad = angleDegFromTop * DEG_TO_RAD;
  return {
    x: cx + r * Math.sin(rad),
    y: cy - r * Math.cos(rad),
  };
}

function describeArc(cx: number, cy: number, r: number, startDeg: number, endDeg: number) {
  if (Math.abs(endDeg - startDeg) < 0.2) return '';
  const start = polarToCartesian(cx, cy, r, startDeg);
  const end = polarToCartesian(cx, cy, r, endDeg);
  const largeArc = endDeg - startDeg > 180 ? 1 : 0;
  return `M ${start.x.toFixed(2)} ${start.y.toFixed(2)} A ${r} ${r} 0 ${largeArc} 1 ${end.x.toFixed(2)} ${end.y.toFixed(2)}`;
}

function HexScrew({ cx, cy, r }: { cx: number; cy: number; r: number }) {
  const hr = r * 0.45;
  const pts = Array.from({ length: 6 }, (_, i) => {
    const a = (Math.PI / 6) + i * (Math.PI / 3);
    return `${(cx + Math.cos(a) * hr).toFixed(2)},${(cy + Math.sin(a) * hr).toFixed(2)}`;
  }).join(' ');

  return (
    <g>
      <circle cx={cx} cy={cy} r={r * 1.18} fill="#050507" />
      <circle cx={cx} cy={cy} r={r} fill="url(#screwRim)" />
      <circle cx={cx} cy={cy} r={r * 0.78} fill="url(#screwCap)" />
      <polygon points={pts} fill="#040507" stroke="#484b52" strokeWidth="0.7" />
    </g>
  );
}

function FacetedPilotLamp({ cx, cy, r, isLit }: { cx: number; cy: number; r: number; isLit: boolean }) {
  const gemR = r * 0.72;
  const midR = gemR * 0.62;
  const tableR = gemR * 0.30;
  const sides = 8;

  const pt = (rad: number, ang: number) => ({
    x: cx + Math.cos(ang) * rad,
    y: cy + Math.sin(ang) * rad,
  });

  const knurls = Array.from({ length: 40 }, (_, i) => {
    const a = (i / 40) * Math.PI * 2;
    return {
      x1: cx + Math.cos(a) * r * 0.84,
      y1: cy + Math.sin(a) * r * 0.84,
      x2: cx + Math.cos(a) * r * 0.99,
      y2: cy + Math.sin(a) * r * 0.99,
      bright: i % 2 === 1,
    };
  });

  const facets = Array.from({ length: sides }, (_, i) => {
    const a0 = (i / sides) * Math.PI * 2 - Math.PI / 8;
    const a1 = ((i + 1) / sides) * Math.PI * 2 - Math.PI / 8;
    const aMid = 0.5 * (a0 + a1);
    const pG0 = pt(gemR, a0);
    const pG1 = pt(gemR, a1);
    const pM = pt(midR, aMid);
    const pT0 = pt(tableR, a0);
    const pT1 = pt(tableR, a1);
    const shade = 0.5 + 0.5 * Math.sin(aMid * 2 - 0.8);

    const outerColor = isLit
      ? shade > 0.5 ? '#c40914' : '#ff3a29'
      : shade > 0.5 ? '#26070a' : '#4a1216';
    const innerColor = isLit
      ? shade > 0.5 ? '#ff7c4d' : '#d6111c'
      : shade > 0.5 ? '#3a0d11' : '#57181d';

    return {
      outer: `${pG0.x},${pG0.y} ${pG1.x},${pG1.y} ${pM.x},${pM.y}`,
      inner: `${pM.x},${pM.y} ${pG1.x},${pG1.y} ${pT1.x},${pT1.y} ${pT0.x},${pT0.y}`,
      outerColor,
      innerColor,
      ridge1: { x1: pT0.x, y1: pT0.y, x2: pM.x, y2: pM.y },
      ridge2: { x1: pM.x, y1: pM.y, x2: pG0.x, y2: pG0.y },
    };
  });

  return (
    <g>
      {isLit && (
        <circle
          cx={cx}
          cy={cy}
          r={r * 2.45}
          fill="url(#pilotHalo)"
          style={{ transition: 'opacity 160ms ease' }}
        />
      )}
      <circle cx={cx} cy={cy + 2} r={r * 1.07} fill="rgba(0,0,0,0.75)" />
      <circle cx={cx} cy={cy} r={r} fill="url(#chromeBezel)" />
      {knurls.map((k, idx) => (
        <line
          key={idx}
          x1={k.x1}
          y1={k.y1}
          x2={k.x2}
          y2={k.y2}
          stroke={k.bright ? 'rgba(255,255,255,0.2)' : 'rgba(0,0,0,0.5)'}
          strokeWidth="1.2"
        />
      ))}
      <circle cx={cx} cy={cy} r={r * 0.82} fill="url(#innerChromeBezel)" />
      <circle cx={cx} cy={cy} r={gemR} fill={isLit ? 'url(#rubyLit)' : 'url(#rubyDim)'} />
      {facets.map((f, idx) => (
        <g key={idx}>
          <polygon points={f.outer} fill={f.outerColor} fillOpacity="0.68" />
          <polygon points={f.inner} fill={f.innerColor} fillOpacity="0.56" />
          <line
            x1={f.ridge1.x1}
            y1={f.ridge1.y1}
            x2={f.ridge1.x2}
            y2={f.ridge1.y2}
            stroke={isLit ? 'rgba(255,215,180,0.45)' : 'rgba(150,80,85,0.22)'}
            strokeWidth="0.7"
          />
          <line
            x1={f.ridge2.x1}
            y1={f.ridge2.y1}
            x2={f.ridge2.x2}
            y2={f.ridge2.y2}
            stroke={isLit ? 'rgba(255,180,140,0.35)' : 'rgba(120,60,65,0.18)'}
            strokeWidth="0.6"
          />
        </g>
      ))}
      {isLit && <circle cx={cx} cy={cy} r={gemR * 0.56} fill="url(#pilotHotspot)" />}
      <ellipse
        cx={cx - gemR * 0.25}
        cy={cy - gemR * 0.35}
        rx={gemR * 0.28}
        ry={gemR * 0.14}
        transform={`rotate(-25 ${cx - gemR * 0.25} ${cy - gemR * 0.35})`}
        fill={isLit ? 'rgba(255,255,255,0.35)' : 'rgba(255,255,255,0.14)'}
      />
    </g>
  );
}

function HardwareToggle({
  cx,
  cy,
  r,
  isUp,
  label,
  onClick,
}: {
  cx: number;
  cy: number;
  r: number;
  isUp: boolean;
  label: string;
  onClick: () => void;
}) {
  const hexR = r * 1.16;
  const hexPts = Array.from({ length: 6 }, (_, i) => {
    const a = i * (Math.PI / 3);
    return `${(cx + Math.cos(a) * hexR).toFixed(2)},${(cy + Math.sin(a) * hexR).toFixed(2)}`;
  }).join(' ');

  const batLen = r * 1.1;
  const tipY = isUp ? cy - batLen : cy + batLen;
  const baseW = r * 0.32;
  const tipR = r * 0.37;

  return (
    <g
      onClick={onClick}
      role="switch"
      aria-checked={isUp}
      aria-label={label}
      tabIndex={0}
      onKeyDown={(e) => {
        if (e.key === ' ' || e.key === 'Enter') {
          e.preventDefault();
          onClick();
        }
      }}
      className="cursor-pointer outline-none focus-visible:opacity-90"
    >
      <circle cx={cx} cy={cy} r={r * 1.75} fill="transparent" />
      <circle cx={cx} cy={cy + 2} r={r * 1.2} fill="rgba(0,0,0,0.68)" />
      <polygon points={hexPts} fill="url(#chromeBezel)" stroke="rgba(255,255,255,0.22)" strokeWidth="1" />
      <circle cx={cx} cy={cy} r={r * 0.80} fill="url(#innerChromeBezel)" />
      <circle cx={cx} cy={cy} r={r * 0.56} fill="#07080a" />

      {/* Bat shadow */}
      <line
        x1={cx + 3}
        y1={cy + 3}
        x2={cx + 5}
        y2={tipY + (isUp ? 4 : 6)}
        stroke="rgba(0,0,0,0.6)"
        strokeWidth={baseW * 1.6}
        strokeLinecap="round"
      />
      {/* Tapered chrome shaft */}
      <polygon
        points={`${cx - baseW * 0.72},${cy} ${cx + baseW * 0.72},${cy} ${cx + tipR * 0.9},${tipY} ${cx - tipR * 0.9},${tipY}`}
        fill="url(#toggleChrome)"
      />
      {/* Ball tip */}
      <circle cx={cx} cy={tipY} r={tipR} fill="url(#toggleTip)" />
    </g>
  );
}

export const HardwareFaceplate: React.FC<HardwareFaceplateProps> = ({
  effect,
  dryWet,
  bypass,
  delayChain,
  autoGain,
  panRate,
  reverbIn,
  onEffectChange,
  onDryWetChange,
  onBypassToggle,
  onDelayChainToggle,
  onAutoGainToggle,
  onPanRateChange,
  onReverbInChange,
}) => {
  const svgRef = useRef<SVGSVGElement | null>(null);

  const dragRef = useRef<{
    target: 'effect' | 'dryWet' | 'panRate' | 'reverbIn' | null;
    lastX: number;
    lastY: number;
    currentVal: number;
  }>({ target: null, lastX: 0, lastY: 0, currentVal: 0 });

  const SLIDER_TRACK_L = 562;
  const SLIDER_TRACK_R = 708;
  const SLIDER_TRACK_W = SLIDER_TRACK_R - SLIDER_TRACK_L;

  const clientXToSvgX = useCallback((clientX: number) => {
    const svg = svgRef.current;
    if (!svg) return SLIDER_TRACK_L;
    const rect = svg.getBoundingClientRect();
    if (rect.width <= 0) return SLIDER_TRACK_L;
    return ((clientX - rect.left) / rect.width) * 800;
  }, []);

  const startDrag = useCallback(
    (target: 'effect' | 'dryWet', currentVal: number, e: React.PointerEvent<SVGGElement>) => {
      e.currentTarget.setPointerCapture(e.pointerId);
      dragRef.current = { target, lastX: e.clientX, lastY: e.clientY, currentVal };
    },
    []
  );

  const startSliderDrag = useCallback(
    (target: 'panRate' | 'reverbIn', e: React.PointerEvent<SVGGElement>) => {
      e.currentTarget.setPointerCapture(e.pointerId);
      const svgX = clientXToSvgX(e.clientX);
      const norm = Math.max(0, Math.min(1, (svgX - SLIDER_TRACK_L) / SLIDER_TRACK_W));
      if (target === 'panRate') {
        const hz = normToPanRate(norm);
        onPanRateChange(hz);
        dragRef.current = { target, lastX: e.clientX, lastY: e.clientY, currentVal: norm };
      } else {
        const pct = Math.round(norm * 1000) / 10;
        onReverbInChange(pct);
        dragRef.current = { target, lastX: e.clientX, lastY: e.clientY, currentVal: norm };
      }
    },
    [clientXToSvgX, onPanRateChange, onReverbInChange]
  );

  const onMove = useCallback(
    (e: React.PointerEvent<SVGGElement>) => {
      const st = dragRef.current;
      if (!st.target) return;
      const dy = st.lastY - e.clientY;
      const dx = e.clientX - st.lastX;
      st.lastX = e.clientX;
      st.lastY = e.clientY;

      const fine = e.shiftKey ? 0.16 : 1.0;

      if (st.target === 'effect') {
        const deltaPx = dy + dx * 0.4;
        const next = Math.max(0, Math.min(10, st.currentVal + (deltaPx / 180) * 10 * fine));
        st.currentVal = next;
        onEffectChange(Math.round(next * 100) / 100);
      } else if (st.target === 'dryWet') {
        const deltaPx = dy + dx * 0.4;
        const next = Math.max(0, Math.min(100, st.currentVal + (deltaPx / 165) * 100 * fine));
        st.currentVal = next;
        onDryWetChange(Math.round(next * 10) / 10);
      } else {
        const svg = svgRef.current;
        const scaleX = svg && svg.getBoundingClientRect().width > 0 ? 800 / svg.getBoundingClientRect().width : 1;
        const deltaNorm = ((dx * scaleX) / SLIDER_TRACK_W) * fine;
        const nextNorm = Math.max(0, Math.min(1, st.currentVal + deltaNorm));
        st.currentVal = nextNorm;
        if (st.target === 'panRate') {
          onPanRateChange(normToPanRate(nextNorm));
        } else {
          onReverbInChange(Math.round(nextNorm * 1000) / 10);
        }
      }
    },
    [onEffectChange, onDryWetChange, onPanRateChange, onReverbInChange]
  );

  const endDrag = useCallback((e: React.PointerEvent<SVGGElement>) => {
    if (dragRef.current.target) {
      dragRef.current.target = null;
      try {
        e.currentTarget.releasePointerCapture(e.pointerId);
      } catch {
        // Ignore if not captured
      }
    }
  }, []);

  const handleWheel = useCallback(
    (target: 'effect' | 'dryWet' | 'panRate' | 'reverbIn', e: React.WheelEvent<SVGGElement>) => {
      e.preventDefault();
      const dir = e.deltaY < 0 ? 1 : -1;
      const fine = e.shiftKey ? 0.2 : 1.0;
      if (target === 'effect') {
        const next = Math.max(0, Math.min(10, effect + dir * 0.25 * fine));
        onEffectChange(Math.round(next * 100) / 100);
      } else if (target === 'dryWet') {
        const next = Math.max(0, Math.min(100, dryWet + dir * 2.5 * fine));
        onDryWetChange(Math.round(next * 10) / 10);
      } else if (target === 'panRate') {
        const nextNorm = Math.max(0, Math.min(1, panRateToNorm(panRate) + dir * 0.03 * fine));
        onPanRateChange(normToPanRate(nextNorm));
      } else {
        const next = Math.max(0, Math.min(100, reverbIn + dir * 3 * fine));
        onReverbInChange(Math.round(next * 10) / 10);
      }
    },
    [effect, dryWet, panRate, reverbIn, onEffectChange, onDryWetChange, onPanRateChange, onReverbInChange]
  );

  // Knob geometry
  const effCx = 400;
  const effCy = 266;
  const effNorm = effect / 10;
  const effAngle = START_ANGLE + effNorm * (END_ANGLE - START_ANGLE);

  const mixCx = 636;
  const mixCy = 196;
  const mixNorm = dryWet / 100;
  const mixAngle = START_ANGLE + mixNorm * (END_ANGLE - START_ANGLE);

  const panNorm = panRateToNorm(panRate);
  const panThumbX = SLIDER_TRACK_L + panNorm * SLIDER_TRACK_W;
  const revNorm = Math.max(0, Math.min(1, reverbIn / 100));
  const revThumbX = SLIDER_TRACK_L + revNorm * SLIDER_TRACK_W;

  const effKnurls = Array.from({ length: 68 }, (_, i) => {
    const a = (i / 68) * Math.PI * 2;
    return {
      x1: effCx + Math.cos(a) * 74,
      y1: effCy + Math.sin(a) * 74,
      x2: effCx + Math.cos(a) * 84,
      y2: effCy + Math.sin(a) * 84,
      bright: i % 2 === 1,
    };
  });

  const mixKnurls = Array.from({ length: 34 }, (_, i) => {
    const a = (i / 34) * Math.PI * 2;
    return {
      x1: mixCx + Math.cos(a) * 33,
      y1: mixCy + Math.sin(a) * 33,
      x2: mixCx + Math.cos(a) * 38.5,
      y2: mixCy + Math.sin(a) * 38.5,
      bright: i % 2 === 1,
    };
  });

  const effIndicatorStart = polarToCartesian(effCx, effCy, 32, effAngle);
  const effIndicatorEnd = polarToCartesian(effCx, effCy, 81, effAngle);

  const mixIndicatorStart = polarToCartesian(mixCx, mixCy, 12, mixAngle);
  const mixIndicatorEnd = polarToCartesian(mixCx, mixCy, 36.5, mixAngle);

  // Pinstripe paths with concave screw cutouts matching reference image
  const headerPinstripe =
    'M 79 18 L 721 18 Q 721 40 743 40 L 743 94 L 57 94 L 57 40 Q 79 40 79 18 Z';
  const bodyPinstripe =
    'M 57 118 L 743 118 L 743 190 L 736 197 L 736 355 L 743 362 L 743 409 Q 721 409 721 431 L 79 431 Q 79 409 57 409 L 57 362 L 64 355 L 64 197 L 57 190 Z';

  return (
    <div className="relative mx-auto w-full max-w-[960px] select-none">
      <svg
        ref={svgRef}
        viewBox="0 0 800 450"
        className="w-full h-auto block rounded-[6px] shadow-[0_28px_80px_rgba(0,0,0,0.85)]"
        role="img"
        aria-label="TAPUCHIPS DELAY EFFECT Model TC-70 Hardware Control Panel"
      >
        <defs>
          {/* Faceplate gradients */}
          <radialGradient id="chassisMetal" cx="50%" cy="35%" r="70%">
            <stop offset="0%" stopColor="#282a30" />
            <stop offset="55%" stopColor="#18191d" />
            <stop offset="100%" stopColor="#0d0e11" />
          </radialGradient>

          <linearGradient id="headerMetal" x1="0%" y1="0%" x2="0%" y2="100%">
            <stop offset="0%" stopColor="#24262b" />
            <stop offset="100%" stopColor="#131418" />
          </linearGradient>

          <linearGradient id="leftRailGrad" x1="0%" y1="0%" x2="100%" y2="0%">
            <stop offset="0%" stopColor="#2a2c32" />
            <stop offset="100%" stopColor="#16171b" />
          </linearGradient>

          <linearGradient id="rightRailGrad" x1="0%" y1="0%" x2="100%" y2="0%">
            <stop offset="0%" stopColor="#16171b" />
            <stop offset="100%" stopColor="#2a2c32" />
          </linearGradient>

          <linearGradient id="screwRim" x1="0%" y1="0%" x2="100%" y2="100%">
            <stop offset="0%" stopColor="#5c6068" />
            <stop offset="100%" stopColor="#121316" />
          </linearGradient>

          <linearGradient id="screwCap" x1="0%" y1="0%" x2="100%" y2="100%">
            <stop offset="0%" stopColor="#32353b" />
            <stop offset="100%" stopColor="#0e0f12" />
          </linearGradient>

          <linearGradient id="chromeBezel" x1="0%" y1="0%" x2="100%" y2="100%">
            <stop offset="0%" stopColor="#858a94" />
            <stop offset="50%" stopColor="#3a3d44" />
            <stop offset="100%" stopColor="#15171b" />
          </linearGradient>

          <linearGradient id="innerChromeBezel" x1="0%" y1="0%" x2="100%" y2="100%">
            <stop offset="0%" stopColor="#1c1e23" />
            <stop offset="100%" stopColor="#727782" />
          </linearGradient>

          <linearGradient id="toggleChrome" x1="0%" y1="0%" x2="100%" y2="0%">
            <stop offset="0%" stopColor="#23252b" />
            <stop offset="32%" stopColor="#cfd4dc" />
            <stop offset="52%" stopColor="#ffffff" />
            <stop offset="76%" stopColor="#585d66" />
            <stop offset="100%" stopColor="#15171b" />
          </linearGradient>

          <radialGradient id="toggleTip" cx="35%" cy="32%" r="65%">
            <stop offset="0%" stopColor="#ffffff" />
            <stop offset="42%" stopColor="#949aa5" />
            <stop offset="100%" stopColor="#1b1d22" />
          </radialGradient>

          {/* Ruby pilot lamp gradients */}
          <radialGradient id="pilotHalo" cx="50%" cy="50%" r="50%">
            <stop offset="0%" stopColor="#ff2e1f" stopOpacity="0.55" />
            <stop offset="40%" stopColor="#d91010" stopOpacity="0.24" />
            <stop offset="100%" stopColor="#ff0000" stopOpacity="0" />
          </radialGradient>

          <radialGradient id="rubyLit" cx="50%" cy="50%" r="52%">
            <stop offset="0%" stopColor="#ffaa66" />
            <stop offset="35%" stopColor="#ff2a1e" />
            <stop offset="75%" stopColor="#bd0812" />
            <stop offset="100%" stopColor="#6e0308" />
          </radialGradient>

          <radialGradient id="rubyDim" cx="40%" cy="35%" r="65%">
            <stop offset="0%" stopColor="#59151a" />
            <stop offset="100%" stopColor="#170406" />
          </radialGradient>

          <radialGradient id="pilotHotspot" cx="50%" cy="50%" r="50%">
            <stop offset="0%" stopColor="#fff9de" stopOpacity="0.96" />
            <stop offset="35%" stopColor="#ffba6b" stopOpacity="0.82" />
            <stop offset="100%" stopColor="#ff301a" stopOpacity="0" />
          </radialGradient>

          <radialGradient id="ledHalo" cx="50%" cy="50%" r="50%">
            <stop offset="0%" stopColor="#ff2e24" stopOpacity="0.68" />
            <stop offset="100%" stopColor="#ff0000" stopOpacity="0" />
          </radialGradient>

          <radialGradient id="ledLit" cx="38%" cy="35%" r="60%">
            <stop offset="0%" stopColor="#fff2e6" />
            <stop offset="38%" stopColor="#ff3b2f" />
            <stop offset="100%" stopColor="#b5070e" />
          </radialGradient>

          {/* Machined knob gradients */}
          <radialGradient id="knobUnderglow" cx="50%" cy="55%" r="50%">
            <stop offset="0%" stopColor="#ff2626" stopOpacity="0.28" />
            <stop offset="100%" stopColor="#ff0000" stopOpacity="0" />
          </radialGradient>

          <linearGradient id="knobSkirt" x1="15%" y1="10%" x2="85%" y2="90%">
            <stop offset="0%" stopColor="#52565f" />
            <stop offset="45%" stopColor="#1b1c20" />
            <stop offset="100%" stopColor="#0a0b0d" />
          </linearGradient>

          <linearGradient id="knobCollar" x1="0%" y1="0%" x2="100%" y2="100%">
            <stop offset="0%" stopColor="#0f1013" />
            <stop offset="100%" stopColor="#60656f" />
          </linearGradient>

          <linearGradient id="knobCapSheen" x1="18%" y1="12%" x2="82%" y2="88%">
            <stop offset="0%" stopColor="#181a1e" />
            <stop offset="28%" stopColor="#484c54" />
            <stop offset="49%" stopColor="#17191d" />
            <stop offset="72%" stopColor="#3c4048" />
            <stop offset="100%" stopColor="#121317" />
          </linearGradient>

          {/* Neon crimson glow filter */}
          <filter id="redGlow" x="-30%" y="-30%" width="160%" height="160%">
            <feGaussianBlur stdDeviation="2.6" result="blur" />
            <feMerge>
              <feMergeNode in="blur" />
              <feMergeNode in="SourceGraphic" />
            </feMerge>
          </filter>

          <filter id="titleGlow" x="-20%" y="-40%" width="140%" height="180%">
            <feGaussianBlur stdDeviation="3.4" result="blur" />
            <feFlood floodColor="#ff2424" floodOpacity="0.72" result="color" />
            <feComposite in="color" in2="blur" operator="in" result="glow" />
            <feMerge>
              <feMergeNode in="glow" />
              <feMergeNode in="SourceGraphic" />
            </feMerge>
          </filter>

          {/* Subtle horizontal brushed aluminum pattern */}
          <pattern id="brushedLines" width="800" height="4" patternUnits="userSpaceOnUse">
            <line x1="0" y1="0.5" x2="800" y2="0.5" stroke="rgba(255,255,255,0.022)" strokeWidth="1" />
            <line x1="0" y1="2.5" x2="800" y2="2.5" stroke="rgba(0,0,0,0.06)" strokeWidth="1" />
          </pattern>
        </defs>

        {/* Base chassis */}
        <rect x="0" y="0" width="800" height="450" fill="url(#chassisMetal)" />
        <rect x="38" y="0" width="724" height="450" fill="url(#brushedLines)" />

        {/* Left & Right Gunmetal Rack Rails */}
        <g>
          <rect x="0" y="0" width="38" height="450" fill="url(#leftRailGrad)" />
          <rect x="2" y="118" width="9" height="214" rx="2" fill="#101114" stroke="rgba(255,255,255,0.07)" strokeWidth="0.8" />
          <rect x="36.5" y="0" width="2" height="450" fill="#050507" />
          <HexScrew cx={19} cy={62} r={10.5} />
          <HexScrew cx={19} cy={388} r={10.5} />

          <rect x="762" y="0" width="38" height="450" fill="url(#rightRailGrad)" />
          <rect x="789" y="118" width="9" height="214" rx="2" fill="#101114" stroke="rgba(255,255,255,0.07)" strokeWidth="0.8" />
          <rect x="761.5" y="0" width="2" height="450" fill="#050507" />
          <HexScrew cx={781} cy={62} r={10.5} />
          <HexScrew cx={781} cy={388} r={10.5} />
        </g>

        {/* Top Header Plate */}
        <g>
          <rect x="46" y="8" width="708" height="96" rx="8" fill="#090a0c" />
          <rect x="48" y="10" width="704" height="92" rx="6" fill="url(#headerMetal)" stroke="rgba(255,255,255,0.09)" strokeWidth="1" />
          <rect x="48" y="10" width="704" height="92" rx="6" fill="url(#brushedLines)" />

          {/* Crimson pinstripe border */}
          <path d={headerPinstripe} fill="none" stroke="#ff2626" strokeOpacity="0.28" strokeWidth="4.2" />
          <path d={headerPinstripe} fill="none" stroke="#ff524a" strokeWidth="1.4" filter="url(#redGlow)" />

          {/* Corner red accent ticks */}
          <line x1="71" y1="92" x2="83" y2="92" stroke="#ff524a" strokeWidth="2.4" filter="url(#redGlow)" />
          <line x1="717" y1="92" x2="729" y2="92" stroke="#ff524a" strokeWidth="2.4" filter="url(#redGlow)" />

          <HexScrew cx={65} cy={25} r={7.2} />
          <HexScrew cx={735} cy={25} r={7.2} />

          <text
            x="400"
            y="53"
            textAnchor="middle"
            className="font-serif-hardware"
            fill="#f7f4f2"
            fontSize="33"
            fontWeight="800"
            letterSpacing="1.2"
            filter="url(#titleGlow)"
          >
            TAPUCHIPS DELAY EFFECT
          </text>
          <text
            x="400"
            y="77"
            textAnchor="middle"
            fill="#c9cdd3"
            fontSize="12.2"
            fontWeight="500"
            letterSpacing="1.1"
          >
            MULTI-STAGE ANALOG DELAY PROCESSOR • MODEL TC-70
          </text>
          <text x="69" y="87" fill="#b4b8bf" fontSize="9.6" fontWeight="500" letterSpacing="0.7">
            STUDIO SERIES
          </text>
          <text x="731" y="87" textAnchor="end" fill="#b4b8bf" fontSize="9.6" fontWeight="500" letterSpacing="0.7">
            STEREO VST3
          </text>
        </g>

        {/* Lower Main Panel */}
        <g>
          <rect x="46" y="108" width="708" height="333" rx="8" fill="#090a0c" />
          <rect x="48" y="110" width="704" height="329" rx="6" fill="url(#chassisMetal)" stroke="rgba(255,255,255,0.08)" strokeWidth="1" />
          <rect x="48" y="110" width="704" height="329" rx="6" fill="url(#brushedLines)" />

          <path d={bodyPinstripe} fill="none" stroke="#ff2626" strokeOpacity="0.25" strokeWidth="4.2" />
          <path d={bodyPinstripe} fill="none" stroke="#ff524a" strokeWidth="1.4" filter="url(#redGlow)" />

          <HexScrew cx={65} cy={424} r={7.2} />
          <HexScrew cx={735} cy={424} r={7.2} />
        </g>

        {/* LEFT COLUMN: Pilot Lamp, BYPASS Toggle, DELAY CHAIN Toggle + LED */}
        <g>
          {/* Pilot lamp: bright when BYPASS is OFF (active) */}
          <FacetedPilotLamp cx={158} cy={164} r={30} isLit={!bypass} />

          <text x="158" y="226" textAnchor="middle" fill="#cfd4db" fontSize="11.5" fontWeight="500" letterSpacing="0.8">
            ON
          </text>
          <HardwareToggle
            cx={158}
            cy={258}
            r={20}
            isUp={!bypass}
            label="Master Bypass (Effect Power)"
            onClick={onBypassToggle}
          />
          <text x="158" y="297" textAnchor="middle" fill="#cfd4db" fontSize="11.5" fontWeight="500" letterSpacing="0.8">
            OFF
          </text>
          <text x="158" y="320" textAnchor="middle" fill="#e8ecf2" fontSize="15.5" fontWeight="700" letterSpacing="0.9">
            BYPASS
          </text>

          {/* Lower-left DELAY CHAIN switch + LED */}
          <HardwareToggle
            cx={158}
            cy={364}
            r={14.5}
            isUp={delayChain}
            label="Delay Chain Toggle"
            onClick={onDelayChainToggle}
          />
          {/* Adjacent crimson LED */}
          <g>
            {delayChain && <circle cx={196} cy={364} r={22} fill="url(#ledHalo)" />}
            <circle cx={196} cy={364} r={9} fill="url(#chromeBezel)" />
            <circle cx={196} cy={364} r={6.5} fill={delayChain ? 'url(#ledLit)' : 'url(#rubyDim)'} />
          </g>
          <text x="162" y="403" textAnchor="middle" fill="#e8ecf2" fontSize="14.5" fontWeight="700" letterSpacing="0.8">
            DELAY CHAIN
          </text>
        </g>

        {/* CENTER COLUMN: Extra-Large EFFECT Rotary Knob + Calibrated 0..10 Dial */}
        <g
          onPointerDown={(e) => startDrag('effect', effect, e)}
          onPointerMove={onMove}
          onPointerUp={endDrag}
          onPointerCancel={endDrag}
          onWheel={(e) => handleWheel('effect', e)}
          onDoubleClick={() => onEffectChange(0)}
          className="cursor-ns-resize"
        >
          {/* Full dim dial arc */}
          <path
            d={describeArc(effCx, effCy, 107, START_ANGLE, END_ANGLE)}
            fill="none"
            stroke="#ff2b26"
            strokeOpacity="0.22"
            strokeWidth="5"
            strokeLinecap="round"
          />
          <path
            d={describeArc(effCx, effCy, 107, START_ANGLE, END_ANGLE)}
            fill="none"
            stroke="#ff524a"
            strokeOpacity="0.62"
            strokeWidth="1.9"
            strokeLinecap="round"
          />

          {/* Active glowing progress arc */}
          {effNorm > 0.002 && (
            <>
              <path
                d={describeArc(effCx, effCy, 107, START_ANGLE, effAngle)}
                fill="none"
                stroke="#ff2222"
                strokeOpacity="0.35"
                strokeWidth="8.5"
                strokeLinecap="round"
              />
              <path
                d={describeArc(effCx, effCy, 107, START_ANGLE, effAngle)}
                fill="none"
                stroke="#ff7266"
                strokeWidth="2.8"
                strokeLinecap="round"
                filter="url(#redGlow)"
              />
            </>
          )}

          {/* 50 fine ticks + 11 major ticks */}
          {Array.from({ length: 51 }, (_, i) => {
            const t = i / 50;
            const a = START_ANGLE + t * (END_ANGLE - START_ANGLE);
            const major = i % 5 === 0;
            const lit = t <= effNorm + 0.005;
            const p0 = polarToCartesian(effCx, effCy, 95, a);
            const p1 = polarToCartesian(effCx, effCy, major ? 112.5 : 106.5, a);
            return (
              <line
                key={i}
                x1={p0.x}
                y1={p0.y}
                x2={p1.x}
                y2={p1.y}
                stroke={lit ? '#ff7468' : '#ff4d45'}
                strokeOpacity={lit ? 1 : major ? 0.85 : 0.52}
                strokeWidth={major ? 2.1 : 1.05}
              />
            );
          })}

          {/* 0..10 numerals */}
          {Array.from({ length: 11 }, (_, n) => {
            const t = n / 10;
            const a = START_ANGLE + t * (END_ANGLE - START_ANGLE);
            const p = polarToCartesian(effCx, effCy, 126, a);
            const lit = t <= effNorm + 0.01;
            return (
              <text
                key={n}
                x={p.x}
                y={p.y + 5}
                textAnchor="middle"
                fill={lit ? '#ff8e84' : '#e0605a'}
                fontSize="15.5"
                fontWeight="700"
                filter={lit ? 'url(#redGlow)' : undefined}
              >
                {n}
              </text>
            );
          })}

          <text x="310" y="378" textAnchor="middle" fill="#b4b9c1" fontSize="10.5" fontWeight="500">
            (MIN)
          </text>
          <text x="490" y="378" textAnchor="middle" fill="#b4b9c1" fontSize="10.5" fontWeight="500">
            (MAX)
          </text>

          {/* Machined Knob Body */}
          <circle cx={effCx} cy={effCy + 6} r={108} fill="url(#knobUnderglow)" />
          <circle cx={effCx} cy={effCy + 5} r={86} fill="rgba(0,0,0,0.82)" />
          <circle cx={effCx} cy={effCy} r={84} fill="url(#knobSkirt)" />
          {effKnurls.map((k, idx) => (
            <line
              key={idx}
              x1={k.x1}
              y1={k.y1}
              x2={k.x2}
              y2={k.y2}
              stroke={k.bright ? 'rgba(255,255,255,0.12)' : 'rgba(0,0,0,0.48)'}
              strokeWidth="1.5"
            />
          ))}
          <circle cx={effCx} cy={effCy} r={73} fill="url(#knobCollar)" />
          <circle cx={effCx} cy={effCy} r={67} fill="#090a0d" />
          <circle
            cx={effCx}
            cy={effCy}
            r={65}
            fill="url(#knobCapSheen)"
            stroke="rgba(160,168,180,0.36)"
            strokeWidth="1.5"
          />
          {/* Subtle lathe rings */}
          {[14, 24, 34, 44, 54].map((rr) => (
            <circle
              key={rr}
              cx={effCx}
              cy={effCy}
              r={rr}
              fill="none"
              stroke="rgba(255,255,255,0.04)"
              strokeWidth="0.8"
            />
          ))}

          {/* Glowing Crimson Indicator */}
          <line
            x1={effIndicatorStart.x}
            y1={effIndicatorStart.y}
            x2={effIndicatorEnd.x}
            y2={effIndicatorEnd.y}
            stroke="#ff2222"
            strokeOpacity="0.4"
            strokeWidth="11"
            strokeLinecap="round"
          />
          <line
            x1={effIndicatorStart.x}
            y1={effIndicatorStart.y}
            x2={effIndicatorEnd.x}
            y2={effIndicatorEnd.y}
            stroke="#ff5e52"
            strokeWidth="4.2"
            strokeLinecap="round"
            filter="url(#redGlow)"
          />
          <line
            x1={effIndicatorStart.x}
            y1={effIndicatorStart.y}
            x2={effIndicatorEnd.x}
            y2={effIndicatorEnd.y}
            stroke="#ffe3dc"
            strokeWidth="1.5"
            strokeLinecap="round"
          />
        </g>

        {/* Center EFFECT Label + Red Underline */}
        <g>
          <text x="400" y="401" textAnchor="middle" fill="#f0f2f6" fontSize="22.5" fontWeight="700" letterSpacing="1.6">
            EFFECT
          </text>
          <line x1="358" y1="409" x2="442" y2="409" stroke="#ff2626" strokeOpacity="0.36" strokeWidth="6" strokeLinecap="round" />
          <line x1="358" y1="409" x2="442" y2="409" stroke="#ff544c" strokeWidth="2.4" strokeLinecap="round" filter="url(#redGlow)" />
        </g>

        {/* RIGHT COLUMN: DRY / WET Knob, AUTO GAIN Toggle + LED, PAN RATE & REVERB IN Sliders */}
        <g
          onPointerDown={(e) => startDrag('dryWet', dryWet, e)}
          onPointerMove={onMove}
          onPointerUp={endDrag}
          onPointerCancel={endDrag}
          onWheel={(e) => handleWheel('dryWet', e)}
          onDoubleClick={() => onDryWetChange(50)}
          className="cursor-ns-resize"
        >
          {/* Dim full arc */}
          <path
            d={describeArc(mixCx, mixCy, 51, START_ANGLE, END_ANGLE)}
            fill="none"
            stroke="#ff2b26"
            strokeOpacity="0.25"
            strokeWidth="4.2"
            strokeLinecap="round"
          />
          <path
            d={describeArc(mixCx, mixCy, 51, START_ANGLE, END_ANGLE)}
            fill="none"
            stroke="#ff524a"
            strokeOpacity="0.7"
            strokeWidth="1.7"
            strokeLinecap="round"
          />

          {/* Active arc */}
          {mixNorm > 0.002 && (
            <>
              <path
                d={describeArc(mixCx, mixCy, 51, START_ANGLE, mixAngle)}
                fill="none"
                stroke="#ff2222"
                strokeOpacity="0.38"
                strokeWidth="7"
                strokeLinecap="round"
              />
              <path
                d={describeArc(mixCx, mixCy, 51, START_ANGLE, mixAngle)}
                fill="none"
                stroke="#ff7a6e"
                strokeWidth="2.4"
                strokeLinecap="round"
                filter="url(#redGlow)"
              />
            </>
          )}

          {/* 20 calibrated ticks */}
          {Array.from({ length: 21 }, (_, i) => {
            const t = i / 20;
            const a = START_ANGLE + t * (END_ANGLE - START_ANGLE);
            const major = i % 5 === 0;
            const p0 = polarToCartesian(mixCx, mixCy, 51, a);
            const p1 = polarToCartesian(mixCx, mixCy, major ? 58 : 54.5, a);
            return (
              <line
                key={i}
                x1={p0.x}
                y1={p0.y}
                x2={p1.x}
                y2={p1.y}
                stroke="#ff574f"
                strokeOpacity={major ? 0.95 : 0.6}
                strokeWidth={major ? 1.7 : 0.95}
              />
            );
          })}

          {/* Scale labels */}
          <text x="586" y="232" textAnchor="end" fill="#d8dce2" fontSize="10.5" fontWeight="500">0%</text>
          <text x="571" y="182" textAnchor="end" fill="#d8dce2" fontSize="10.5" fontWeight="500">25</text>
          <text x="636" y="133" textAnchor="middle" fill="#d8dce2" fontSize="10.5" fontWeight="500">50</text>
          <text x="701" y="182" textAnchor="start" fill="#d8dce2" fontSize="10.5" fontWeight="500">75</text>
          <text x="686" y="232" textAnchor="start" fill="#d8dce2" fontSize="10.5" fontWeight="500">100%</text>
          <text x="598" y="250" textAnchor="middle" fill="#b4b9c1" fontSize="9.8" fontWeight="500">DRY</text>
          <text x="674" y="250" textAnchor="middle" fill="#b4b9c1" fontSize="9.8" fontWeight="500">WET</text>

          {/* Machined Knob Body */}
          <circle cx={mixCx} cy={mixCy + 3.5} r={49} fill="url(#knobUnderglow)" />
          <circle cx={mixCx} cy={mixCy + 2.5} r={40} fill="rgba(0,0,0,0.8)" />
          <circle cx={mixCx} cy={mixCy} r={38.5} fill="url(#knobSkirt)" />
          {mixKnurls.map((k, idx) => (
            <line
              key={idx}
              x1={k.x1}
              y1={k.y1}
              x2={k.x2}
              y2={k.y2}
              stroke={k.bright ? 'rgba(255,255,255,0.12)' : 'rgba(0,0,0,0.48)'}
              strokeWidth="1.25"
            />
          ))}
          <circle cx={mixCx} cy={mixCy} r={33.5} fill="url(#knobCollar)" />
          <circle
            cx={mixCx}
            cy={mixCy}
            r={29.5}
            fill="url(#knobCapSheen)"
            stroke="rgba(160,168,180,0.34)"
            strokeWidth="1.1"
          />

          {/* Glowing Crimson Indicator */}
          <line
            x1={mixIndicatorStart.x}
            y1={mixIndicatorStart.y}
            x2={mixIndicatorEnd.x}
            y2={mixIndicatorEnd.y}
            stroke="#ff2222"
            strokeOpacity="0.4"
            strokeWidth="7"
            strokeLinecap="round"
          />
          <line
            x1={mixIndicatorStart.x}
            y1={mixIndicatorStart.y}
            x2={mixIndicatorEnd.x}
            y2={mixIndicatorEnd.y}
            stroke="#ff6256"
            strokeWidth="2.9"
            strokeLinecap="round"
            filter="url(#redGlow)"
          />
          <line
            x1={mixIndicatorStart.x}
            y1={mixIndicatorStart.y}
            x2={mixIndicatorEnd.x}
            y2={mixIndicatorEnd.y}
            stroke="#ffe3dc"
            strokeWidth="1.0"
            strokeLinecap="round"
          />
        </g>

        <text x="636" y="278" textAnchor="middle" fill="#e8ecf2" fontSize="14" fontWeight="700" letterSpacing="0.9">
          DRY / WET
        </text>

        {/* AUTO GAIN Toggle Switch + Crimson LED */}
        <g>
          <HardwareToggle
            cx={574}
            cy={308}
            r={11.5}
            isUp={autoGain}
            label="Auto Gain Volume Leveling"
            onClick={onAutoGainToggle}
          />
          <g>
            {autoGain && <circle cx={602} cy={308} r={17} fill="url(#ledHalo)" />}
            <circle cx={602} cy={308} r={7.2} fill="url(#chromeBezel)" />
            <circle cx={602} cy={308} r={5.2} fill={autoGain ? 'url(#ledLit)' : 'url(#rubyDim)'} />
          </g>
          <text x="618" y="312.5" fill="#e2e6ec" fontSize="12.2" fontWeight="700" letterSpacing="0.8">
            AUTO GAIN
          </text>
        </g>

        {/* PAN RATE Horizontal Hardware Slider (0.10 .. 10.00 Hz, default 2.314 Hz) */}
        <g
          onPointerDown={(e) => startSliderDrag('panRate', e)}
          onPointerMove={onMove}
          onPointerUp={endDrag}
          onPointerCancel={endDrag}
          onWheel={(e) => handleWheel('panRate', e)}
          onDoubleClick={() => onPanRateChange(2.314)}
          className="cursor-ew-resize"
        >
          <rect x="554" y="330" width="162" height="42" fill="transparent" />
          <text x="558" y="343" fill="#d8dce2" fontSize="10.5" fontWeight="700" letterSpacing="0.7">
            PAN RATE
          </text>
          <text x="712" y="343" textAnchor="end" fill="#ff7c74" fontSize="10.5" fontWeight="700" className="font-mono">
            {panRate.toFixed(2)} Hz
          </text>
          {Array.from({ length: 11 }, (_, i) => {
            const tx = SLIDER_TRACK_L + (i / 10) * SLIDER_TRACK_W;
            const major = i % 5 === 0;
            return (
              <line
                key={i}
                x1={tx}
                y1={361}
                x2={tx}
                y2={major ? 366.5 : 364}
                stroke="#ff524a"
                strokeOpacity={major ? 0.58 : 0.28}
                strokeWidth={major ? 1.1 : 0.8}
              />
            );
          })}
          <rect x={SLIDER_TRACK_L} y={354.5} width={SLIDER_TRACK_W} height={6} rx="3" fill="#060709" stroke="rgba(255,255,255,0.10)" strokeWidth="0.8" />
          {panThumbX - SLIDER_TRACK_L > 1 && (
            <>
              <rect x={SLIDER_TRACK_L} y={353.5} width={panThumbX - SLIDER_TRACK_L} height={8} rx="4" fill="#ff2626" fillOpacity="0.28" />
              <rect x={SLIDER_TRACK_L} y={355.2} width={panThumbX - SLIDER_TRACK_L} height={4.6} rx="2.3" fill="#ff5c52" />
            </>
          )}
          <rect x={panThumbX - 7} y={349.5} width={14} height={17.5} rx="2.5" fill="rgba(0,0,0,0.75)" />
          <rect x={panThumbX - 7} y={348.5} width={14} height={17.5} rx="2.5" fill="url(#chromeBezel)" stroke="rgba(255,255,255,0.24)" strokeWidth="0.85" />
          <line x1={panThumbX} y1={351} x2={panThumbX} y2={363.5} stroke="#ff524a" strokeWidth="1.8" filter="url(#redGlow)" />
        </g>

        {/* REVERB IN Horizontal Hardware Slider (0% .. 100%, default 100%) */}
        <g
          onPointerDown={(e) => startSliderDrag('reverbIn', e)}
          onPointerMove={onMove}
          onPointerUp={endDrag}
          onPointerCancel={endDrag}
          onWheel={(e) => handleWheel('reverbIn', e)}
          onDoubleClick={() => onReverbInChange(100)}
          className="cursor-ew-resize"
        >
          <rect x="554" y="376" width="162" height="42" fill="transparent" />
          <text x="558" y="389" fill="#d8dce2" fontSize="10.5" fontWeight="700" letterSpacing="0.7">
            REVERB IN
          </text>
          <text x="712" y="389" textAnchor="end" fill="#ff7c74" fontSize="10.5" fontWeight="700" className="font-mono">
            {Math.round(reverbIn)}%
          </text>
          {Array.from({ length: 11 }, (_, i) => {
            const tx = SLIDER_TRACK_L + (i / 10) * SLIDER_TRACK_W;
            const major = i % 5 === 0;
            return (
              <line
                key={i}
                x1={tx}
                y1={407}
                x2={tx}
                y2={major ? 412.5 : 410}
                stroke="#ff524a"
                strokeOpacity={major ? 0.58 : 0.28}
                strokeWidth={major ? 1.1 : 0.8}
              />
            );
          })}
          <rect x={SLIDER_TRACK_L} y={400.5} width={SLIDER_TRACK_W} height={6} rx="3" fill="#060709" stroke="rgba(255,255,255,0.10)" strokeWidth="0.8" />
          {revThumbX - SLIDER_TRACK_L > 1 && (
            <>
              <rect x={SLIDER_TRACK_L} y={399.5} width={revThumbX - SLIDER_TRACK_L} height={8} rx="4" fill="#ff2626" fillOpacity="0.28" />
              <rect x={SLIDER_TRACK_L} y={401.2} width={revThumbX - SLIDER_TRACK_L} height={4.6} rx="2.3" fill="#ff5c52" />
            </>
          )}
          <rect x={revThumbX - 7} y={395.5} width={14} height={17.5} rx="2.5" fill="rgba(0,0,0,0.75)" />
          <rect x={revThumbX - 7} y={394.5} width={14} height={17.5} rx="2.5" fill="url(#chromeBezel)" stroke="rgba(255,255,255,0.24)" strokeWidth="0.85" />
          <line x1={revThumbX} y1={397} x2={revThumbX} y2={409.5} stroke="#ff524a" strokeWidth="1.8" filter="url(#redGlow)" />
        </g>
      </svg>
    </div>
  );
};
