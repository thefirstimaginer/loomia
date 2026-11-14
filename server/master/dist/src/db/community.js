// Dados de comunidade: visitas/estrelas de mapas, fórum e blog.
//
// Consultas pequenas e diretas — o mesmo estilo dos outros módulos de db.
import { one, query, transaction } from './index.js';
import { toAvatar, toMapInfo } from './repo.js';
const triple = (value) => [value[0], value[1], value[2]];
function toAvatarNullable(row) {
    return row ? toAvatar(row) : null;
}
export async function mapDetail(mapId, viewerId) {
    const meta = await one(`SELECT m.*, u.nickname AS author_nickname
       FROM maps m LEFT JOIN users u ON u.id = m.author_id
      WHERE m.id = $1`, [mapId]);
    if (!meta)
        return null;
    const [stats, avatarRow] = await Promise.all([
        one(`SELECT
         (SELECT count(*) FROM map_visits WHERE map_id = $1) AS visits,
         (SELECT count(*) FROM map_stars WHERE map_id = $1) AS stars,
         (SELECT count(*) FROM map_stars WHERE map_id = $1) AS star_count`, [mapId]),
        meta.author_id
            ? one(`SELECT * FROM avatars WHERE user_id = $1::bigint ORDER BY is_active DESC, created_at ASC LIMIT 1`, [meta.author_id])
            : Promise.resolve(null),
    ]);
    let starred = false;
    if (viewerId) {
        const found = await one('SELECT user_id FROM map_stars WHERE map_id = $1 AND user_id = $2::bigint', [
            mapId,
            viewerId,
        ]);
        starred = Boolean(found);
    }
    return {
        ...toMapInfo(meta),
        visits: Number(stats?.visits ?? 0),
        stars: Number(stats?.stars ?? 0),
        starCount: Number(stats?.star_count ?? 0),
        authorNickname: meta.author_nickname ?? null,
        authorAvatar: toAvatarNullable(avatarRow ?? undefined),
        starred,
    };
}
/** Registra uma visita (chamado no launch do mapa). */
export async function recordVisit(mapId, userId) {
    await query('INSERT INTO map_visits (map_id, user_id) VALUES ($1, $2::bigint)', [mapId, userId]);
}
/** Alterna a estrela do jogador no mapa. Devolve o total e se ficou marcada. */
export async function toggleStar(mapId, userId) {
    return transaction(async (client) => {
        const removed = await client.query('DELETE FROM map_stars WHERE map_id = $1 AND user_id = $2::bigint RETURNING user_id', [
            mapId,
            userId,
        ]);
        if (removed.rowCount === 0) {
            await client.query('INSERT INTO map_stars (map_id, user_id) VALUES ($1, $2::bigint) ON CONFLICT DO NOTHING', [mapId, userId]);
        }
        const total = await client.query('SELECT count(*)::text AS count FROM map_stars WHERE map_id = $1', [mapId]);
        const starred = removed.rowCount === 0;
        return { stars: Number(total.rows[0]?.count ?? 0), starred };
    });
}
function toRoom(row) {
    return {
        id: String(row.id),
        title: row.title,
        description: row.description,
        authorId: row.author_id ? String(row.author_id) : null,
        authorName: row.author_name,
        replies: Number(row.replies),
        lastActivityAt: row.last_activity.toISOString(),
        createdAt: row.created_at.toISOString(),
    };
}
export async function listForumRooms(limit = 50) {
    const rows = await query(`SELECT r.*, (SELECT count(*) FROM forum_posts p WHERE p.room_id = r.id) AS replies
       FROM forum_rooms r ORDER BY r.last_activity DESC LIMIT $1`, [limit]);
    return rows.rows.map(toRoom);
}
export async function createForumRoom(input) {
    const row = await one(`INSERT INTO forum_rooms (author_id, author_name, title, description)
     VALUES ($1::bigint, $2, $3, $4)
     RETURNING *, 0 AS replies`, [input.authorId, input.authorName, input.title, input.description]);
    return toRoom(row);
}
export async function findForumRoom(id) {
    const row = await one(`SELECT r.*, (SELECT count(*) FROM forum_posts p WHERE p.room_id = r.id) AS replies
       FROM forum_rooms r WHERE r.id = $1`, [id]);
    return row ? toRoom(row) : null;
}
export async function listForumPosts(roomId, limit = 200) {
    const rows = await query(`SELECT p.id, p.room_id, p.author_id, p.author_name, p.body, p.created_at,
            a.id AS avatar_id, a.body_color, a.shirt_color, a.pants_color, a.hat, a.is_active, a.created_at AS avatar_created_at
       FROM forum_posts p
       LEFT JOIN avatars a ON a.user_id = p.author_id AND a.is_active
      WHERE p.room_id = $1
      ORDER BY p.created_at ASC LIMIT $2`, [roomId, limit]);
    return rows.rows.map((row) => ({
        id: String(row.id),
        roomId: String(row.room_id),
        authorId: row.author_id ? String(row.author_id) : null,
        authorName: row.author_name,
        body: row.body,
        createdAt: row.created_at.toISOString(),
        authorAvatar: row.avatar_id && row.body_color
            ? {
                id: String(row.avatar_id),
                name: '',
                bodyColor: triple(row.body_color ?? []),
                shirtColor: triple(row.shirt_color ?? []),
                pantsColor: triple(row.pants_color ?? []),
                hat: row.hat ?? null,
                isActive: Boolean(row.is_active),
                createdAt: row.avatar_created_at.toISOString(),
            }
            : null,
    }));
}
export async function createForumPost(input) {
    return transaction(async (client) => {
        const inserted = await client.query(`INSERT INTO forum_posts (room_id, author_id, author_name, body)
       VALUES ($1, $2::bigint, $3, $4)
       RETURNING id, created_at`, [input.roomId, input.authorId, input.authorName, input.body]);
        await client.query('UPDATE forum_rooms SET last_activity = now() WHERE id = $1', [input.roomId]);
        const row = inserted.rows[0];
        return {
            id: String(row.id),
            roomId: String(input.roomId),
            authorId: input.authorId,
            authorName: input.authorName,
            body: input.body,
            authorAvatar: null,
            createdAt: row.created_at.toISOString(),
        };
    });
}
function toBlog(row) {
    return {
        id: String(row.id),
        slug: row.slug,
        title: row.title,
        summary: row.summary,
        body: row.body,
        author: row.author,
        tag: row.tag,
        createdAt: row.created_at.toISOString(),
    };
}
export async function listBlogPosts(limit = 30) {
    const rows = await query('SELECT * FROM blog_posts ORDER BY created_at DESC LIMIT $1', [limit]);
    return rows.rows.map(toBlog);
}
export async function findBlogPost(slug) {
    const row = await one('SELECT * FROM blog_posts WHERE slug = $1', [slug]);
    return row ? toBlog(row) : null;
}
/** Cria/atualiza uma notícia (usado pelo painel admin). */
export async function upsertBlogPost(input) {
    const row = await one(`INSERT INTO blog_posts (slug, author, title, tag, summary, body)
     VALUES ($1, $2, $3, $4, $5, $6)
     ON CONFLICT (slug) DO UPDATE
        SET author = EXCLUDED.author, title = EXCLUDED.title, tag = EXCLUDED.tag,
            summary = EXCLUDED.summary, body = EXCLUDED.body, updated_at = now()
     RETURNING *`, [input.slug, input.author, input.title, input.tag, input.summary, input.body]);
    return toBlog(row);
}
/** Todos os jogadores da rede (para a aba Amigos), com o avatar ativo. */
export async function listNetworkPlayers(limit = 200) {
    const rows = await query(`SELECT u.id, u.nickname, u.bio,
            (u.last_seen_at IS NOT NULL AND u.last_seen_at > now() - interval '5 minutes') AS online,
            a.id AS avatar_id, a.body_color, a.shirt_color, a.pants_color, a.hat, a.is_active, a.created_at AS avatar_created_at
       FROM users u
       LEFT JOIN avatars a ON a.user_id = u.id AND a.is_active
      WHERE u.status <> 'banned' AND u.nickname IS NOT NULL AND u.role = 'player'
      ORDER BY online DESC, u.nickname
      LIMIT $1`, [limit]);
    return rows.rows.map((row) => ({
        id: String(row.id),
        nickname: row.nickname,
        bio: row.bio ?? '',
        online: Boolean(row.online),
        avatar: row.avatar_id && row.body_color
            ? {
                id: String(row.avatar_id),
                name: '',
                bodyColor: triple(row.body_color ?? []),
                shirtColor: triple(row.shirt_color ?? []),
                pantsColor: triple(row.pants_color ?? []),
                hat: row.hat ?? null,
                isActive: Boolean(row.is_active),
                createdAt: row.avatar_created_at.toISOString(),
            }
            : null,
    }));
}
