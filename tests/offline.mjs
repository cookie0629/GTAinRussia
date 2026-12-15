// Exercise only local inference on supplied game audio. No real save, cloud credentials or microphone.
import { strict as assert } from 'node:assert'
import { readFile, mkdtemp, rm } from 'node:fs/promises'
import { tmpdir } from 'node:os'
import { join, resolve } from 'node:path'
import { pathToFileURL } from 'node:url'

const bundle = resolve(process.argv[2] ?? 'Build/Playtest/Windows/RusLife/Service')
const { desktop } = await import(pathToFileURL(join(bundle, 'server/desktop.ts')))
const folder = await mkdtemp(join(tmpdir(), 'ruslife-bench-'))
const game = desktop(folder, crypto.randomUUID(), {
  CITY_MODELS_DIR: join(bundle, 'models'),
  CITY_DAILY_USD: '0',
})
const signal = AbortSignal.timeout(90000)
try {
  assert.ok(game.cloud.local.canChat)
  const time = performance.now()
  const recognized = await game.cloud.local.recognize(
    await readFile(join(bundle, 'public/audio/landlord.wav')),
    signal,
  )
  console.log('ASR', Math.round(performance.now() - time), recognized)
  assert.match(recognized, /ключи.+магазине.+двора/i)
  await game.handle({
    kind: 'start', actor: 'sonya', id: crypto.randomUUID(), point: [22,19.8,0],
    revision: game.read().revision,
  }, signal)
  // Feed a real synthesized Russian sentence back through the same 16 kHz path
  // as a released V key. No microphone or Windows user save is touched.
  const speech = []
  const sample = 'Я люблю фотографировать.'
  const speak = async who => {
    const audio = []
    const source = await game.cloud.speak(who, sample, packet => {
      audio.push(Buffer.from(packet.pcm, 'base64'))
      assert.ok(packet.mouth.some(frame => frame.open > 0))
    }, signal)
    assert.equal(source, 'system')
    speech.push(Buffer.concat(audio))
  }
  await speak('sonya')
  await speak('timur')
  assert.notDeepEqual(speech[0], speech[1])
  const pcm = Buffer.alloc(Math.floor(speech[0].length / 6) * 4)
  for (let i = 0; i < pcm.length / 2; i++)
    pcm.writeInt16LE(speech[0].readInt16LE(2 * Math.floor(i * 1.5)), i * 2)
  const spoken = await game.handle({
    kind: 'talk', actor: 'sonya', id: crypto.randomUUID(), point: [22,19.8,0],
    pcm: pcm.toString('base64'), revision: game.read().revision,
  }, signal)
  console.log('spoken', spoken.heard, spoken.reply)
  assert.match(spoken.heard, /фото/i)
  assert.match(spoken.reply, /фотограф/i)
  assert.ok(spoken.state.city.bonds.sonya.facts.some(f => /фото/i.test(f)))
  for (const text of [
    'Лена, если бы у вас было свободное воскресенье, куда бы вы пошли?',
    'А что вы любите готовить дома?',
  ]) {
    const now = performance.now()
    const { reply, zh, state } = await game.handle(
      {
        kind: 'talk',
        id: crypto.randomUUID(),
        point: [18, -20, 0],
        actor: 'lena',
        text,
        revision: game.read().revision,
      },
      signal,
    )
    const delay = Math.round(performance.now() - now)
    assert.equal(state.money, 1850)
    assert.equal(state.key, false)
    assert.match(reply, /[а-яё]/i)
    assert.doesNotMatch(reply, /Можно чуть подробнее/)
    assert.match(zh, /[\u3400-\u9fff]/)
    let first = 0,
      bytes = 0
    const source = await game.cloud.speak(
      'lena',
      reply,
      (p) => {
        if (!first) first = Math.round(performance.now() - now)
        bytes += Buffer.byteLength(p.pcm, 'base64')
      },
      signal,
    )
    console.log({ text, reply, zh, delay, first, source, bytes })
    assert.ok(bytes > 2400)
  }
  assert.equal(game.cloud.usage().estimatedUSD, 0)
} finally {
  await game.close()
  await rm(folder, { recursive: true, force: true })
}
