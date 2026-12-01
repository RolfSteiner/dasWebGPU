// Serves this folder on 127.0.0.1:  node serve.mjs [port]
import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';
import { extname, join, normalize, sep } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('.', import.meta.url));
const port = Number(process.argv[2] ?? 8391);
const types = {
	'.html': 'text/html; charset=utf-8',
	'.mjs': 'text/javascript',
	'.js': 'text/javascript',
	'.wasm': 'application/wasm',
};

createServer(async (request, response) => {
	const path = decodeURIComponent(new URL(request.url, 'http://127.0.0.1').pathname);
	const file = normalize(join(root, path === '/' ? 'index.html' : path));
	if (!file.startsWith(root.endsWith(sep) ? root : root + sep)) {
		response.writeHead(403).end();
		return;
	}
	try {
		const body = await readFile(file);
		response.writeHead(200, { 'Content-Type': types[extname(file)] ?? 'application/octet-stream', 'Cache-Control': 'no-store' });
		response.end(body);
	} catch {
		response.writeHead(404).end('not found');
	}
}).listen(port, '127.0.0.1', () => console.log(`http://127.0.0.1:${port}/`));
