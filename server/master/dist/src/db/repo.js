// Repositório de dados: contas, avatares e mapas.
import { one, query, transaction } from '../db/index.js';
import { HttpError } from '../http.js';
export function toPublicUser(row) {
    return {
        id: String(row.id),
        firstName: row.first_name,
        lastName: row.last_name,
        nickname: row.nickname,
        email: row.email,
        bio: row.bio ?? '',
        role: row.role ?? 'player',
        status: row.status ?? 'active',
        createdAt: row.created_at.toISOString(),
        lastLoginAt: row.last_login_at ? row.last_login_at.toISOString() : null,
        lastSeenAt: row.last_seen_at ? row.last_seen_at.toISOString() : null,
    };
}
export async function findUserById(id) {
    return one('SELECT * FROM users WHERE id = $1', [id]);
}
/** Busca pelo email OU pelo apelido (o "login" aceita os dois). */
export async function findUserByLogin(login) {
    // Comparação sem diferenciar maiúsculas (o banco guarda o texto como veio).
    return one('SELECT * FROM users WHERE lower(email) = lower($1) OR lower(nickname) = lower($1) LIMIT 1', [login.trim()]);
}
export async function createUser(input) {
    try {
        const row = await one(`INSERT INTO users (first_name, last_name, nickname, email, password_hash)
       VALUES ($1, $2, $3, $4, $5)
       RETURNING *`, [input.firstName, input.lastName, input.nickname, input.email, input.passwordHash]);
        if (!row)
            throw new Error('insert sem retorno');
        return row;
    }
    catch (error) {
        const code = error.code;
        const constraint = error.constraint ?? '';
        if (code === '23505' || code === '23000') {
            // Índices únicos: users_email_lower_idx / users_nickname_lower_idx.
            if (constraint.includes('email'))
                throw new HttpError(409, 'esse email já está cadastrado', 'email_taken');
            if (constraint.includes('nickname'))
                throw new HttpError(409, 'esse apelido já está em uso', 'nickname_taken');
            throw new HttpError(409, 'conta já existente', 'taken');
        }
        throw error;
    }
}
export async function touchLogin(userId) {
    await query('UPDATE users SET last_login_at = now(), updated_at = now() WHERE id = $1', [userId]);
}
export async function updateProfile(userId, fields) {
    return one(`UPDATE users
        SET first_name = COALESCE($2, first_name),
            last_name  = COALESCE($3, last_name),
            updated_at = now()
      WHERE id = $1
      RETURNING *`, [userId, fields.firstName ?? null, fields.lastName ?? null]);
}
const triple = (value) => [value[0], value[1], value[2]];
export function toAvatar(row) {
    return {
        id: String(row.id),
        name: row.name,
        bodyColor: triple(row.body_color),
        shirtColor: triple(row.shirt_color),
        pantsColor: triple(row.pants_color),
        hat: row.hat ?? null,
        isActive: row.is_active,
        createdAt: row.created_at.toISOString(),
    };
}
export async function listAvatars(userId) {
    const rows = await query('SELECT * FROM avatars WHERE user_id = $1::bigint ORDER BY is_active DESC, created_at ASC', [userId]);
    return rows.rows.map(toAvatar);
}
export async function countAvatars(userId) {
    const row = await one('SELECT count(*)::text AS count FROM avatars WHERE user_id = $1::bigint', [userId]);
    return Number(row?.count ?? 0);
}
const MAX_AVATARS = 12;
export async function createAvatar(userId, input) {
    return transaction(async (client) => {
        const count = await client.query('SELECT count(*)::text AS count FROM avatars WHERE user_id = $1::bigint', [userId]);
        if (Number(count.rows[0]?.count ?? 0) >= MAX_AVATARS) {
            throw new HttpError(409, `limite de ${MAX_AVATARS} avatares por conta atingido`, 'avatar_limit');
        }
        // Se o usuário marcar como ativo, desativa o anterior.
        if (input.isActive !== false) {
            await client.query('UPDATE avatars SET is_active = false WHERE user_id = $1::bigint', [userId]);
        }
        const inserted = await client.query(`INSERT INTO avatars (user_id, name, body_color, shirt_color, pants_color, hat, is_active)
       VALUES ($1, $2, $3, $4, $5, $6, $7)
       RETURNING *`, [userId, input.name, input.bodyColor, input.shirtColor, input.pantsColor, input.hat, input.isActive !== false]);
        return toAvatar(inserted.rows[0]);
    });
}
export async function updateAvatar(userId, avatarId, input) {
    return transaction(async (client) => {
        if (input.isActive) {
            await client.query('UPDATE avatars SET is_active = false WHERE user_id = $1::bigint', [userId]);
        }
        const updated = await client.query(`UPDATE avatars
          SET name = $3, body_color = $4, shirt_color = $5, pants_color = $6, hat = $7,
              is_active = $8, updated_at = now()
        WHERE id = $2 AND user_id = $1::bigint
        RETURNING *`, [userId, avatarId, input.name, input.bodyColor, input.shirtColor, input.pantsColor, input.hat, Boolean(input.isActive)]);
        return updated.rows[0] ? toAvatar(updated.rows[0]) : null;
    });
}
export async function activateAvatar(userId, avatarId) {
    return transaction(async (client) => {
        const found = await client.query('SELECT id FROM avatars WHERE id = $1 AND user_id = $2::bigint', [avatarId, userId]);
        if (found.rowCount === 0)
            return null;
        await client.query('UPDATE avatars SET is_active = false WHERE user_id = $1::bigint', [userId]);
        const updated = await client.query('UPDATE avatars SET is_active = true, updated_at = now() WHERE id = $1 RETURNING *', [avatarId]);
        return updated.rows[0] ? toAvatar(updated.rows[0]) : null;
    });
}
export async function deleteAvatar(userId, avatarId) {
    return transaction(async (client) => {
        const removed = await client.query('DELETE FROM avatars WHERE id = $1 AND user_id = $2::bigint RETURNING is_active AS was_active', [avatarId, userId]);
        if (removed.rowCount === 0)
            return false;
        if (removed.rows[0]?.was_active) {
            // Promove o mais antigo a ativo, para o jogador nunca ficar sem avatar.
            await client.query(`UPDATE avatars SET is_active = true
          WHERE id = (SELECT id FROM avatars WHERE user_id = $1::bigint ORDER BY created_at ASC LIMIT 1)`, [userId]);
        }
        return true;
    });
}
export function toMapInfo(row) {
    return {
        id: row.id,
        name: row.name,
        description: row.description,
        author: row.author_name,
        authorId: row.author_id ? String(row.author_id) : null,
        maxPlayers: row.max_players,
        blocks: row.blocks,
        version: row.version,
        visibility: row.visible ? 'public' : 'private',
        createdAt: row.created_at.toISOString(),
        updatedAt: row.updated_at.toISOString(),
    };
}
export async function listPublicMaps(search, limit = 60) {
    const term = `%${search.trim()}%`;
    const rows = await query(`SELECT * FROM maps
      WHERE visible = true
        AND ($1 = '%%' OR name ILIKE $1 OR description ILIKE $1 OR author_name ILIKE $1)
      ORDER BY updated_at DESC
      LIMIT $2`, [term || '%%', limit]);
    return rows.rows.map(toMapInfo);
}
export async function listMapsByAuthor(userId) {
    const rows = await query('SELECT * FROM maps WHERE author_id = $1 ORDER BY updated_at DESC', [userId]);
    return rows.rows.map(toMapInfo);
}
export async function findMap(id) {
    return one('SELECT * FROM maps WHERE id = $1', [id]);
}
