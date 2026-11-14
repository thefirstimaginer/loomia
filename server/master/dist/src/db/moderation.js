// Consultas de moderação, dashboard e recursos sociais.
//
// Tudo que o painel admin e o site do jogador precisam além de contas e mapas.
import { one, query, transaction } from '../db/index.js';
import { HttpError } from '../http.js';
export async function dashboardStats(onlineWindowMinutes) {
    const [users, regs, mod, maps, reports, tickets] = await Promise.all([
        one(`SELECT
         count(*) FILTER (WHERE status <> 'banned' AND last_seen_at > now() - ($1 || ' minutes')::interval) AS online,
         count(*) FILTER (WHERE status <> 'banned' AND (last_seen_at IS NULL OR last_seen_at <= now() - ($1 || ' minutes')::interval)) AS offline,
         count(*) AS total
       FROM users`, [String(onlineWindowMinutes)]),
        one(`SELECT
         count(*) FILTER (WHERE created_at > now() - interval '1 day') AS day1,
         count(*) FILTER (WHERE created_at > now() - interval '7 days') AS day7,
         count(*) AS total
       FROM users`),
        one(`SELECT
         (SELECT count(*) FROM bans) AS banned,
         count(*) FILTER (WHERE status = 'removed') AS removed,
         count(*) FILTER (WHERE status <> 'removed') AS active
       FROM users`),
        one(`SELECT count(*) AS published,
              count(*) FILTER (WHERE visible) AS public,
              count(*) FILTER (WHERE NOT visible) AS private,
              count(DISTINCT author_id) AS by_author
         FROM maps`),
        one(`SELECT count(*) FILTER (WHERE status = 'open') AS open,
              count(*) FILTER (WHERE status = 'reviewing') AS reviewing,
              count(*) FILTER (WHERE status IN ('resolved', 'dismissed')) AS resolved
         FROM reports`),
        one(`SELECT count(*) FILTER (WHERE status = 'open') AS open,
              count(*) FILTER (WHERE status = 'reviewing') AS reviewing,
              count(*) FILTER (WHERE status IN ('resolved', 'closed')) AS resolved
         FROM tickets`),
    ]);
    const registrationsSeries = await query(`SELECT to_char(d.day, 'YYYY-MM-DD') AS date, count(u.id)::text AS count
       FROM generate_series(current_date - interval '13 days', current_date, interval '1 day') AS d(day)
       LEFT JOIN users u ON u.created_at::date = d.day
      GROUP BY d.day ORDER BY d.day`);
    const mapsSeries = await query(`SELECT to_char(d.day, 'YYYY-MM-DD') AS date, count(m.id)::text AS count
       FROM generate_series(current_date - interval '13 days', current_date, interval '1 day') AS d(day)
       LEFT JOIN maps m ON m.created_at::date = d.day
      GROUP BY d.day ORDER BY d.day`);
    const moderationSeries = await query(`SELECT kind, count(*)::text AS count FROM account_events
      WHERE kind IN ('banned', 'removed') AND created_at > now() - interval '30 days'
      GROUP BY kind`);
    return {
        users: {
            online: Number(users?.online ?? 0),
            offline: Number(users?.offline ?? 0),
            total: Number(users?.total ?? 0),
        },
        registrations: {
            last24h: Number(regs?.day1 ?? 0),
            last7d: Number(regs?.day7 ?? 0),
            total: Number(regs?.total ?? 0),
            series: registrationsSeries.rows.map((row) => ({ date: row.date, count: Number(row.count) })),
        },
        moderation: {
            banned: Number(mod?.banned ?? 0),
            removed: Number(mod?.removed ?? 0),
            active: Number(mod?.active ?? 0),
            series: moderationSeries.rows.map((row) => ({ kind: row.kind, count: Number(row.count) })),
        },
        maps: {
            published: Number(maps?.published ?? 0),
            public: Number(maps?.public ?? 0),
            private: Number(maps?.private ?? 0),
            byAuthor: Number(maps?.by_author ?? 0),
            series: mapsSeries.rows.map((row) => ({ date: row.date, count: Number(row.count) })),
        },
        reports: {
            open: Number(reports?.open ?? 0),
            reviewing: Number(reports?.reviewing ?? 0),
            resolved: Number(reports?.resolved ?? 0),
        },
        tickets: {
            open: Number(tickets?.open ?? 0),
            reviewing: Number(tickets?.reviewing ?? 0),
            resolved: Number(tickets?.resolved ?? 0),
        },
    };
}
function toAdminPlayer(row, onlineWindowMinutes) {
    const lastSeen = row.last_seen_at ? new Date(row.last_seen_at) : null;
    return {
        id: String(row.id),
        firstName: String(row.first_name),
        lastName: String(row.last_name),
        nickname: row.nickname ?? null,
        email: String(row.email),
        bio: String(row.bio ?? ''),
        role: String(row.role),
        status: String(row.status),
        createdAt: new Date(row.created_at).toISOString(),
        lastSeenAt: lastSeen ? lastSeen.toISOString() : null,
        maps: Number(row.map_count ?? 0),
        online: Boolean(row.status === 'active') && !!lastSeen && Date.now() - lastSeen.getTime() < onlineWindowMinutes * 60_000,
        bannedAt: row.banned_at ? new Date(row.banned_at).toISOString() : null,
    };
}
const PLAYER_SELECT = `
  SELECT u.*, (SELECT count(*) FROM maps m WHERE m.author_id = u.id)::int AS map_count
    FROM users u`;
