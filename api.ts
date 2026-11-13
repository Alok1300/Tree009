// Thin client for the C++ REST backend. No tree logic lives in the frontend.
export async function call(path: string, body?: object) {
  const r = await fetch('/api' + path, body === undefined ? {} :
    { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body) });
  const data = await r.json().catch(() => ({ success: false, error: 'Unreadable response from backend' }));
  return { ok: r.ok, data };
}
