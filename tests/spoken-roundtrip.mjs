// Exercise the shipped server over its real WebSocket with synthetic input.
// Uses no cloud services, personal saves, microphone or audio output device.
import assert from 'node:assert/strict'
import { once } from 'node:events'
import { mkdtemp, rm } from 'node:fs/promises'
import { tmpdir } from 'node:os'
import { join, resolve } from 'node:path'
import { pathToFileURL } from 'node:url'
import { WebSocket } from 'ws'

const root = resolve(process.argv[2] ?? 'Build/Playtest/Windows/RusLife/Service')
const { desktop } = await import(pathToFileURL(join(root, 'server/desktop.ts')))
const dir = await mkdtemp(join(tmpdir(), 'ruslife-roundtrip-'))
const token = crypto.randomUUID()
const game = desktop(dir, token, { CITY_MODELS_DIR: join(root, 'models'), CITY_DAILY_USD: '0' })
const signal = AbortSignal.timeout(180000)
let socket

async function utterance(text) {
  const parts = []
  await game.cloud.speak('timur', text, p => parts.push(Buffer.from(p.pcm, 'base64')), signal)
  const samples = Buffer.concat(parts)
  assert.ok(samples.length > 4800)
  const pcm = Buffer.alloc(Math.floor(samples.length / 6) * 4)
  for (let i = 0; i < pcm.length / 2; i++)
    pcm.writeInt16LE(samples.readInt16LE(2 * Math.floor(i * 1.5)), i * 2)
  return pcm.toString('base64')
}

async function exchange(kind, pcm) {
  const id = crypto.randomUUID()
  const message = JSON.stringify({
    kind, id, pcm, actor: 'lena', point: [18,-19.9,0], revision: game.read().revision,
  })
  const started = performance.now()
  const result = {}
  let received = 0
  await new Promise((ok, fail) => {
    const timer = setTimeout(() => finish(Error('No reply within 60 s')), 60000)
    function finish(error) {
      clearTimeout(timer)
      socket.off('message', packet)
      if (error) fail(error)
      else ok()
    }
    function packet(bytes) {
      const reply = JSON.parse(bytes.toString())
      const ms = Math.round(performance.now() - started)
      if (reply.id !== id) return
      if (reply.type === 'error') return finish(Error(reply.error))
      if (reply.type === 'reply') {
        result.heard = reply.heard
        result.reply = reply.reply
        result.textMs = ms
      }
      if (reply.type === 'audio') {
        result.firstAudioMs ??= ms
        received += Buffer.byteLength(reply.pcm, 'base64')
      }
      if (reply.type === 'end') {
        result.source = reply.source
        finish()
      }
    }
    socket.on('message', packet)
    socket.send(message)
  })
  console.log(JSON.stringify(result))
  assert.ok(received > 2400)
  if (pcm) assert.match(result.heard, /[а-яё]/i)
  assert.match(result.reply, /[а-яё]/i)
  assert.equal(game.read().money, 1850)
  assert.equal(game.read().key, false)
  return result.firstAudioMs
}

try {
  assert.ok(game.cloud.local.canChat)
  game.server.listen(0,'127.0.0.1')
  await once(game.server, 'listening', { signal })
  socket = new WebSocket('ws://127.0.0.1:' + game.server.address().port + '/api/voice',
    { headers: { Authorization: 'Bearer ' + token } })
  await once(socket, 'open', { signal })
  const lines = ['Как вас зовут?', 'Сколько стоит хлеб?', 'Можно оплатить картой?',
    'А что вы любите готовить дома?', 'Как вы обычно проводите выходные?']
  const samples = []
  for (const text of lines) samples.push(await utterance(text))
  await exchange('start')
  const times = []
  for (const pcm of samples) times.push(await exchange('talk', pcm))
  assert.equal(game.cloud.usage().estimatedUSD, 0)
  console.log(JSON.stringify({ samples: times.length, medianMs: times.sort((a,b) => a-b)[2] }))
} finally {
  socket?.terminate()
  await game.close()
  await rm(dir, { recursive: true, force: true })
}
