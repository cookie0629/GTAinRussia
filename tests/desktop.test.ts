import test from 'node:test'
import assert from 'node:assert/strict'
import { mkdtemp, rm } from 'node:fs/promises'
import { join } from 'node:path'
import { tmpdir } from 'node:os'
import { WebSocket } from 'ws'
import { careers, initial, type Career } from '../src/world.ts'
import { desktop } from '../server/desktop.ts'
import { positions, places, cityOf, talk, type Resident, type Vec } from '../server/block.ts'
import { respond, type Turn } from '../server/russian.ts'
const token = 'test-123456789012345678901234567890'
const local = { CITY_SYSTEM_VOICE: 'off' }
async function game(t: import('node:test').TestContext, env: NodeJS.ProcessEnv = local) {
  const dir = await mkdtemp(join(tmpdir(), 'ruslife-'))
  let app = desktop(dir, token, env)
  t.after(async () => {
    await app.close()
    await rm(dir, { recursive: true, force: true })
  })
  const restart = async () => {
    await app.close()
    app = desktop(dir, token, env)
  }
  const submit = (kind: string, point: Vec, more: Partial<Parameters<typeof app.handle>[0]> = {}) =>
    app.handle(
      { kind, id: crypto.randomUUID(), point, revision: app.read().revision, ...more },
      new AbortController().signal,
    )
  const say = (actor: Resident, text: string) =>
    submit('talk', positions(app.read())[actor], { actor, text })
  const interact = (target: string, point: Vec) => submit('interact', point, { target })
  const settleIn = async () => {
    await say('lena', 'Можно забрать ключи?')
    await interact('door', places.door)
    await interact('drop', places.luggage)
    await submit('rest', places.bed)
  }
  return {
    get app() {
      return app
    },
    submit,
    restart,
    say,
    interact,
    settleIn,
  }
}
test('two days, one physical delivery, purchase, private memories and a concert survive process restarts', async (t) => {
  const g = await game(t)
  await assert.rejects(g.interact('door', places.door))
  await assert.rejects(g.submit('talk', places.metro, { actor: 'lena', text: 'Можно ключи?' }))
  await g.say('lena', 'Можно забрать ключи?')
  await g.say('lena', 'Сколько стоит хлеб?')
  assert.equal(g.app.read().money, 1850)
  await g.say('lena', 'Дайте хлеб, пожалуйста.')
  assert.equal(g.app.read().money, 1781)
  await g.say('lena', 'Вам помочь с коробками?')
  await g.say('lena', 'Завтра или сегодня?')
  assert.equal(g.app.read().cargo, 'offered')
  await g.say('lena', 'Сегодня не могу. Помогу завтра.')
  await g.say('sonya', 'Я люблю фотографировать людей на улице.')
  assert.equal(g.app.read().city!.bonds.lena?.facts.length, 0)
  await g.interact('door', places.door)
  await g.interact('drop', places.luggage)
  await g.submit('rest', places.bed)
  await g.restart()
  assert.equal(g.app.read().day, 2)
  assert.equal(g.app.read().city!.photo, 'invited')
  assert.match(
    (await g.submit('start', positions(g.app.read()).lena, { actor: 'lena' })).reply,
    /обещали/,
  )
  await g.say('lena', 'Я сам отнесу коробки в магазин.')
  await assert.rejects(g.interact('unload', places.counter))
  await g.interact('pickup', places.boxes)
  const before = g.app.read().money
  const a = {
    kind: 'interact',
    target: 'unload',
    point: places.counter,
    id: 'one-load',
    revision: g.app.read().revision,
  }
  await g.app.handle(a, new AbortController().signal)
  await g.restart()
  await g.app.handle(a, new AbortController().signal)
  assert.equal(g.app.read().money, before + 240)
  await assert.rejects(g.interact('unload', places.counter))
  await g.say('sonya', 'Да, я могу снять концерт.')
  await g.interact('shoot', places.stage)
  assert.deepEqual(positions(g.app.read()).sonya, [25, 24, 0])
  await g.say('sonya', 'Вот фотографии с концерта.')
  assert.equal(g.app.read().money, before + 640)
  await g.say('sonya', 'Вот фотографии с концерта.')
  assert.equal(g.app.read().money, before + 640)
})
test('concurrent purchases settle only once and survive a restart', async (t) => {
  const g = await game(t)
  assert.equal(g.app.read().version, 2)
  const results = await Promise.allSettled([
    g.say('lena', 'Дайте хлеб.'),
    g.say('lena', 'Дайте хлеб.'),
  ])
  assert.equal(results.filter((r) => r.status === 'fulfilled').length, 1)
  await g.restart()
  assert.equal(g.app.read().money, 1781)
  assert.deepEqual(g.app.read().city!.inventory, { bread: 1 })
})
test('scene assistance and a rescheduled shift persist, with the wage paid just once', async (t) => {
  const g = await game(t)
  await g.submit('level', places.counter, { target: 'B1' })
  await g.submit('level', places.stage, { target: 'C1' })
  await g.settleIn()
  await g.say('sonya', 'Давайте встретимся вечером во дворе.')
  await g.say('lena', 'Я обещал прийти во двор. Можно выйти утром?')
  await g.restart()
  assert.deepEqual(g.app.read().city!.sceneLevels, { store: 'B1', cafe: 'C1' })
  assert.equal(g.app.read().shift, 'reschedule')
  assert.equal(g.app.read().money, 1850 - 90)
  await g.submit('rest', places.bed)
  assert.equal(g.app.read().shift, 'fulfilled')
  assert.equal(g.app.read().money, 1850 - 180 + 260)
  await g.submit('rest', places.bed)
  assert.equal(g.app.read().money, 1850 - 270 + 260)
})
for (const career of Object.keys(careers) as Career[]) {
  test(`${career} orders and equipment work through the dialogue cards on consecutive days`, async (t) => {
    const g = await game(t)
    const { person, collectible } = careers[career]
    const choose = async (id: string) => {
      const card = talk(g.app.read(), person).lines.find((l) => l.id === id)
      assert.ok(card, `Missing ${id} for ${person}`)
      await g.say(person, card.ru)
    }
    await g.settleIn()
    for (const pay of [320, 640]) {
      const before = g.app.read().money
      await choose('work')
      await choose('confirm')
      assert.equal(g.app.read().job?.stage, 1)
      await choose('finish')
      assert.equal(g.app.read().job, null)
      assert.equal(g.app.read().money, before + pay)
      assert.ok(!talk(g.app.read(), person).lines.some((l) => l.id === 'work'))
      if (pay === 320) {
        await choose('upgrade')
        assert.equal(g.app.read().money, before + pay - 650)
        await g.submit('rest', places.bed)
        await g.restart()
      }
    }
    assert.equal(g.app.read().xp[career], 2)
    assert.equal(g.app.read().collections.filter((v) => v === collectible).length, 1)
  })
}
test('desktop HTTP actions require a token and handle duplicate and stale requests', async (t) => {
  const g = await game(t)
  const srv = g.app.server
  await new Promise<void>((ready) => srv.listen(0, '127.0.0.1', ready))
  const url = 'http://127.0.0.1:' + (srv.address() as { port: number }).port + '/api/'
  const headers = { Authorization: 'Bearer ' + token }
  const buy = (id: string) => fetch(url + 'action', {
    method: 'POST',
    headers,
    body: JSON.stringify({
      kind: 'talk', actor: 'lena', point: places.counter, text: 'Дайте хлеб.', id, revision: 0,
    }),
  })
  assert.equal((await fetch(url + 'state')).status, 403)
  assert.equal((await buy('buy-1')).status, 200)
  assert.equal((await buy('buy-1')).status, 200)
  assert.equal((await buy('buy-2')).status, 400)
  const response = await fetch(url + 'state', { headers })
  assert.equal(response.status, 200)
  const { state } = await response.json() as { state: ReturnType<typeof initial> }
  assert.equal(state.revision, 1)
  assert.equal(state.money, 1781)
})
test('Russian conversation fixtures cover everyday topics, all actors and cautious settlement', async (t) => {
  const g = await game(t)
  const groups: [Resident, string[], RegExp][] = [
    [
      'nina',
      [
        'Где восьмой дом?',
        'Как пройти к магазину?',
        'Как найти Лену?',
        'Ищу вход во двор.',
        'Подскажите, где арка?',
      ],
      /арк/,
    ],
    [
      'petr',
      [
        'Где метро?',
        'Как пройти к трамваю?',
        'А где остановка?',
        'Это станция метро?',
        'Вы ждёте трамвай?',
      ],
      /метро|Метро/,
    ],
    [
      'maxim',
      [
        'Который час?',
        'Сколько времени?',
        'Какое сейчас время?',
        'Который час, скажите?',
        'Простите, сколько времени?',
      ],
      /Сейчас/,
    ],
    [
      'olga',
      ['Как погода?', 'Дождь давно кончился?', 'Какой холод!', 'Сентябрь уже?', 'Любишь осень?'],
      /Дождь/,
    ],
    [
      'vera',
      ['Сколько стоит чай?', 'Почём кофе?', 'Какая цена на кофе?', 'Есть ли чай?', 'Чай?'],
      /Цена/,
    ],
    [
      'lena',
      ['Сколько стоит вода?', 'Почём молоко?', 'Мыло?', 'Есть ли хлеб?', 'Цена на батон?'],
      /Цена/,
    ],
    [
      'sonya',
      [
        'Я люблю фотографировать.',
        'Моё хобби — фото.',
        'Я фотограф.',
        'Увлекаюсь фотографией.',
        'Мне нравится снимать концерты.',
      ],
      /концерт/,
    ],
    [
      'timur',
      ['Расскажи шутку.', 'Пошути!', 'Это смешно.', 'Анекдот знаешь?', 'Хочу шутку.'],
      /навигатор/,
    ],
    [
      'lena',
      [
        'Может быть, завтра.',
        'Не уверен.',
        'Пока не знаю.',
        'Сегодня или завтра?',
        'В семь или в восемь?',
      ],
      /уточним/,
    ],
    [
      'lena',
      [
        'Не хочу хлеб.',
        'Я не буду брать молоко.',
        'Не надо мыла.',
        'Передумал.',
        'Я не могу помочь.',
      ],
      /настаиваю/,
    ],
    [
      'timur',
      ['Простите.', 'Извините!', 'Простите, пожалуйста.', 'Прошу прощения.', 'Извини за задержку.'],
      /страшного/,
    ],
    [
      'sonya',
      [
        'У вас есть для меня работа?',
        'Можно подработать?',
        'Есть заказ?',
        'Есть свободная смена?',
        'Дайте поручение.',
      ],
      /площадк/,
    ],
  ]
  let count = 0
  for (const [p, inputs, pattern] of groups)
    for (const input of inputs) {
      const s = initial()
      s.key = true
      s.day = 2
      cityOf(s).position = positions(s)[p]
      const res = await respond(s, p, input, g.app.cloud, [], new AbortController().signal)
      assert.match(res.reply, pattern, input)
      assert.equal(s.money, 1850)
      count++
    }
  assert.equal(count, 60)
})
test('ws handshake is local and authorized, speech carries context, timing, and stays interruptible', async (t) => {
  const g = await game(t, {
    ...local,
    OPENAI_API_KEY: 'fake',
    ELEVENLABS_API_KEY: 'fake',
    ELEVEN_VOICE_LENA: 'test',
  })
  const original = globalThis.fetch
  t.after(() => {
    globalThis.fetch = original
  })
  let history: Turn[] = []
  globalThis.fetch = async (input, init) => {
    const url = String(input)
    if (url.includes('transcriptions')) {
      const form = init!.body as FormData
      assert.equal(form.get('language'), 'ru')
      assert.equal(form.get('model'), 'gpt-4o-transcribe')
      assert.equal((form.get('file') as Blob).size, 8044)
      return Response.json({ text: 'Расскажите про район.' })
    }
    if (url.includes('elevenlabs.io')) {
      const msg = {
        audio_base64: 'AAAAAA==',
        alignment: { characters: ['о'], character_start_times_seconds: [0] },
      }
      return new Response(JSON.stringify(msg) + '\n' + JSON.stringify(msg))
    }
    const data = JSON.parse(String(init!.body))
    assert.equal(data.response_format.type, 'json_schema')
    history = JSON.parse(data.messages[1].content).recent
    return Response.json({
      choices: [
        {
          message: {
            content: JSON.stringify({
              intent: null,
              reply: 'У нас тихий двор.',
              zh: '院子很安静。',
              gesture: 'smile',
              fact: '',
            }),
          },
        },
      ],
    })
  }
  const srv = g.app.server
  await new Promise<void>((ready) => srv.listen(0, '127.0.0.1', ready))
  const endpoint = '127.0.0.1:' + (srv.address() as { port: number }).port
  assert.equal((await original('http://' + endpoint + '/api/state')).status, 403)
  const socket = new WebSocket('ws://' + endpoint + '/api/voice', {
    headers: { Authorization: 'Bearer ' + token },
  })
  await new Promise<void>((ok, fail) => {
    socket.once('open', ok)
    socket.once('error', fail)
  })
  const packets: any[] = []
  const receive = (kind: string, more: object = {}) =>
    new Promise<void>((ok, fail) => {
      const timeout = setTimeout(() => fail(Error('voice timed out')), 4000)
      function listen(b: Buffer) {
        const m = JSON.parse(b.toString())
        packets.push(m)
        if (['error', 'end', 'sync'].includes(m.type)) {
          clearTimeout(timeout)
          socket.off('message', listen)
          if (m.error) fail(Error(m.error))
          else ok()
        }
      }
      socket.on('message', listen)
      socket.send(
        JSON.stringify({
          id: crypto.randomUUID(),
          kind,
          actor: 'lena',
          point: places.counter,
          revision: g.app.read().revision,
          ...more,
        }),
      )
    })
  await receive('talk', { pcm: Buffer.alloc(8000).toString('base64') })
  assert.deepEqual(
    packets.map((m) => m.type),
    ['reply', 'audio', 'audio', 'end'],
  )
  assert.equal(packets[0].heard, 'Расскажите про район.')
  assert.equal(packets[1].mouth[0].round, 0.65)
  await receive('talk', { text: 'А по ночам?' })
  assert.equal(history[0].me, 'Расскажите про район.')
  assert.equal(packets.at(-1).source, 'cache')
  await receive('interrupt')
  assert.equal(packets.at(-1).type, 'sync')
  socket.close()
})
test('a casual question cannot turn a model suggestion into a key or a purchase', async (t) => {
  const g = await game(t)
  for (const intent of ['key', 'buy-milk', 'carry']) {
    g.app.cloud.chat = async () => ({
      intent,
      reply: 'Хорошо.',
      zh: '好。',
      gesture: 'neutral',
      fact: '',
    })
    await g.say('lena', 'Лена, если бы у вас было свободное воскресенье, куда бы вы пошли?')
  }
  const after = g.app.read()
  assert.equal(after.key, false)
  assert.equal(after.money, 1850)
  assert.equal(after.city!.collecting, false)
  assert.deepEqual(after.city!.inventory, {})
})

