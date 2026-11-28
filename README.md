# SHM — SQLite · Hono.js · MochiBerry

SHM is a web stack that runs **on top of** the MochiBerry engine. It keeps the
engine lightweight: HTTP, SQLite and the `node:*` shims are native `.dll` /
`.so` / `.lbrct` extensions loaded at runtime (dlopen-style), no engine
recompile.

It is derived from the SEVM reference (`E:/sevm`: SQLite · Express.js ·
Vue.js · MochiBerry). **Hono.js is the full router**; Express.js is not used in
SHM. The Vue SPA is replaced by a small dependency-free UI. Hono itself is
the **unpublished upstream source** (`hono` 4.13.23, MIT) vendored under
`vendor/hono`, with only a Fetch-API polyfill and a MochiBerry
request/response adapter around it.

## Layout

```
shm/
├── package.json                  # root manifest (type: module)
├── README.md / AGENTS.md
├── node_modules/                 # JS/framework packages (NodeJS style)
│   ├── mochinode/                # require(), loadNative(), resolver
│   ├── hono/                     # upstream Hono + MochiBerry adapter
│   │   ├── index.js              # Hono subclass: fetch/middleware/listen/serve
│   │   ├── fetch-api.js          # Request/Response/FormData/Blob/Stream polyfill
│   │   ├── mochiberry/           # serve/createRequest/writeResponse/serveStatic
│   │   ├── script/test.js        # upstream-API compatibility test
│   │   └── <subpath>/            # hono/cors, hono/cookie, hono/logger, ...
│   ├── vendor/hono/              # unmodified upstream hono 4.13.23 (MIT)
│   ├── net/                      # node:http surface over mochinode_net
│   ├── sqlite/                   # node:sqlite over mochinode_sqlite
│   ├── fs/, events/, dynalib/ ...
│   └── (mochi* shims)
├── mochi_modules/                # native engine plugins (DLL/so)
├── native/                       # C sources behind the plugins
├── libdynalib/                   # C99 dynamic loader
├── script/, selftest/, tools/, cmake/, docs/
└── examples/shm-app/             # Hono + SQLite demo
    ├── src/server.js             # port 8080: /, /health, /items, /stream (Hono)
    ├── src/hono-only.js          # port 8081: stand-alone Hono
    └── public/index.html         # dependency-free UI
```

## Two module worlds

| | `node_modules/` | `mochi_modules/` |
|---|---|---|
| orientation | JS / script / framework | native engine plugin |
| main content | `package.json` + JS | `.dll` / `.so` / `.lbrct` |
| examples | `hono`, `net`, `sqlite` | `mochinode_net.dll`, `mochinode_sqlite.dll` |

## Running the demo

```bash
cd /e/shm
npm start

curl http://127.0.0.1:8080/
curl http://127.0.0.1:8080/health
curl -X POST http://127.0.0.1:8080/items \
     -H 'content-type: application/json' -d '{"title":"Ship SHM"}'
curl http://127.0.0.1:8080/stream
```

Stand-alone Hono server: `npm run start:hono` (port 8081).

If the canonical `mbjs.exe` cannot load native plugins on this host, run
`bash script/pick_engine.sh` from the repo root to select a working engine
binary (usually `mbjs-host.exe`).

## Upstream Hono API in one minute

```js
import { Hono } from 'hono';
import { cors } from 'hono/cors';

const app = new Hono();
app.use('*', cors());
app.get('/hello/:name', (c) => c.json({ hello: c.req.param('name') }));
app.post('/echo', async (c) => c.json(await c.req.json()));

await app.listen(8081);           // default SHM surface
```

`node_modules/hono` re-exports the real upstream `Hono`, `Context` and all 75
package subpaths (`hono/cors`, `hono/cookie`, `hono/logger`, `hono/validator`,
`hono/jsx/...`, `hono/utils/...`, ...). Only the transport differs: the adapter
turns the engine's `req/res` into upstream Fetch `Request`/`Response` objects.
The polyfill now also provides `Blob`, `File`, `ReadableStream`,
`WritableStream` and `TransformStream`, so multipart bodies and
`stream`/`streamText`/`streamSSE` work upstream. `hono/mochiberry` adds
`serve({ fetch, port })`, `createRequest()`, `writeResponse()` and a
`mochifs`-backed `serveStatic()`. Every thenable is re-scheduled through
`os.setTimeout(0)` because awaiting an already-resolved promise freezes
MochiBerry. Runtime-specific adapters that require Node/Deno/Bun APIs
(`hono/node-server`, `hono/bun`, service workers) still need their host
platform.

## Verify

```bash
node --check node_modules/hono/index.js
node --check node_modules/hono/fetch-api.js
node --check node_modules/hono/mochiberry/index.js
node script/regen_hono_subpaths.cjs
E:/bcf/mochiberry/build_manual/mbjs-host.exe -m node_modules/hono/script/test.js   # HONO_UPSTREAM_ALL_OK
E:/bcf/mochiberry/build_manual/mbjs-host.exe -m selftest/mochi-core.js
E:/bcf/mochiberry/build_manual/mbjs-host.exe -m selftest/mochi-runtime.js
E:/bcf/mochiberry/build_manual/mbjs-host.exe -m selftest/mochi-shims.js
```
