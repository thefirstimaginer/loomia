// Camada HTTP mínima: roteador por método+regex, JSON, cookies e erros.
//
// Sem framework: o master só precisa de uma API pequena e previsível.
export class HttpError extends Error {
    status;
    code;
    constructor(status, message, code) {
        super(message);
        this.status = status;
        this.code = code;
    }
}
export class Router {
    routes = [];
    add(method, pattern, handler) {
        this.routes.push({ method, pattern, handler });
    }
    get(pattern, handler) {
        this.add('GET', pattern, handler);
    }
    post(pattern, handler) {
        this.add('POST', pattern, handler);
    }
    put(pattern, handler) {
        this.add('PUT', pattern, handler);
    }
    delete(pattern, handler) {
        this.add('DELETE', pattern, handler);
    }
    match(method, pathname) {
        for (const route of this.routes) {
            if (route.method !== method)
                continue;
            const match = route.pattern.exec(pathname);
            if (match)
                return { handler: route.handler, params: match.slice(1) };
        }
        return null;
    }
}
export function sendJson(res, status, body, headers = {}) {
    const payload = JSON.stringify(body ?? null);
    res.writeHead(status, {
        'content-type': 'application/json; charset=utf-8',
        'content-length': Buffer.byteLength(payload),
        'cache-control': 'no-store',
        ...headers,
    });
    res.end(payload);
}
export function sendText(res, status, body, contentType = 'text/plain; charset=utf-8') {
    res.writeHead(status, { 'content-type': contentType, 'cache-control': 'no-store' });
    res.end(body);
}
export function readBody(req, limit = 64 * 1024) {
    return new Promise((resolve, reject) => {
        const chunks = [];
        let size = 0;
        req.on('data', (chunk) => {
            size += chunk.length;
            if (size > limit) {
                reject(new HttpError(413, 'corpo da requisição grande demais'));
                req.destroy();
                return;
            }
            chunks.push(chunk);
        });
        req.on('end', () => {
            if (size === 0)
                return resolve({});
            try {
                resolve(JSON.parse(Buffer.concat(chunks).toString('utf8')));
            }
            catch {
                reject(new HttpError(400, 'JSON inválido'));
            }
        });
        req.on('error', reject);
    });
}
export function parseCookies(header) {
    const cookies = new Map();
    if (!header)
        return cookies;
    for (const part of header.split(';')) {
        const index = part.indexOf('=');
        if (index < 0)
            continue;
        const name = part.slice(0, index).trim();
        const value = part.slice(index + 1).trim();
        if (!name)
            continue;
        try {
            cookies.set(name, decodeURIComponent(value));
        }
        catch {
            cookies.set(name, value);
        }
    }
    return cookies;
}
export function serializeCookie(name, value, options = {}) {
    const parts = [`${name}=${encodeURIComponent(value)}`];
    parts.push(`Path=${options.path ?? '/'}`);
    if (options.maxAge !== undefined)
        parts.push(`Max-Age=${Math.floor(options.maxAge)}`);
    if (options.httpOnly !== false)
        parts.push('HttpOnly');
    if (options.secure)
        parts.push('Secure');
    parts.push(`SameSite=${options.sameSite ?? 'Lax'}`);
    return parts.join('; ');
}
export function clientIp(req) {
    const forwarded = req.headers['x-forwarded-for'];
    if (typeof forwarded === 'string' && forwarded.length > 0) {
        return forwarded.split(',')[0].trim();
    }
    const remote = req.socket.remoteAddress ?? 'desconhecido';
    return remote.startsWith('::ffff:') ? remote.slice(7) : remote;
}