test('local names, quoted prices and remembered facts do not depend on inference', async (t) => {
  const g = await game(t, { ...local, CITY_MODELS_DIR: 'no-weights-required' })
  const prompts: string[] = []
  g.app.cloud.chat = async (_context, _recent, text) => {
    prompts.push(text)
    return null
  }
  assert.match((await g.say('timur', 'Как вас зовут?')).reply, /Тимур/)
  await g.say('sonya', 'Я люблю фотографировать.')
  assert.match((await g.say('sonya', 'Чем я увлекаюсь?')).reply, /фотографировать/)
  assert.match((await g.say('lena', 'Хлеб за 70 рублей?')).reply, /69/)
  assert.equal(g.app.read().money, 1850)
  await g.say('lena', 'А что вы любите готовить дома?')
  assert.deepEqual(prompts, ['А что вы любите готовить дома?'])
})

test('budget floor and cancellation leave the wallet and the save consistent', async (t) => {
  const g = await game(t, { ...local, OPENAI_API_KEY: 'no-request', CITY_DAILY_USD: '0' })
  const ctrl = new AbortController()
  ctrl.abort()
  await assert.rejects(
    g.app.handle(
      {
        id: 'abort-test',
        point: places.counter,
        kind: 'talk',
        actor: 'lena',
        text: 'Дайте хлеб.',
        revision: 0,
      },
      ctrl.signal,
    ),
  )
  assert.equal(g.app.read().revision, 0)
  await g.say('lena', 'Можно мне ключи?')
  assert.equal(g.app.read().key, true)
  assert.equal(g.app.cloud.usage().estimatedUSD, 0)
  await assert.rejects(g.app.cloud.transcribe(Buffer.alloc(8000), new AbortController().signal))
})
