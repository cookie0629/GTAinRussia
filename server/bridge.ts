import { randomBytes } from 'node:crypto'
import { createInterface } from 'node:readline'
import { WebSocket } from 'ws'
import { desktop, settings } from './desktop.ts'

// The preview runs the exact HTTP and WebSocket service used by the Unreal client.
const { dir, env } = settings()
const token = randomBytes(24).toString('hex')
const app = desktop(dir, token, env)
const emit = (m: object) => process.stdout.write(JSON.stringify(m) + '\n')
await new Promise<void>((ready) => app.server.listen(0, '127.0.0.1', ready))
const host = '127.0.0.1:' + (app.server.address() as { port: number }).port
const auth = { Authorization: 'Bearer ' + token }
const ws = new WebSocket('ws://' + host + '/api/voice', { headers: auth })
ws.on('message', (bytes) => process.stdout.write(bytes.toString() + '\n'))
ws.on('error', () => emit({ type: 'error', error: '本地语音服务连接失败。' }))
await new Promise<void>((done) => ws.once('open', done))
async function request(path: string, type: string) {
  const res = await fetch('http://' + host + path, {
    method: path === '/api/import' ? 'POST' : 'GET',
    headers: auth,
  })
  emit({ type: res.ok ? type : 'error', ...(await res.json()) })
}
await request('/api/state', 'ready')
const input = createInterface({ input: process.stdin, terminal: false })
for await (const line of input) {
  try {
    const data = JSON.parse(line)
    if (data.kind === 'health') void request('/api/health', 'health')
    else if (data.kind === 'import') await request('/api/import', 'ready')
    else ws.send(line)
  } catch {
    emit({ type: 'error', error: '请求处理失败。' })
  }
}
ws.terminate()
await app.close()
