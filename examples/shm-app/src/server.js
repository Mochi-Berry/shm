import { require } from '../../../node_modules/mochinode/index.js';
import { existsSync } from '../../../node_modules/mochifs/index.js';

async function main() {
    const { Hono } = await require('hono');
    const { streamText } = await require('hono/streaming');
    const { serveStatic } = await require('hono/mochiberry');
    const sqlite = await require('sqlite');

    const db = sqlite.open('app.db');
    db.run('CREATE TABLE IF NOT EXISTS items (' +
        'id INTEGER PRIMARY KEY AUTOINCREMENT, ' +
        'title TEXT NOT NULL, done INTEGER NOT NULL DEFAULT 0)');
    db.run("INSERT OR IGNORE INTO items(id,title,done) VALUES " +
        "(1,'Brew coffee for the RPi cluster',0)," +
        "(2,'Ship SHM to GitHub',1)," +
        "(3,'Keep MochiBerry engine tiny',1)");

    function allItems(q) {
        return q
            ? db.all('SELECT * FROM items WHERE title LIKE ? ORDER BY id', '%' + q + '%')
            : db.all('SELECT * FROM items ORDER BY id');
    }

    const app = new Hono();

    app.use('*', async (c, next) => {
        c.set('started', Date.now());
        c.res.headers.set('x-router', 'hono');
        c.res.headers.set('x-stack', 'SHM');
        await next();
    });

    app.get('/health', (c) => c.json({
        ok: true,
        stack: 'SHM',
        router: 'hono',
        engine: 'MochiBerry',
        sqlite: sqlite.version(),
    }));

    app.get('/hello/:name', (c) => c.json({
        hello: c.req.param('name'),
        q: c.req.query('q') || null,
        via: 'Hono.js',
    }));

    app.get('/items', (c) => {
        const rows = allItems(c.req.query('q'));
        return c.json({ router: 'hono', count: rows.length, items: rows });
    });

    app.get('/items/:id', (c) => {
        const row = db.get('SELECT * FROM items WHERE id = ?', Number(c.req.param('id')));
        return row ? c.json(row) : c.json({ error: 'Not Found' }, 404);
    });

    app.post('/items', async (c) => {
        const body = await c.req.json();
        const title = body.title || 'untitled';
        db.run('INSERT INTO items(title) VALUES(?)', String(title));
        return c.json({ router: 'hono', ok: true, title }, 201);
    });

    app.get('/stream', (c) => streamText(c, async (stream) => {
        await stream.writeln('router=hono');
        await stream.writeln('engine=MochiBerry');
        await stream.write('done');
    }));

    const staticRoot = existsSync('public/index.html') ? 'public' : 'examples/shm-app/public';
    app.use('/*', serveStatic({ root: staticRoot }));

    app.notFound((c) => c.json({ error: 'Hono Not Found', path: c.req.path }, 404));
    app.onError((err, c) => c.json({ error: String(err && err.message ? err.message : err) }, 500));

    const PORT = 8080;
    await app.listen(PORT, () => {
        console.log('SHM app listening on http://127.0.0.1:' + PORT);
        console.log('  engine  : MochiBerry');
        console.log('  sqlite  : ' + sqlite.version());
        console.log('  router  : Hono (/health, /items, /stream)');
    });
}

main();