export async function searchPlayers(term, limit = 50, onlineWindowMinutes = 5) {
    const like = `%${term.trim()}%`;
    const rows = await query(`${PLAYER_SELECT}
      WHERE $1 = '%%'
         OR u.nickname ILIKE $1 OR u.email ILIKE $1
         OR u.first_name ILIKE $1 OR u.last_name ILIKE $1
      ORDER BY u.created_at DESC LIMIT $2`, [like || '%%', limit]);
    return rows.rows.map((row) => toAdminPlayer(row, onlineWindowMinutes));
}
export async function findPlayerById(id, onlineWindowMinutes = 5) {
    const row = await one(`${PLAYER_SELECT} WHERE u.id = $1`, [id]);
    return row ? toAdminPlayer(row, onlineWindowMinutes) : null;
}
export async function isEmailBanned(email) {
    const row = await one(`SELECT reason FROM bans
      WHERE lower(email_lower) = lower($1) AND (expires_at IS NULL OR expires_at > now())
      ORDER BY created_at DESC LIMIT 1`, [email]);
    return row ? { banned: true, reason: row.reason } : { banned: false };
}
export async function recordEvent(kind, userId, actorId = null) {
    await query('INSERT INTO account_events (user_id, kind, actor_id) VALUES ($1, $2, $3)', [userId, kind, actorId]);
}
/**
 * Exclui a conta: os dados pessoais vão embora, mas o email/apelido ficam
 * livres para um novo cadastro (regra do produto).
 */
export async function removePlayer(userId, actorId) {
    return transaction(async (client) => {
        const user = await client.query('SELECT email, nickname FROM users WHERE id = $1', [userId]);
        if (user.rowCount === 0)
            return false;
        await client.query('DELETE FROM users WHERE id = $1', [userId]);
        await client.query('INSERT INTO account_events (user_id, kind, actor_id) VALUES (NULL, $1, $2)', ['removed', actorId]);
        return true;
    });
}
/**
 * Bane: mantém a conta bloqueada, derruba as sessões, queima o email e libera o
 * apelido (SET NULL) para outra pessoa usar.
 */
