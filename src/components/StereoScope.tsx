import React, { useEffect, useRef } from 'react';

interface StereoScopeProps {
  getAnalysers: () => { left: AnalyserNode | null; right: AnalyserNode | null };
  isPlaying: boolean;
  isBypassed: boolean;
}

export const StereoScope: React.FC<StereoScopeProps> = ({
  getAnalysers,
  isPlaying,
  isBypassed,
}) => {
  const canvasRef = useRef<HTMLCanvasElement | null>(null);

  useEffect(() => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const ctx = canvas.getContext('2d');
    if (!ctx) return;

    let rafId = 0;
    const dataL = new Float32Array(256);
    const dataR = new Float32Array(256);

    const draw = () => {
      const dpr = window.devicePixelRatio || 1;
      const w = canvas.clientWidth;
      const h = canvas.clientHeight;
      if (canvas.width !== Math.floor(w * dpr) || canvas.height !== Math.floor(h * dpr)) {
        canvas.width = Math.floor(w * dpr);
        canvas.height = Math.floor(h * dpr);
      }

      ctx.save();
      ctx.scale(dpr, dpr);
      ctx.fillStyle = '#0c0d10';
      ctx.fillRect(0, 0, w, h);

      // Subtle center reference hairlines
      const midL = h * 0.28;
      const midR = h * 0.72;
      ctx.strokeStyle = 'rgba(255,255,255,0.06)';
      ctx.lineWidth = 1;
      ctx.beginPath();
      ctx.moveTo(0, midL);
      ctx.lineTo(w, midL);
      ctx.moveTo(0, midR);
      ctx.lineTo(w, midR);
      ctx.moveTo(0, h * 0.5);
      ctx.lineTo(w, h * 0.5);
      ctx.stroke();

      const { left, right } = getAnalysers();
      if (left && right && isPlaying) {
        left.getFloatTimeDomainData(dataL);
        right.getFloatTimeDomainData(dataR);
      } else {
        dataL.fill(0);
        dataR.fill(0);
      }

      const drawTrace = (buf: Float32Array, centerY: number, color: string) => {
        ctx.strokeStyle = color;
        ctx.lineWidth = 1.5;
        ctx.beginPath();
        const amp = h * 0.22;
        for (let i = 0; i < buf.length; i++) {
          const x = (i / (buf.length - 1)) * w;
          const y = centerY - Math.max(-1, Math.min(1, buf[i])) * amp;
          if (i === 0) ctx.moveTo(x, y);
          else ctx.lineTo(x, y);
        }
        ctx.stroke();
      };

      const activeColorL = isBypassed ? '#8a909b' : '#ff524a';
      const activeColorR = isBypassed ? '#686e78' : '#e08b84';
      drawTrace(dataL, midL, activeColorL);
      drawTrace(dataR, midR, activeColorR);

      ctx.fillStyle = 'rgba(205,210,218,0.55)';
      ctx.font = '10px "IBM Plex Mono", monospace';
      ctx.fillText('L', 8, 14);
      ctx.fillText('R', 8, h * 0.5 + 14);

      ctx.restore();
      rafId = window.requestAnimationFrame(draw);
    };

    rafId = window.requestAnimationFrame(draw);
    return () => window.cancelAnimationFrame(rafId);
  }, [getAnalysers, isPlaying, isBypassed]);

  return (
    <canvas
      ref={canvasRef}
      className="w-full h-[64px] block rounded border border-white/[0.08]"
      aria-label="Stereo Output Oscilloscope"
    />
  );
};
