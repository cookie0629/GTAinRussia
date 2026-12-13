import test from 'node:test'
import assert from 'node:assert/strict'
import { initial } from '../src/world.ts'
import { cityOf, positions, type Resident } from '../server/block.ts'
import { neighbourhood } from '../server/neighbourhood.ts'
import { respond, type Turn } from '../server/russian.ts'
import type { Cloud } from '../server/voice.ts'

const offline = { chat: async () => null } as unknown as Cloud
const questions: Record<Resident, string[]> = {
  lena: [
    'Можно пакетик?', 'Картой можно?', 'А разменяете пятьсот?', 'Где чек?',
    'До скольких вы сегодня?', 'Чей хлеб?', 'Какой срок годности?', 'Молоко без лактозы есть?',
    'Можно вернуть товар?', 'Как ваша сестра?', 'Вы устали?', 'Как давно вы здесь?',
  ],
  timur: [
    'Давно занимаешься доставкой?', 'Сколько заказов берёшь в день?', 'Насос есть?',
    'Боюсь, что опоздаю.', 'Зачем тебе фургон?', 'Чаевые оставляют?', 'Где расписаться?', 'Может, срезать?',
  ],
  sonya: [
    'Ты на радио работаешь?', 'Что слушаешь?', 'Во сколько концерт?', 'Нужен билет?', 'Можно со вспышкой?',
    'Что снимать?', 'Можно выложить снимки?', 'Почему нужен гонорар?', 'А что за наушники?',
  ],
  nina: ['Какой код домофона?', 'Где почтовый ящик?', 'Куда вынести мусор?', 'Здесь шумно?', 'Давно здесь живёте?'],
  petr: ['Сколько стоит проезд?', 'Какой трамвай мне нужен?', 'Далеко до парка?'],
  vera: ['Можно меню?', 'Где сесть?', 'Есть розетка?', 'Напитки с собой можно?', 'У меня аллергия на орехи.'],
  olga: ['Где учишься?', 'Как пройти в библиотеку?'],
  maxim: ['А где парковка?', 'Кажется, я потерял ключи.'],
}
test('46 different street topics have a Russian reply and a Chinese explanation without settlement', async () => {
  const replies = new Set<string>()
  for (const id of Object.keys(questions) as Resident[]) {
    const state = initial()
    cityOf(state).position = positions(state)[id]
    const recent: Turn[] = []
    for (const [i, text] of questions[id].entries()) {
      const r = await respond(state, id, text, offline, recent, new AbortController().signal)
      assert.equal(r.reply, neighbourhood[id][i][1], text)
      assert.match(r.zh, /[\u3400-\u9fff]/)
      assert.equal(r.intent, null, text)
      replies.add(r.reply)
    }
    assert.equal(state.key, false)
    assert.equal(state.money, 1850)
    assert.deepEqual(cityOf(state).inventory, {})
  }
  assert.equal(replies.size, 46)
})
test('a quoted amount requires a follow-up, and a stale yes cannot buy an item again', async () => {
  const state = initial()
  cityOf(state).position = positions(state).lena
  const say = (text: string) => respond(state, 'lena', text, offline, [], new AbortController().signal)
  await say('Кто принёс ключи?')
  assert.equal(state.key, false)
  await say('Дайте хлеб за 90 рублей.')
  assert.equal(state.money, 1850)
  await say('Да, беру.')
  assert.equal(state.money, 1781)
  await say('Да.')
  assert.equal(state.money, 1781)
  await say('Сколько стоит мыло?')
  state.day++
  await say('Да.')
  assert.equal(state.money, 1781)
  await say('Можно пакет молока?')
  assert.equal(state.money, 1686)
})