export async function banPlayer(userId, actor, reason) {
    return transaction(async (client) => {
        const user = await client.query('SELECT email, nickname, role FROM users WHERE id = $1 FOR UPDATE', [userId]);
        if (user.rowCount === 0)
            return false;
        const target = user.rows[0];
        if (target.role === 'admin')
            throw new HttpError(403, 'não é possível banir um administrador', 'forbidden');
        await client.query(`UPDATE users SET status = 'banned', banned_at = now(), nickname = NULL, updated_at = now()
        WHERE id = $1`, [userId]);
        await client.query(`INSERT INTO bans (user_id, email_lower, nickname, reason, banned_by, banned_by_name)
       VALUES ($1, lower($2), $3, $4, $5, $6)`, [userId, target.email, target.nickname, reason, actor.id, actor.nickname ?? 'admin']);
        await client.query('UPDATE sessions SET revoked_at = now() WHERE user_id = $1::bigint AND revoked_at IS NULL', [userId]);
        await client.query('INSERT INTO account_events (user_id, kind, actor_id) VALUES ($1, $2, $3)', [userId, 'banned', actor.id]);
        return true;
    });
}
/** Desfaz o ban (o email volta a ser utilizável). */
export async function unbanPlayer(userId, actorId) {
    return transaction(async (client) => {
        const user = await client.query('SELECT email, status FROM users WHERE id = $1', [userId]);
        if (user.rowCount === 0)
            return false;
        await client.query(`UPDATE users SET status = 'offline', banned_at = NULL, updated_at = now() WHERE id = $1`, [userId]);
        await client.query('DELETE FROM bans WHERE user_id = $1::bigint', [userId]);
        await client.query('INSERT INTO account_events (user_id, kind, actor_id) VALUES ($1, $2, $3)', [userId, 'unbanned', actorId]);
        return true;
    });
}
function toReport(row) {
    return {
        id: String(row.id),
        reporterId: row.reporter_id ? String(row.reporter_id) : null,
        reporterName: String(row.reporter_name),
        targetId: row.target_id ? String(row.target_id) : null,
        targetName: String(row.target_name),
        description: String(row.description),
        status: row.status,
        mapId: row.map_id ?? null,
        resolution: String(row.resolution ?? ''),
        createdAt: new Date(row.created_at).toISOString(),
    };
}
export async function createReport(input) {
    const row = await one(`INSERT INTO reports (reporter_id, reporter_name, target_id, target_name, description, map_id)
     VALUES ($1, $2, $3, $4, $5, $6) RETURNING *`, [input.reporterId, input.reporterName, input.targetId, input.targetName, input.description, input.mapId ?? null]);
    return toReport(row);
}
export async function listReports(status, limit = 100) {
    const rows = await query(`SELECT * FROM reports WHERE ($1 = '' OR status = $1) ORDER BY created_at DESC LIMIT $2`, [status ?? '', limit]);
    return rows.rows.map(toReport);
}
export async function updateReport(id, status, resolution, adminId) {
    const row = await one(`UPDATE reports SET status = $2, resolution = $3, resolved_by = $4::bigint, updated_at = now()
      WHERE id = $1 RETURNING *`, [id, status, resolution, adminId]);
    return row ? toReport(row) : null;
}
function toTicket(row) {
    return {
        id: String(row.id),
        authorId: row.author_id ? String(row.author_id) : null,
        authorName: String(row.author_name),
        category: String(row.category),
        subject: String(row.subject),
        body: String(row.body),
        status: row.status,
        resolution: String(row.resolution ?? ''),
        createdAt: new Date(row.created_at).toISOString(),
    };
}
export async function createTicket(input) {
    const row = await one(`INSERT INTO tickets (author_id, author_name, category, subject, body)
     VALUES ($1, $2, $3, $4, $5) RETURNING *`, [input.authorId, input.authorName, input.category, input.subject, input.body]);
    return toTicket(row);
}
export async function listTickets(options = {}) {
    const rows = await query(`SELECT * FROM tickets
      WHERE ($1 = '' OR status = $1)
        AND ($2 = '' OR author_id = NULLIF($2, '')::bigint)
      ORDER BY created_at DESC LIMIT $3`, [options.status ?? '', options.authorId ?? '', options.limit ?? 100]);
    return rows.rows.map(toTicket);
}
export async function updateTicket(id, status, resolution, adminId) {
    const row = await one(`UPDATE tickets SET status = $2, resolution = $3, resolved_by = $4::bigint, updated_at = now()
      WHERE id = $1 RETURNING *`, [id, status, resolution, adminId]);
    return row ? toTicket(row) : null;
}
