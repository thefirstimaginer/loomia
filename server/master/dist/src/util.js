// Utilidades comuns: relógio, tokens, JSON em disco e logger.
import { randomBytes } from 'node:crypto';
export const now = () => Date.now();
export function randomToken(bytes = 18) {
    return randomBytes(bytes).toString('base64url');
}
const LEVELS = { debug: 10, info: 20, warn: 30, error: 40 };
export function createLogger(level = process.env.LOOMIA_LOG ?? 'info') {
    const threshold = LEVELS[level] ?? 20;
    const stamp = () => new Date().toISOString().slice(11, 19);
    return {
        debug: (...args) => threshold <= 10 && console.debug(`[${stamp()}] [debug]`, ...args),
        info: (...args) => threshold <= 20 && console.log(`[${stamp()}] [info]`, ...args),
        warn: (...args) => threshold <= 30 && console.warn(`[${stamp()}] [warn]`, ...args),
        error: (...args) => threshold <= 40 && console.error(`[${stamp()}] [error]`, ...args),
    };
}
/** Rate limit em memória por chave (IP/rota). */
export class RateLimiter {
    sweepMs;
    buckets = new Map();
    constructor(sweepMs = 60_000) {
        this.sweepMs = sweepMs;
        const timer = setInterval(() => this.sweep(), sweepMs);
        timer.unref();
    }
    /** Consome uma tentativa; devolve os segundos de espera (0 = liberado). */
    take(key, max, windowMs) {
        const time = now();
        const bucket = this.buckets.get(key);
        if (!bucket || bucket.reset < time) {
            this.buckets.set(key, { count: 1, reset: time + windowMs });
            return 0;
        }
        bucket.count += 1;
        if (bucket.count <= max)
            return 0;
        return Math.ceil((bucket.reset - time) / 1000);
    }
    sweep() {
        const time = now();
        for (const [key, bucket] of this.buckets) {
            if (bucket.reset < time)
                this.buckets.delete(key);
        }
    }
}
