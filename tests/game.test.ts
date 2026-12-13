import test from 'node:test'
import assert from 'node:assert/strict'
import {
  initial,
  careers,
  chapter,
  transitMinutes,
  wherePerson,
  localPeople,
  type Career,
  type Person,
  type State,
} from '../src/world.ts'
import { act } from '../server/game.ts'
import { conversation } from '../src/dialogue.ts'
import { shopQuote } from '../src/business.ts'

// Tests exercise the offline authoring path unless a provider is explicitly stubbed below.
delete process.env.OPENAI_API_KEY
const say = (s: State, person: Person, choice: string) => act(s, { type: 'say', person, choice })
const go = (s: State, target: string) => act(s, { type: 'travel', target })
async function meet(s: State, p: Person) {
  if (!localPeople(s).includes(p)) await go(s, wherePerson(s, p, s.minute + transitMinutes(s)))
}
async function sleep(s: State) {
  await go(s, 'yard')
  await act(s, { type: 'rest' })
}
async function firstNight(s: State) {
  await say(s, 'lena', 'key')
  await sleep(s)
}

test('the opening branches persist overnight and cannot pay twice', async () => {
  for (const choice of ['carry', 'redirect', 'promise']) {
    let s = initial()
    await assert.rejects(act(s, { type: 'rest' }))
    await say(s, 'lena', 'key')
    await say(s, 'lena', 'offer')
    if (choice === 'redirect') {
      await say(s, 'lena', 'refer')
      await say(s, 'timur', 'redirect')
    } else await say(s, 'lena', choice)
    await sleep(s)
    s = JSON.parse(JSON.stringify(s))
    if (choice === 'promise') {
      assert.match(conversation(s, 'lena').greeting, /обещали/)
      await say(s, 'lena', 'carry')
    }
    assert.equal(s.money, 2000)
    assert.equal(s.cargo, 'done')
    assert.ok(s.memories.lena?.length)
    await assert.rejects(say(s, 'lena', 'carry'))
    assert.equal(s.money, 2000)
  }
})
test('shift negotiation preserves an earlier promise and pays the agreed shift once', async () => {
  const s = initial()
  await firstNight(s)
  await go(s, 'campus')
  await say(s, 'sonya', 'friend')
  await meet(s, 'lena')
  await say(s, 'lena', 'reschedule')
  const cash = s.money
  await sleep(s)
  assert.equal(s.money, cash + 260 - 90)
  assert.equal(s.shift, 'fulfilled')
  await sleep(s)
  assert.equal(s.money, cash + 260 - 180)
})
for (const c of Object.keys(careers) as Career[])
  test(c + ' progresses from first order to a renewable riverside business', async () => {
    let s = initial()
    await firstNight(s)
    const job = careers[c]
    for (let i = 0; i < 2; i++) {
      await meet(s, job.person)
      await say(s, job.person, 'work')
      await go(s, job.district)
      await assert.rejects(say(s, job.person, 'finish'))
      await say(s, job.person, 'confirm')
      const cash = s.money
      await say(s, job.person, 'finish')
      assert.equal(s.money - cash, i === 0 ? 320 : 640)
      assert.equal(s.xp[c], i + 1)
      await assert.rejects(say(s, job.person, 'finish'))
      await assert.rejects(say(s, job.person, 'work'))
      if (!i) {
        await meet(s, job.person)
        await say(s, job.person, 'upgrade')
        await sleep(s)
      }
    }
    assert.equal(chapter(s), 2)
    assert.ok(s.collections.includes(job.collectible))
    await go(s, 'center')
    await say(s, 'irina', 'lease-' + c)
    assert.equal(s.lease, c)
    assert.equal(chapter(s), 3)
    await go(s, 'river')
    await assert.rejects(say(s, 'irina', 'split'))
    await sleep(s)
    await go(s, 'river')
    for (const ending of ['keep', 'split', 'move', 'decline']) {
      const branch = structuredClone(s)
      await say(branch, 'irina', ending)
      assert.ok(branch.ending)
      assert.ok(
        branch.guests.includes({ retail: '列娜', delivery: '季穆尔', culture: '索尼娅' }[c]),
      )
      await assert.rejects(say(branch, 'irina', ending))
    }
    await say(s, 'irina', 'split')
    await act(s, { type: 'shop', target: 'stock' })
    await act(s, { type: 'shop', target: 'team' })
    await act(s, { type: 'shop', target: 'premium' })
    const quote = shopQuote(s)!,
      cash = s.money
    await say(s, 'irina', 'operate')
    assert.equal(s.money, cash + quote.net)
    assert.equal(s.business!.stock, 8 - quote.units)
    await assert.rejects(say(s, 'irina', 'operate'))
    s = structuredClone(s)
    await sleep(s)
    await go(s, 'river')
    await say(s, 'irina', 'operate')
  })
