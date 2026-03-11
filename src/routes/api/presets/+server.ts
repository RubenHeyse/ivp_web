import type { RequestHandler } from './$types';
import Database from 'better-sqlite3';
import { json } from '@sveltejs/kit';
import { mkdirSync } from 'fs';
import { resolve } from 'path';

const DB_PATH = resolve('data/presets.db');

function getDb() {
  mkdirSync(resolve('data'), { recursive: true });
  const db = new Database(DB_PATH);
  db.exec(`
    CREATE TABLE IF NOT EXISTS presets (
      id         INTEGER PRIMARY KEY AUTOINCREMENT,
      name       TEXT NOT NULL UNIQUE,
      params     TEXT NOT NULL,
      created_at DATETIME DEFAULT CURRENT_TIMESTAMP
    )
  `);

  // Seed default presets if table is empty
  const count = (db.prepare('SELECT COUNT(*) as n FROM presets').get() as { n: number }).n;
  if (count === 0) {
    const ins = db.prepare('INSERT INTO presets (name, params) VALUES (?, ?)');

    // Balanced starting point — good for learning how the system works
    ins.run('Textbook Default', JSON.stringify({
      M: 1.0, m: 0.3, l: 0.5, q1: 10, q2: 1, q3: 100, q4: 10, r: 0.1, k_swing: 3.0
    }));

    // High q1 penalises cart displacement — cart snaps back to centre after balancing
    ins.run('Position Priority', JSON.stringify({
      M: 1.0, m: 0.3, l: 0.5, q1: 200, q2: 10, q3: 100, q4: 10, r: 0.1, k_swing: 3.0
    }));

    // High R = expensive control effort — gentle, energy-efficient movements
    ins.run('Smooth Operator', JSON.stringify({
      M: 2.0, m: 0.3, l: 0.6, q1: 5, q2: 0.5, q3: 80, q4: 5, r: 2.0, k_swing: 2.0
    }));

    // Low R + high angle weights — snappy response, fast recovery from disturbances
    ins.run('Aggressive Recovery', JSON.stringify({
      M: 0.8, m: 0.2, l: 0.4, q1: 30, q2: 5, q3: 400, q4: 40, r: 0.02, k_swing: 5.0
    }));

    // Heavy pendulum on a heavy cart — slower dynamics, higher forces required
    ins.run('Heavy Payload', JSON.stringify({
      M: 2.5, m: 1.0, l: 0.6, q1: 10, q2: 2, q3: 150, q4: 20, r: 0.2, k_swing: 2.0
    }));

    // Long rod = low natural frequency — slow, graceful oscillations
    ins.run('Long Pendulum', JSON.stringify({
      M: 1.5, m: 0.4, l: 1.2, q1: 10, q2: 1, q3: 120, q4: 15, r: 0.2, k_swing: 1.5
    }));
  }

  return db;
}

export const GET: RequestHandler = () => {
  const db = getDb();
  const rows = db.prepare('SELECT id, name, params FROM presets ORDER BY created_at DESC').all() as {
    id: number; name: string; params: string;
  }[];
  db.close();
  return json(rows.map((r) => ({ ...r, params: JSON.parse(r.params) })));
};

export const POST: RequestHandler = async ({ request }) => {
  const { name, params } = await request.json();
  if (!name || typeof name !== 'string') {
    return json({ error: 'name required' }, { status: 400 });
  }
  const db = getDb();
  db.prepare('INSERT OR REPLACE INTO presets (name, params) VALUES (?, ?)').run(
    name.trim(),
    JSON.stringify(params)
  );
  db.close();
  return json({ ok: true });
};

export const PUT: RequestHandler = async ({ request }) => {
  const { id, params } = await request.json();
  if (!id || typeof id !== 'number') {
    return json({ error: 'id required' }, { status: 400 });
  }
  const db = getDb();
  const result = db.prepare('UPDATE presets SET params = ? WHERE id = ?').run(
    JSON.stringify(params),
    id
  );
  db.close();
  if (result.changes === 0) {
    return json({ error: 'preset not found' }, { status: 404 });
  }
  return json({ ok: true });
};

export const DELETE: RequestHandler = ({ url }) => {
  const id = url.searchParams.get('id');
  if (!id) return json({ error: 'id required' }, { status: 400 });
  const db = getDb();
  db.prepare('DELETE FROM presets WHERE id = ?').run(Number(id));
  db.close();
  return json({ ok: true });
};
