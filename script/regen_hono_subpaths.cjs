const fs = require('fs');
const path = require('path');
const root = 'E:/shm';
const pkg = JSON.parse(fs.readFileSync(root + '/vendor/hono/package.json', 'utf8'));
const base = root + '/node_modules/hono';
let count = 0;
for (const [key, val] of Object.entries(pkg.exports)) {
    if (key === '.' || key.includes('*')) continue;
    const target = val && typeof val === 'object' ? val.import : val;
    if (typeof target !== 'string') continue;
    const dir = path.join(base, key.replace(/^\.\//, ''));
    fs.mkdirSync(dir, { recursive: true });
    const rel = path.relative(dir, path.join(root + '/vendor/hono', target)).split(path.sep).join('/');
    fs.writeFileSync(path.join(dir, 'package.json'), JSON.stringify({ type: 'module', main: 'index.js' }, null, 2) + '\n');
    fs.writeFileSync(path.join(dir, 'index.js'), "export * from '" + rel + "';\n");
    count++;
}
const utilsDir = path.join(root + '/vendor/hono/dist/utils');
for (const file of fs.readdirSync(utilsDir)) {
    if (!file.endsWith('.js')) continue;
    const name = file.slice(0, -3);
    const dir = path.join(base, 'utils', name);
    if (fs.existsSync(path.join(dir, 'package.json'))) continue;
    fs.mkdirSync(dir, { recursive: true });
    const rel = path.relative(dir, path.join(utilsDir, file)).split(path.sep).join('/');
    fs.writeFileSync(path.join(dir, 'package.json'), JSON.stringify({ type: 'module', main: 'index.js' }, null, 2) + '\n');
    fs.writeFileSync(path.join(dir, 'index.js'), "export * from '" + rel + "';\n");
    count++;
}
console.log('generated', count, 'subpath wrappers');