test('authored Russian reaches the same outcome through typed input, hints or an editable transcript', async () => {
  for (const a of [
    { choice: 'key' },
    { text: 'Можно мне ключ от квартиры?' },
    { text: 'Здравствуйте! Можно забрать ключи?' },
  ]) {
    const s = initial()
    await act(s, { type: 'say', person: 'lena', ...a })
    assert.equal(s.key, true)
  }
  const s = initial()
  await act(s, { type: 'say', person: 'lena', text: 'Я не хочу брать ключи.' })
  assert.equal(s.key, false)
  await act(s, { type: 'say', person: 'lena', text: 'В семь или в восемь?' })
  assert.equal(s.key, false)
})
test('assistance is per district and an optional natural question is recorded once', async () => {
  const s = initial()
  await act(s, { type: 'level', target: 'B1' })
  await firstNight(s)
  await go(s, 'campus')
  await act(s, { type: 'level', target: 'B2–C1' })
  assert.equal(s.hints.yard, 'B1')
  assert.equal(s.hints.campus, 'B2–C1')
  await act(s, { type: 'playtest', target: 'start' })
  await act(s, { type: 'say', person: 'sonya', text: 'Почему вам это важно?' })
  assert.equal(s.playtest?.firstQuestion?.npc, 'sonya')
  await act(s, { type: 'say', person: 'sonya', text: 'А где вы родились?' })
  assert.equal(s.playtest?.firstQuestion?.text, 'Почему вам это важно?')
  await act(s, { type: 'playtest', target: 'stop' })
  assert.equal(s.playtest, undefined)
})
test('an overlooked shipment returns and a trusted friend can enter the shop back room', async () => {
  const s = initial()
  await firstNight(s)
  assert.ok(!conversation(s, 'lena').lines.some((line) => line.id === 'offer'))
  await assert.rejects(act(s, { type: 'visit' }))
  await sleep(s)
  await say(s, 'lena', 'offer')
  await say(s, 'lena', 'carry')
  await act(s, { type: 'visit' })
  await act(s, { type: 'visit' })
  assert.equal(s.collections.filter((item) => item === '列娜妹妹的茶叶罐').length, 1)
})

test('a remembered delivery dispute blocks the recommendation until the player apologizes', async () => {
  const s = initial()
  await firstNight(s)
  for (let day = 0; day < 2; day++) {
    await meet(s, 'timur')
    await say(s, 'timur', 'work')
    await go(s, 'depot')
    await say(s, 'timur', 'confirm')
    if (!day) await say(s, 'timur', 'blame')
    await say(s, 'timur', 'finish')
    if (!day) await sleep(s)
  }
  await go(s, 'center')
  await assert.rejects(say(s, 'irina', 'lease-delivery'))
  await meet(s, 'timur')
  await say(s, 'timur', 'apologize')
  await go(s, 'center')
  await say(s, 'irina', 'lease-delivery')
  assert.equal(s.lease, 'delivery')
})

test('cross-district actions, locked leases and unavailable NPCs have no economic effect', async () => {
  const s = initial()
  await assert.rejects(say(s, 'irina', 'lease-retail'))
  await go(s, 'center')
  await assert.rejects(say(s, 'irina', 'lease-retail'))
  await assert.rejects(act(s, { type: 'shop', target: 'stock' }))
  await assert.rejects(go(s, 'unknown'))
  assert.equal(s.money, 1850)
  assert.deepEqual(localPeople(s), ['irina'])
})
test('model failure falls back to local authored intent and unknown model intents cannot grant rewards', async () => {
  const original = globalThis.fetch,
    oldKey = process.env.OPENAI_API_KEY
  try {
    process.env.OPENAI_API_KEY = 'test-only'
    globalThis.fetch = async () => {
      throw Error('unavailable')
    }
    const s = initial()
    await act(s, { type: 'say', person: 'lena', text: 'Отдайте ключи, пожалуйста.' })
    assert.equal(s.key, true)
    globalThis.fetch = async () =>
      Response.json({
        choices: [
          { message: { content: JSON.stringify({ intent: 'lease-retail', reply: 'Я не знаю.' }) } },
        ],
      })
    await act(s, { type: 'say', person: 'lena', text: 'Получится ли открыть своё дело?' })
    assert.equal(s.lease, null)
  } finally {
    globalThis.fetch = original
    if (oldKey === undefined) delete process.env.OPENAI_API_KEY
    else process.env.OPENAI_API_KEY = oldKey
  }
})
