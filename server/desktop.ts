import { createServer } from 'node:http'
import { mkdirSync, existsSync, readFileSync } from 'node:fs'
import { resolve, join } from 'node:path'
import { pathToFileURL, fileURLToPath } from 'node:url'
import { execFileSync } from 'node:child_process'
import { DatabaseSync } from 'node:sqlite'
import { WebSocketServer, WebSocket } from 'ws'
import { initial, opening, type State, type Level } from '../src/world.ts'
import { act } from './game.ts'
import { installedModels } from './local-models.ts'
import { Cloud, type Voice } from './voice.ts'
import { respond, translation, nextDay, type Turn } from './russian.ts'
import {
  cityOf,
  positions,
  places,
  talk,
  localAction,
  distance,
  residents,
  zone,
  verifyPosition,
  type Resident,
  type Vec,
} from './block.ts'

type Action = {
  kind: string
  point: Vec
  actor?: Resident
  text?: string
  target?: string
  pcm?: string
  revision: number
  id: string
}
type Output = {
  reply: string
  zh: string
  gesture: string
  voice?: Voice
  heard?: string
  state: State
  actor?: Resident
  cards?: { ru: string; zh: string; cue: string }[]
}
const voiceById = (id: Resident) => residents[id].voice
export function migrate(old: State): State {
  const s = structuredClone(old)
  if (
    ![1, 2].includes(s.version) ||
    !Number.isInteger(s.revision) ||
    !Array.isArray(s.journal) ||
    !Number.isFinite(s.money) ||
    !Number.isInteger(s.day) ||
    !s.contacts
  )
    throw Error('旧存档格式无效。')
  s.version = 2
  cityOf(s)
  return s
}
function publicView(s: State, actor?: Resident) {
  const state = { ...s, metrics: [], journal: s.journal.slice(-40) }
  return {
    state,
    actors: positions(s),
    actor,
    cards: actor ? talk(s, actor).lines.map(({ ru, zh, cue }) => ({ ru, zh, cue })) : [],
  }
}
export function desktop(folder: string, token: string, env: NodeJS.ProcessEnv = process.env) {
  mkdirSync(folder, { recursive: true })
  const db = new DatabaseSync(join(folder, 'desktop.sqlite'))
  db.exec(`PRAGMA journal_mode=WAL;
 CREATE TABLE IF NOT EXISTS home(slot INTEGER PRIMARY KEY,revision INTEGER,body TEXT);
 CREATE TABLE IF NOT EXISTS receipts(id TEXT PRIMARY KEY, response TEXT);`)
  const read = () =>
    JSON.parse(db.prepare('SELECT body FROM home WHERE slot=1').get()!.body as string) as State
  const first = migrate(initial())
  db.prepare('INSERT OR IGNORE INTO home VALUES(1,0,?)').run(JSON.stringify(first))
  const cloud = new Cloud(db, folder, env)
  const casual = new Map<string, Turn[]>()
  let lastConversation = ''
  async function handle(a: Action, signal: AbortSignal): Promise<Output> {
    if (!a || typeof a.id !== 'string' || !/^[a-z0-9-]{1,72}$/i.test(a.id))
      throw Error('请求编号无效。')
    const s = read()
    const prior = db.prepare('SELECT response FROM receipts WHERE id=?').get(a.id)
    if (prior) {
      const receipt = JSON.parse(prior.response as string)
      return { ...receipt, ...publicView(s, receipt.actor) }
    }
    if (a.revision !== s.revision) throw Error('进度已更新，已重新同步。')
    const c = cityOf(s)
    verifyPosition(s, a.point)
    c.position = a.point
    const actor = a.actor
    if (
      actor !== undefined &&
      (!Object.hasOwn(residents, actor) ||
        distance(positions(s)[actor], a.point) > 3.6 ||
        zone(a.point) !== zone(positions(s)[actor]))
    )
      throw Error('请走到对方面前。')
    let reply = '',
      zh = '',
      gesture = 'neutral',
      heard = '',
      voice: Voice | undefined
    const spot = zone(a.point)
    if (a.kind === 'start' || a.kind === 'talk') {
      if (!actor) throw Error('请选择一位街坊。')
      voice = voiceById(actor)
      if (lastConversation !== actor || a.kind === 'start') {
        casual.clear()
        lastConversation = actor
      }
      if (a.kind === 'start') {
        cloud.local?.warm()
        reply = talk(s, actor).greeting
        zh = translation(reply)
      } else {
        heard = a.pcm
          ? await cloud.transcribe(Buffer.from(a.pcm, 'base64'), signal)
          : (a.text?.trim() ?? '')
        if (!heard || heard.length > 600) throw Error('请输入 1–600 个字符。')
        const recent = structuredClone(casual.get(actor) ?? [])
        const result = await respond(s, actor, heard, cloud, recent, signal)
        reply = result.reply
        zh = result.zh
        gesture = result.gesture
        if (!signal.aborted && actor === lastConversation) casual.set(actor, recent)
      }
    } else if (a.kind === 'interact') {
      reply = localAction(s, a.target ?? '')
      if (a.target === 'unload') voice = 'lena'
    } else if (a.kind === 'rest') {
      if (
        !s.key ||
        !c.homeOpen ||
        !c.dropped ||
        spot !== 'flat' ||
        distance(a.point, places.bed) > 3.2
      )
        throw Error('请先放下行李，再到卧室休息。')
      const original = s.district
      s.district = 'yard'
      await act(s, { type: 'rest' })
      s.district = original
      nextDay(s)
      reply = 'Доброе утро!'
      zh = '早上好！'
    } else if (a.kind === 'level') {
      if (!['A2', 'B1', 'B2', 'C1'].includes(a.target ?? '')) throw Error('请选择俄语辅助级别。')
      c.sceneLevels[spot] = a.target as Level
    } else if (a.kind === 'word') {
      const priorPhrase = s.lastPhrase
      if (!priorPhrase) throw Error('先听一句俄语。')
      if (!c.words.some((w) => w.ru === priorPhrase.ru)) c.words.push(priorPhrase)
    } else if (a.kind === 'clock') {
      s.minute = Math.min(1425, s.minute + 5)
    } else if (a.kind === 'letter') {
      reply = opening
      zh = '钥匙在列娜的店里，从院子进。'
      voice = 'landlord'
    } else if (a.kind === 'replay') {
      if (!s.lastPhrase) throw Error('还没有可以重听的对话。')
      reply = s.lastPhrase.ru
      zh = s.lastPhrase.zh
      voice = s.lastPhrase.voice
    } else if (a.kind !== 'walk') throw Error('未知操作。')
    if (voice && reply) s.lastPhrase = { ru: reply, zh, voice }
    signal.throwIfAborted()
    s.revision++
    const receipt = { reply, zh, gesture, voice, heard, actor }
    db.exec('BEGIN IMMEDIATE')
    try {
      const result = db
        .prepare('UPDATE home SET revision=?,body=? WHERE slot=1 AND revision=?')
        .run(s.revision, JSON.stringify(s), a.revision)
      if (result.changes !== 1) throw Error('进度已更新。')
      db.prepare('INSERT INTO receipts VALUES(?,?)').run(a.id, JSON.stringify(receipt))
      db.prepare('DELETE FROM receipts WHERE rowid<=(SELECT max(rowid)-128 FROM receipts)').run()
      db.exec('COMMIT')
    } catch (err) {
      db.exec('ROLLBACK')
      throw err
    }
    return { ...receipt, ...publicView(s, actor) }
  }
  function legacy() {
    const path = join(folder, 'import.json')
    if (!existsSync(path) || read().revision !== 0) return null
    const old = JSON.parse(readFileSync(path, 'utf8'))
    if (old.version !== 1) throw Error('需要原浏览器版存档。')
    return migrate(old)
  }
  function importOld() {
    const s = legacy()
    if (!s) throw Error('只能在全新存档导入。')
    s.revision = Math.max(1, s.revision)
    db.prepare('UPDATE home SET revision=?,body=? WHERE slot=1 AND revision=0').run(
      s.revision,
      JSON.stringify(s),
    )
    return publicView(s)
  }
  const authorized = (header: string | undefined, origin?: string) =>
    !!token &&
    header === 'Bearer ' + token &&
    (!origin || origin === 'null' || /^https?:\/\/127\.0\.0\.1(?::\d{1,5})?$/.test(origin))
  const server = createServer(async (req, res) => {
    const send = (code: number, data: unknown) => {
      res.writeHead(code, {
        'Content-Type': 'application/json; charset=utf-8',
        'Cache-Control': 'no-store',
      })
      res.end(JSON.stringify(data))
    }
    if (!authorized(req.headers.authorization, req.headers.origin)) {
      send(403, {})
      return
    }
    try {
      if (req.method === 'GET' && req.url === '/api/state') {
        const s = read()
        send(200, {
          ...publicView(s),
          usage: cloud.usage(),
          canImport: s.revision === 0 && existsSync(join(folder, 'import.json')),
        })
        return
      }
      if (req.method === 'GET' && req.url === '/api/health') {
        send(200, await cloud.check())
        return
      }
      if (req.method === 'POST' && req.url === '/api/import') {
        send(200, importOld())
        return
      }
      if (req.method === 'POST' && req.url === '/api/action') {
        const chunks: Buffer[] = []
        let size = 0
        for await (const chunk of req) {
          size += chunk.length
          if (size > 1400000) {
            send(413, {})
            return
          }
          chunks.push(chunk)
        }
        send(
          200,
          await handle(JSON.parse(Buffer.concat(chunks).toString()), new AbortController().signal),
        )
        return
      }
      send(404, {})
    } catch (err) {
      send(400, { error: err instanceof Error ? err.message : '请求无效。', ...publicView(read()) })
    }
  })
  const sockets = new WebSocketServer({ noServer: true, maxPayload: 1400000 })
  server.on('upgrade', (req, socket, head) => {
    if (req.url !== '/api/voice' || !authorized(req.headers.authorization, req.headers.origin)) {
      socket.destroy()
      return
    }
    sockets.handleUpgrade(req, socket, head, (ws) => sockets.emit('connection', ws, req))
  })
  sockets.on('connection', (socket) => {
    let current: AbortController | undefined
    const push = (value: unknown) => {
      if (socket.readyState === WebSocket.OPEN) socket.send(JSON.stringify(value))
    }
    socket.on('error', () => current?.abort())
    socket.on('close', () => current?.abort())
    socket.on('message', async (raw) => {
      let id = ''
      const turn = new AbortController()
      try {
        const a = JSON.parse(raw.toString()) as Action
        id = a.id
        if (a.kind === 'interrupt') {
          current?.abort()
          push({ type: 'sync', id, ...publicView(read()) })
          return
        }
        if (current && !current.signal.aborted) throw Error('上一句还没结束。')
        current = turn
        const output = await handle(a, turn.signal)
        turn.signal.throwIfAborted()
        push({ type: 'reply', id, ...output })
        if (output.voice && output.reply) {
          let source = 'subtitles'
          try {
            source = await cloud.speak(
              output.voice,
              output.reply,
              (packet) => {
                if (!turn.signal.aborted) push({ type: 'audio', id, ...packet })
              },
              turn.signal,
            )
          } catch {
            turn.signal.throwIfAborted()
          }
          push({ type: 'end', id, source, usage: cloud.usage() })
        } else push({ type: 'end', id })
      } catch (err) {
        if (!turn.signal.aborted)
          push({
            type: 'error',
            id,
            error: err instanceof Error ? err.message : '请重试。',
            ...publicView(read()),
          })
      } finally {
        if (current === turn) current = undefined
      }
    })
  })
  return {
    server,
    handle,
    read,
    cloud,
    importOld,
    close: async () => {
      for (const s of sockets.clients) s.terminate()
      sockets.close()
      if (server.listening) await new Promise<void>((done) => server.close(() => done()))
      cloud.close()
      db.close()
    },
  }
}
export function settings() {
  const dir = process.env.GAME_DATA_DIR || join(process.env.LOCALAPPDATA || '.local', 'RusLife')
  const credentials = join(dir, 'credentials.xml'),
    config = join(dir, 'settings.json')
  const options = existsSync(config) ? JSON.parse(readFileSync(config, 'utf8')) : {}
  const env: NodeJS.ProcessEnv = { ...process.env }
  for (const [k, v] of Object.entries(options))
    if (/^(CITY_|ELEVEN_VOICE_|OPENAI_MODEL$)/.test(k)) env[k] = String(v)
  if (env.CITY_PROVIDER === 'cloud' && existsSync(credentials)) {
    const script = fileURLToPath(new URL('./credentials.ps1', import.meta.url))
    try {
      const plain = execFileSync(
        'powershell.exe',
        ['-NoProfile', '-NonInteractive', '-File', script, '-Load', '-Folder', dir],
        { windowsHide: true, encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'] },
      )
      Object.assign(env, JSON.parse(plain))
    } catch {
      console.warn('Windows credential access failed. Local mode.')
    }
  }
  if (env.CITY_PROVIDER !== 'cloud' || Number(env.CITY_DAILY_USD) === 0) {
    env.CITY_PROVIDER = 'local'
    delete env.OPENAI_API_KEY
    delete env.ELEVENLABS_API_KEY
  }
  if (!process.env.RUS_AUDIT_DIR && !process.env.GAME_DATA_DIR && !env.CITY_MODELS_DIR)
    env.CITY_MODELS_DIR = installedModels()
  return { dir, env }
}
if (process.argv[1] && pathToFileURL(resolve(process.argv[1])).href === import.meta.url) {
  const { dir, env } = settings()
  const [port, token, parent] = process.argv.slice(2)
  if (!token || token.length < 24 || !Number.isInteger(Number(port)))
    throw Error('Launch from RusLife.')
  const app = desktop(dir, token, env)
  process.once('exit', () => app.cloud.close())
  app.server.listen(Number(port), '127.0.0.1')
  if (parent)
    setInterval(() => {
      try {
        process.kill(Number(parent), 0)
      } catch {
        void app.close().then(() => process.exit(0))
      }
    }, 3000).unref()
}
