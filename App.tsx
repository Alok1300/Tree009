import { useEffect, useMemo, useRef, useState } from 'react';
import { call } from './api';
import TreeView from './TreeView';
import type { Stats, Step, TNode } from './types';

const DOWN = 'Cannot reach the C++ backend. Start it with ./build/btree_server 8080, then reload.';
const MAX_ANIMATED = 150; // longer event lists jump straight to the final tree

export default function App() {
  const [sid, setSid] = useState('');
  const [degree, setDegree] = useState(3);
  const [tree, setTree] = useState<TNode | null>(null);
  const [stats, setStats] = useState<Stats | null>(null);
  const [steps, setSteps] = useState<Step[]>([]);
  const [idx, setIdx] = useState(0);
  const [playing, setPlaying] = useState(false);
  const [m, setM] = useState({ op: 'None yet', status: 'Ready', cmp: 0, us: 0 });
  const [err, setErr] = useState('');
  const [ins, setIns] = useState('');
  const [srch, setSrch] = useState('');
  const [multi, setMulti] = useState('10, 20, 5, 6, 12, 30, 7, 17');
  const [count, setCount] = useState(12);
  const logRef = useRef<HTMLLIElement>(null);

  async function create(d: number) {
    try {
      const { ok, data } = await call('/tree/create', { degree: d });
      if (!ok) return setErr(data.error);
      setSid(data.sessionId); setDegree(d); setTree(null); setStats(data.stats);
      setSteps([]); setIdx(0); setPlaying(false); setErr('');
      setM({ op: 'Create tree', status: `B-Tree created (t = ${d})`, cmp: 0, us: 0 });
    } catch { setErr(DOWN); }
  }
  useEffect(() => { create(3); }, []);

  useEffect(() => {
    if (!playing) return;
    const t = setInterval(() => setIdx(i => { if (i >= steps.length - 1) { setPlaying(false); return i; } return i + 1; }), 850);
    return () => clearInterval(t);
  }, [playing, steps.length]);
  useEffect(() => logRef.current?.scrollIntoView({ block: 'nearest' }), [idx, steps]);

  function show(s: Step[], t: TNode | null, d: any, op: string, status: string) {
    setTree(t); setStats(d.stats); setSteps(s);
    const animate = s.length > 1 && s.length <= MAX_ANIMATED;
    setIdx(animate ? 0 : Math.max(0, s.length - 1)); setPlaying(animate);
    setM({ op, status, cmp: d.comparisons ?? 0, us: d.executionTimeMicros ?? 0 });
  }

  async function send(path: string, body: object, op: string, search?: number) {
    setErr('');
    try {
      const { ok, data } = await call(path, { sessionId: sid, ...body });
      if (!ok && !data.events) return setErr(data.error || 'Request failed');
      if (search !== undefined) {
        const trail: string[] = []; const s: Step[] = [];
        for (const p of data.path as any[]) {
          trail.push(p.nodeId);
          const msg = p.found ? `Key ${search} found at position ${p.index + 1}.`
            : p.leaf ? 'Reached a leaf and the key is not here.' : `${search} is not in this node. Go to child ${p.index + 1}.`;
          s.push({ type: 'visit', nodeId: p.nodeId, trail: [...trail], foundKey: p.found ? search : undefined,
            message: `At ${p.nodeId} [${p.keys.join(', ')}]: ${msg}` });
        }
        s.push({ type: data.found ? 'found' : 'missing', message: data.message, nodeId: trail[trail.length - 1],
          trail, foundKey: data.found ? search : undefined });
        show(s, data.tree, data, op, data.found ? 'Found' : 'Not found');
      } else {
        show(data.events as Step[], data.tree, data, op, data.success ? 'Success' : 'Rejected');
      }
    } catch { setErr(DOWN); }
  }

  const int = (s: string) => (/^-?\d+$/.test(s.trim()) ? Number(s) : null);
  const onInsert = () => { const k = int(ins); if (k === null) return setErr('Enter a whole number to insert.'); send('/tree/insert', { key: k }, `Insert ${k}`); setIns(''); };
  const onSearch = () => { const k = int(srch); if (k === null) return setErr('Enter a whole number to search for.'); send('/tree/search', { key: k }, `Search ${k}`, k); };
  const onMulti = () => {
    const keys = multi.split(',').map(int);
    if (!multi.trim() || keys.includes(null)) return setErr('Use comma-separated whole numbers, for example 10, 20, 5.');
    send('/tree/insert-batch', { keys }, `Insert ${keys.length} keys`);
  };
  const onRandom = () => {
    const n = Math.min(60, Math.max(1, count)); const pool = Array.from({ length: 99 }, (_, i) => i + 1);
    for (let i = pool.length - 1; i > 0; i--) { const j = Math.floor(Math.random() * (i + 1)); [pool[i], pool[j]] = [pool[j], pool[i]]; }
    send('/tree/insert-batch', { keys: pool.slice(0, n) }, `Random ${n} keys`);
  };
  const onReset = async () => {
    if (!window.confirm('Clear the whole tree?')) return;
    const { ok, data } = await call('/tree/reset', { sessionId: sid }).catch(() => ({ ok: false, data: { error: DOWN } }));
    if (!ok) return setErr(data.error);
    setTree(null); setStats(data.stats); setSteps([]); setIdx(0); setPlaying(false); setErr('');
    setM({ op: 'Reset', status: 'Tree cleared', cmp: 0, us: 0 });
  };
  const onDegree = (d: number) => {
    if ((stats?.keys ?? 0) > 0 && !window.confirm('Changing the degree creates a new empty tree. Continue?')) return;
    create(d);
  };

  const cur = steps[idx];
  const shown = useMemo(() => {
    for (let i = Math.min(idx, steps.length - 1); i >= 0; i--) if (steps[i].tree !== undefined) return steps[i].tree!;
    return tree;
  }, [steps, idx, tree]);
  const hiKind = cur?.type === 'split' ? 'median' : cur?.type === 'insert' ? 'new' : cur?.foundKey !== undefined ? 'found' : undefined;
  const hiKey = cur?.type === 'split' ? cur.median : cur?.type === 'insert' ? cur.key : cur?.foundKey;

  return (
    <div className="app">
      <header>
        <h1>B-Tree Visualizer</h1>
        <p>Every insert and search below runs in the C++ backend. This page only draws what it returns.</p>
      </header>
      {err && <div className="error" role="alert">{err}</div>}
      <main>
        <aside className="panel controls">
          <label>Minimum degree (t)
            <select value={degree} onChange={e => onDegree(Number(e.target.value))}>
              {[2, 3, 4, 5].map(d => <option key={d} value={d}>{d}</option>)}
            </select>
          </label>
          <small>Each node holds {stats ? stats.maxKeys : 2 * degree - 1} keys at most and {degree - 1} at least. A larger t gives a wider, shorter tree.</small>
          <div className="row"><input value={ins} onChange={e => setIns(e.target.value)} onKeyDown={e => e.key === 'Enter' && onInsert()} placeholder="Key to insert" inputMode="numeric" /><button className="primary" onClick={onInsert}>Insert</button></div>
          <div className="row"><input value={srch} onChange={e => setSrch(e.target.value)} onKeyDown={e => e.key === 'Enter' && onSearch()} placeholder="Key to search" inputMode="numeric" /><button className="primary" onClick={onSearch}>Search</button></div>
          <div className="row"><input value={multi} onChange={e => setMulti(e.target.value)} placeholder="10, 20, 5" /><button onClick={onMulti}>Insert all</button></div>
          <div className="row"><input type="number" min={1} max={60} value={count} onChange={e => setCount(Number(e.target.value))} /><button onClick={onRandom}>Random keys</button></div>
          <button className="danger" onClick={onReset}>Reset tree</button>
        </aside>

        <section className="stage">
          <TreeView tree={shown} activeId={cur?.nodeId} trail={cur?.trail} hiKey={hiKey} hiKind={hiKind} />
          <div className="legend"><i className="lg internal" />internal <i className="lg leaf" />leaf <i className="lg new" />new key <i className="lg median" />promoted median <i className="lg found" />found</div>
          <div className="player">
            <button onClick={() => { setPlaying(false); setIdx(i => Math.max(0, i - 1)); }} disabled={!steps.length}>Previous</button>
            <button className="primary" onClick={() => { if (idx >= steps.length - 1) setIdx(0); setPlaying(p => !p); }} disabled={steps.length < 2}>{playing ? 'Pause' : 'Play'}</button>
            <button onClick={() => { setPlaying(false); setIdx(i => Math.min(steps.length - 1, i + 1)); }} disabled={!steps.length}>Next</button>
            <button onClick={() => { setPlaying(false); setIdx(0); }} disabled={!steps.length}>Restart</button>
            <span>{steps.length ? `Step ${idx + 1} of ${steps.length}` : 'No operation yet'}</span>
          </div>
          {cur && <p className={'explain ' + cur.type}>{cur.message}</p>}
        </section>

        <aside className="panel details">
          <h2>Operation</h2>
          <dl>
            <dt>Last operation</dt><dd>{m.op}</dd>
            <dt>Status</dt><dd>{m.status}</dd>
            <dt>Keys</dt><dd>{stats?.keys ?? 0}</dd>
            <dt>Nodes</dt><dd>{stats?.nodes ?? 0}</dd>
            <dt>Height</dt><dd>{stats?.height ?? 0}</dd>
            <dt>Degree t</dt><dd>{stats?.degree ?? degree}</dd>
            <dt>Max keys per node</dt><dd>{stats?.maxKeys ?? 2 * degree - 1}</dd>
            <dt>Comparisons</dt><dd>{m.cmp}</dd>
            <dt>Execution time</dt><dd>{m.us} µs</dd>
            <dt>B-Tree rules hold</dt><dd>{stats ? (stats.valid ? 'Yes' : 'No') : '-'}</dd>
          </dl>
          <h2>Operation log</h2>
          <ol className="log">
            {steps.length === 0 && <li className="muted">Steps from the backend appear here.</li>}
            {steps.map((s, i) => (
              <li key={i} ref={i === idx ? logRef : undefined} className={(i === idx ? 'now ' : '') + s.type} onClick={() => { setPlaying(false); setIdx(i); }}>{s.message}</li>
            ))}
          </ol>
        </aside>
      </main>
    </div>
  );
}
