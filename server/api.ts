import { randomBytes } from 'node:crypto'
import { DatabaseSync } from 'node:sqlite'
import { mkdirSync } from 'node:fs'
import { join } from 'node:path'
import type { IncomingMessage, ServerResponse } from 'node:http'
import { initial, type State } from '../src/world.ts'
import { act, GameError } from './game.ts'

export function gameApi(folder = process.env.GAME_DATA_DIR || '.local') {
  mkdirSync(folder, { recursive: true })
  const db = new DatabaseSync(join(folder, 'city.sqlite'))
  db.exec(
    'PRAGMA journal_mode=WAL; CREATE TABLE IF NOT EXISTS saves (id TEXT PRIMARY KEY, revision INTEGER NOT NULL, body TEXT NOT NULL)',
  )
  const read = db.prepare('SELECT body FROM saves WHERE id=?')
  const insert = db.prepare('INSERT INTO saves VALUES (?,0,?)')
  const update = db.prepare('UPDATE saves SET revision=?, body=? WHERE id=? AND revision=?')
  async function middleware(req: IncomingMessage, res: ServerResponse, next: () => void) {
    const path = req.url?.split('?')[0]
    if (!path?.startsWith('/api/')) {
      next()
      return
    }
    function json(status: number, body: unknown) {
      res.writeHead(status, {
        'Content-Type': 'application/json; charset=utf-8',
        'Cache-Control': 'no-store',
      })
      res.end(JSON.stringify(body))
    }
    try {
      if (path !== '/api/state' && path !== '/api/action') {
        json(404, {})
        return
      }
      if (
        (path === '/api/state' && req.method !== 'GET') ||
        (path === '/api/action' && req.method !== 'POST')
      ) {
        json(405, {})
        return
      }
      if (req.headers.origin && new URL(req.headers.origin).host !== req.headers.host) {
        json(403, {})
        return
      }
      let id = req.headers.cookie?.match(/(?:^|;\s*)svoi=([a-f0-9]{48})(?:;|$)/)?.[1]
      const row = id ? read.get(id) : undefined
      let state: State
      if (row) state = JSON.parse(row.body as string)
      else if (path === '/api/state') {
        id = randomBytes(24).toString('hex')
        state = initial()
        insert.run(id, JSON.stringify(state))
        res.setHeader(
          'Set-Cookie',
          'svoi=' + id + '; HttpOnly; SameSite=Lax; Path=/; Max-Age=31536000',
        )
      } else {
        json(401, { error: '请刷新页面以载入存档。' })
        return
      }
      if (path === '/api/state') {
        json(200, { state })
        return
      }
      let body = ''
      for await (const chunk of req) {
        body += chunk.toString()
        if (Buffer.byteLength(body) > 12000) {
          json(413, { error: '请求过长。' })
          return
        }
      }
      let data
      try {
        data = JSON.parse(body)
      } catch {
        json(400, { error: '请求格式无效。' })
        return
      }
      if (!data || typeof data !== 'object' || !data.action || typeof data.action !== 'object') {
        json(400, { error: '缺少操作。' })
        return
      }
      if (data.revision !== state.revision) {
        json(409, { state, error: '已载入最新进度。' })
        return
      }
      const revision = state.revision
      const reply = await act(state, data.action)
      state.revision++
      const saved = update.run(state.revision, JSON.stringify(state), id!, revision)
      if (!saved.changes) {
        json(409, {
          state: JSON.parse(read.get(id!)!.body as string),
          error: '进度已在另一窗口更新。',
        })
        return
      }
      json(200, { state, reply })
    } catch (err) {
      json(err instanceof GameError ? 400 : 500, {
        error: err instanceof GameError ? err.message : '本次操作未保存，请重试。',
      })
    }
  }
  return { middleware, close: () => db.close() }
}
