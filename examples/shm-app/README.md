# SHM demo app

Hono.js is the full router on top of SQLite and one MochiBerry process.

```bash
npm start
```

(or from this directory: `E:/bcf/mochiberry/build_manual/mbjs-host.exe -m src/server.js`)

Open <http://127.0.0.1:8080>.

| Endpoint | Kegunaan |
|----------|----------|
| `GET /` | UI dependency-free |
| `GET /health` | status stack, engine, SQLite |
| `GET /hello/:name?q=` | contoh param + query |
| `GET /items?q=` | list item dari SQLite |
| `GET /items/:id` | satu item |
| `POST /items` | tambah item (`{"title":"..."}`) |
| `GET /stream` | contoh `streamText` Hono |

Stand-alone Hono (port 8081): `npm run start:hono`.

Use `bash script/pick_engine.sh` from the repository root if the canonical
`mbjs.exe` build cannot load native plugins on this host.
