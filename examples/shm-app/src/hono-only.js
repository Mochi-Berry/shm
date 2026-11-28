import { require } from '../../../node_modules/mochinode/index.js';

async function main() {
    const { Hono } = await require('hono');
    const { streamText } = await require('hono/streaming');
    const sqlite = await require('sqlite');

    const db = sqlite.open('app.db');
    db.run('CREATE TABLE IF NOT EXISTS items (' +
        'id INTEGER PRIMARY KEY AUTOINCREMENT, title TEXT NOT NULL, ' +
        'done INTEGER NOT NULL DEFAULT 0)');

    const app = new Hono();

    app.get('/health', (c) => c.json({ ok: true, router: 'hono', sqlite: sqlite.version() }));
    app.get('/items', (c) => c.json({ items: db.all('SELECT * FROM items ORDER BY id') }));
    app.get('/items/:id', (c) => c.json({
        item: db.get('SELECT * FROM items WHERE id = ?', Number(c.req.param('id'))),
    }));
    app.post('/items', async (c) => {
        const title = (await c.req.json()).title || 'untitled';
        db.run('INSERT INTO items(title) VALUES(?)', String(title));
        return c.json({ ok: true, title }, 201);
    });
    app.get('/stream', (c) => streamText(c, async (stream) => {
        await stream.writeln('router=hono');
        await stream.writeln('engine=MochiBerry');
        await stream.write('done');
    }));

    const PORT = 8081;
    await app.listen(PORT, () => {
        console.log('SHM/Hono-only listening on http://127.0.0.1:' + PORT);
    });
}

main();
