import { useEffect, useMemo, useRef, useState } from 'react';
import type { TNode } from './types';

const CW = 34, CH = 36, PAD = 8, GX = 18, GY = 78;
interface Box { n: TNode; x: number; y: number; w: number }
interface Edge { x1: number; y1: number; x2: number; y2: number }
interface Props { tree: TNode | null; activeId?: string; trail?: string[]; hiKey?: number; hiKind?: 'median' | 'new' | 'found' }

export default function TreeView({ tree, activeId, trail = [], hiKey, hiKind }: Props) {
  const ref = useRef<HTMLDivElement>(null);
  const drag = useRef<{ x: number; y: number } | null>(null);
  const [v, setV] = useState({ x: 20, y: 20, k: 1 });

  // Layout is computed purely from the JSON tree the backend returned.
  const layout = useMemo(() => {
    const boxes: Box[] = [], edges: Edge[] = [];
    if (!tree) return { boxes, edges, w: 0, h: 0 };
    const memo = new Map<string, number>();
    const nodeW = (n: TNode) => n.keys.length * CW + PAD * 2;
    const span = (n: TNode): number => {
      const c = memo.get(n.id); if (c !== undefined) return c;
      let w = nodeW(n);
      if (n.children.length) w = Math.max(w, n.children.reduce((s, ch) => s + span(ch), 0) + GX * (n.children.length - 1));
      memo.set(n.id, w); return w;
    };
    let maxD = 0;
    const place = (n: TNode, left: number, d: number) => {
      maxD = Math.max(maxD, d);
      const w = span(n), nw = nodeW(n), cx = left + w / 2;
      boxes.push({ n, x: cx - nw / 2, y: d * GY, w: nw });
      if (!n.children.length) return;
      const total = n.children.reduce((s, c) => s + span(c), 0) + GX * (n.children.length - 1);
      let cur = left + (w - total) / 2;
      for (const c of n.children) {
        const cw = span(c);
        edges.push({ x1: cx, y1: d * GY + CH, x2: cur + cw / 2, y2: (d + 1) * GY });
        place(c, cur, d + 1); cur += cw + GX;
      }
    };
    place(tree, 0, 0);
    return { boxes, edges, w: span(tree), h: maxD * GY + CH };
  }, [tree]);

  const fit = () => {
    const el = ref.current; if (!el || !layout.w) return;
    const W = el.clientWidth, H = el.clientHeight;
    const k = Math.min(1.3, (W - 40) / layout.w, (H - 40) / layout.h);
    setV({ k, x: (W - layout.w * k) / 2, y: 24 });
  };
  useEffect(fit, [layout.w, layout.h]);

  const zoom = (f: number, mx?: number, my?: number) => setV(p => {
    const el = ref.current!; const cx = mx ?? el.clientWidth / 2, cy = my ?? el.clientHeight / 2;
    const k = Math.min(3, Math.max(0.2, p.k * f)), s = k / p.k;
    return { k, x: cx - (cx - p.x) * s, y: cy - (cy - p.y) * s };
  });

  return (
    <div className="canvas" ref={ref}
      onWheel={e => { const r = ref.current!.getBoundingClientRect(); zoom(e.deltaY < 0 ? 1.1 : 0.9, e.clientX - r.left, e.clientY - r.top); }}
      onPointerDown={e => { drag.current = { x: e.clientX, y: e.clientY }; e.currentTarget.setPointerCapture(e.pointerId); }}
      onPointerMove={e => { const d = drag.current; if (!d) return; const dx = e.clientX - d.x, dy = e.clientY - d.y;
        drag.current = { x: e.clientX, y: e.clientY }; setV(p => ({ ...p, x: p.x + dx, y: p.y + dy })); }}
      onPointerUp={() => (drag.current = null)}>
      <div className="zoombar">
        <button onClick={() => zoom(1.2)} aria-label="Zoom in">+</button>
        <button onClick={() => zoom(0.83)} aria-label="Zoom out">−</button>
        <button onClick={fit}>Fit</button>
      </div>
      {!tree && <p className="empty">The tree is empty. Insert a key to create the root node.</p>}
      <svg width="100%" height="100%">
        <g transform={`translate(${v.x} ${v.y}) scale(${v.k})`}>
          {layout.edges.map((e, i) => <line key={i} className="edge" x1={e.x1} y1={e.y1} x2={e.x2} y2={e.y2} />)}
          {layout.boxes.map(b => {
            const cls = ['node', b.n.leaf ? 'leaf' : 'internal', b.n.id === activeId ? 'active' : '', trail.includes(b.n.id) ? 'trail' : ''].join(' ');
            return (
              <g key={b.n.id} className={cls} style={{ transform: `translate(${b.x}px, ${b.y}px)` }}>
                <rect className="box" width={b.w} height={CH} rx={9} />
                {b.n.keys.map((k, i) => (
                  <g key={i}>
                    <rect className={'cell' + (k === hiKey && b.n.id === activeId ? ' ' + hiKind : '')}
                      x={PAD + i * CW + 2} y={4} width={CW - 4} height={CH - 8} rx={6} />
                    <text x={PAD + i * CW + CW / 2} y={CH / 2 + 5} textAnchor="middle">{k}</text>
                  </g>
                ))}
              </g>
            );
          })}
        </g>
      </svg>
    </div>
  );
}
