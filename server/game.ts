import {
  assist,
  careers,
  supplyPrice,
  transitMinutes,
  districts,
  levels,
  localPeople,
  people,
  type Level,
  type Person,
  type State,
} from '../src/world.ts'
import { backrooms, invited } from '../src/rooms.ts'
import { operations } from '../src/business.ts'
import { conversation, note, resolveLine, type Line } from '../src/dialogue.ts'

export class GameError extends Error {
  status = 400
}
export type Action = {
  type: 'rest' | 'travel' | 'level' | 'say' | 'shop' | 'playtest' | 'visit'
  target?: string
  person?: Person
  text?: string
  choice?: string
  assisted?: boolean
  global?: boolean
}
type Interpretation = { intent: string | null; reply?: string }
export async function interpret(
  s: State,
  p: Person,
  utterance: string,
  lines: Line[],
): Promise<Interpretation> {
  if (!/[а-яё]/i.test(utterance)) {
    return { intent: null, reply: 'Давайте попробуем по-русски. Можно короткой фразой.' }
  }
  const norm = (v: string) =>
    v
      .toLowerCase()
      .replace(/ё/g, 'е')
      .replace(/[^а-яa-z0-9 ]/g, '')
      .replace(/\s+/g, ' ')
      .trim()
  const exact = lines.find((l) => norm(l.ru) === norm(utterance))
  if (exact) return { intent: exact.id }
  if (process.env.OPENAI_API_KEY) {
    try {
      const result = await fetch('https://api.openai.com/v1/chat/completions', {
        method: 'POST',
        signal: AbortSignal.timeout(6500),
        headers: {
          'Content-Type': 'application/json',
          Authorization: 'Bearer ' + process.env.OPENAI_API_KEY,
        },
        body: JSON.stringify({
          model: process.env.OPENAI_MODEL || 'gpt-4o-mini',
          response_format: { type: 'json_object' },
          temperature: 0.3,
          messages: [
            {
              role: 'system',
              content:
                'You interpret Russian learner speech in a scripted RPG. Respond JSON {intent: string|null, reply: string}. Identify only clearly expressed available intentions, taking negation and ambiguity into account. If unclear or casual, use null and a brief in-character Russian response without inventing world changes or giving items. NPC context: ' +
                JSON.stringify({
                  npc: people[p],
                  memory: s.memories[p],
                  scene: conversation(s, p).greeting,
                  options: lines.map((l) => [l.id, l.ru]),
                }),
            },
            { role: 'user', content: utterance },
          ],
        }),
      })
      if (result.ok) {
        const data = await result.json()
        const parsed = JSON.parse(data.choices[0].message.content)
        return {
          intent: lines.some((l) => l.id === parsed.intent) ? parsed.intent : null,
          reply: typeof parsed.reply === 'string' ? parsed.reply.slice(0, 350) : undefined,
        }
      }
    } catch {
      /* Authored dialogue stays available when the service is unavailable. */
    }
  }
  const t = utterance.toLowerCase().trim()
  if (/не (хочу|буду|надо|нужн|соглас|смогу)|не могу/.test(t) && !/(завтра|утром)/.test(t))
    return { intent: null, reply: 'Понял. А что вы предлагаете?' }
  if (/повторите|повтори|ещё раз|не расслышал/.test(t))
    return { intent: null, reply: conversation(s, p).greeting }
  if (
    /где|как (дойти|пройти|добраться)/.test(t) &&
    /магазин|ключ|лена|лену/.test(t) &&
    p !== 'lena'
  )
    return { intent: null, reply: 'Магазин Лены рядом с восьмым домом. Войти можно со двора.' }
  if (
    /(\d|восемь|семь|шесть|сегодня|утром).{0,22}или.{0,20}(\d|восемь|семь|шесть|завтра|вечером)/.test(
      t,
    )
  )
    return { intent: null, reply: 'Давайте договоримся точнее. Какой вариант вам подходит?' }
  const matched = lines.filter((l) => l.match.test(t))
  if (matched.length === 1) return { intent: matched[0].id }
  return {
    intent: null,
    reply: /спасибо/i.test(t)
      ? 'Пожалуйста! Что-нибудь ещё?'
      : /привет|здравствуйте/i.test(t)
        ? conversation(s, p).greeting
        : 'Не совсем понял. Можно чуть подробнее?',
  }
}
export async function act(s: State, a: Action): Promise<string> {
  const fail = (msg: string): never => {
    throw new GameError(msg)
  }
  const tick = (minutes: number) => {
    s.minute = Math.min(23 * 60 + 45, s.minute + minutes)
  }
  if (a.type === 'rest') {
    if (!s.key || s.district !== 'yard') fail('回到老住宅区，拿到钥匙后就能休息。')
    s.day++
    s.minute = 8 * 60 + 20
    s.money = Math.max(0, s.money - 90)
    note(s, '清晨醒来，结算当日生活费（最多 90 ₽）。')
    if (s.shift === 'reschedule' && (s.shiftDay ?? s.promised) === s.day - 1) {
      s.shift = 'fulfilled'
      s.money += 260
      note(s, '履行改班约定，早班结算 260 ₽。')
    }
    if (s.cargo === 'none')
      note(
        s,
        s.day % 2 === 0
          ? '早班司机收走了门口的货；下一批明天抵达。'
          : '新一批货到了，可以再问问列娜是否需要帮忙。',
      )
    if (s.cargo === 'promise' && s.promised < s.day) note(s, '列娜还在等你来搬昨天的货。')
    return '新的一天开始了。'
  }
  if (a.type === 'travel') {
    const d = districts.find((x) => x.id === a.target)
    if (!d) return fail('街区不存在。')
    if (s.district === d.id) return '你就在这里。'
    s.district = d.id
    tick(transitMinutes(s))
    if (!s.visits.includes(d.id)) {
      s.visits.push(d.id)
      note(s, '第一次来到' + d.zh + '。')
    }
    return '已抵达' + d.zh + '。'
  }
  if (a.type === 'level') {
    if (!levels.includes(a.target as Level)) fail('语言辅助档位无效。')
    if (a.global) {
      s.level = a.target as Level
      s.hints = {}
    } else s.hints[s.district] = a.target as Level
    return '俄语辅助已更新。'
  }
  if (a.type === 'visit') {
    if (!invited(s)) return fail('先获得街坊的邀请。')
    const room = backrooms[s.district]
    if (!s.collections.includes(room.object)) {
      s.collections.push(room.object)
      note(s, '受邀进入' + room.zh + '，收下' + room.object + '。')
      tick(8)
    }
    return room.description
  }
  if (a.type === 'playtest') {
    if (a.target === 'start' && !s.playtest) s.playtest = { level: assist(s) }
    else if (a.target === 'stop') delete s.playtest
    else return fail('观察记录设置无效。')
    return '试玩观察设置已保存。'
  }
  if (a.type === 'shop') {
    const shop = s.business
    if (!s.lease || !shop || s.district !== 'river') return fail('请前往已租下的河岸店铺。')
    const ops = operations[s.lease]
    switch (a.target) {
      case 'stock':
        if (s.money < supplyPrice(s)) return fail('余额不足，可以先接一份短工。')
        s.money -= supplyPrice(s)
        shop.stock += 4
        note(s, ops.supply + '，支付 ' + supplyPrice(s) + ' ₽。')
        break
      case 'regular':
      case 'premium':
        shop.price = a.target
        break
      case 'team':
        if (shop.team) return fail('今天已经安排了人手。')
        shop.team = true
        break
      case 'solo':
        shop.team = false
        break
      default:
        return fail('未知经营安排。')
    }
    return '经营安排已保存。'
  }
  if (a.type === 'say') {
    const p = a.person
    if (!p || !Object.hasOwn(people, p) || !localPeople(s).includes(p))
      return fail('对方现在不在这片街区。')
    const { lines } = conversation(s, p)
    let picked: Line | undefined, reply: string | undefined
    if (a.choice) {
      picked = lines.find((l) => l.id === a.choice)
      if (!picked) fail('这句对话已经结束，请再看一眼对方的回应。')
    } else {
      if (typeof a.text !== 'string' || !a.text.trim() || a.text.length > 600)
        fail('请输入 1–600 个字符。')
      const interpreted = await interpret(s, p, a.text!.trim(), lines)
      picked = lines.find((l) => l.id === interpreted.intent)
      reply = interpreted.reply
    }
    s.contacts[p] ??= 0
    s.metrics.push({
      day: s.day,
      scene: s.district + '/' + p,
      kind: a.choice ? 'choice' : 'free',
      level: assist(s),
      assisted: !!a.choice || a.assisted === true,
      intent: picked?.id ?? 'conversation',
    })
    if (
      s.playtest &&
      !s.playtest.firstQuestion &&
      !a.choice &&
      !a.assisted &&
      a.text &&
      /[а-яё]/i.test(a.text) &&
      (!picked || picked.id === 'listen') &&
      /\?|^(почему|зачем|как|где|когда|кто|что|сколько|можно)/i.test(a.text.trim())
    ) {
      s.playtest.firstQuestion = { text: a.text, day: s.day, npc: p, district: s.district }
    }
    tick(2)
    return picked ? resolveLine(s, p, picked.id) : reply || 'Не расслышал. Повторите, пожалуйста?'
  }
  return fail('未知操作。')
}
