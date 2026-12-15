import {
  cityOf,
  bond,
  isLead,
  residents,
  positions,
  zone,
  talk,
  merchandise,
  shopItems,
  settle,
  type Resident,
  type Item,
} from './block.ts'
import { type State, clock } from '../src/world.ts'
import { note, type Line } from '../src/dialogue.ts'
import type { Cloud } from './voice.ts'
import { neighbourhood } from './neighbourhood.ts'

export type Turn = { me: string; reply: string }
export interface Answer {
  intent: string | null
  reply: string
  zh: string
  gesture: 'point' | 'smile' | 'nod' | 'neutral' | 'concerned'
  fact: string
}
function answer(
  reply: string,
  zh: string,
  gesture: Answer['gesture'] = 'neutral',
  intent: string | null = null,
): Answer {
  return { reply, zh, gesture, intent, fact: '' }
}
const photos =
  /(?:люблю|нравится|увлекаюсь|хобби|интересуюсь|обожаю|занимаюсь).{0,30}(?:фотограф|снима|фото)|я (?:работаю )?фотограф/i
export const uncertain =
  /(?:\d|восемь|семь|шесть|сегодня|утром|завтра|рублей).{0,25}или.{0,18}(?:\d|восемь|семь|шесть|завтра|вечером|сегодня)|не уверен|может быть|то ли|пока не знаю|не обещаю|наверное|возможно/i
const no =
  /не (?:хочу|буду|нуж|соглас|могу|заберу|смогу|люблю|надо|покупа)|передумал|не надо|отмена/i
const question = /сколько|цен[ауые]|поч[её]м|есть ли|какой|скольк[ио]|что стоит/i
function local(s: State, p: Resident, t: string, lines: Line[], recent: Turn[]): Answer {
  const c = cityOf(s),
    items = merchandise(p)
  const mentioned = items.filter((k) => shopItems[k].match.test(t))
  const price = (id: Item) => shopItems[id].price + ' ₽'
  const person = isLead(p) ? bond(s, p) : undefined
  if (!/[а-яё]/i.test(t))
    return answer('Попробуйте по-русски. Можно совсем коротко.', '试着用俄语说，短短一句就好。')
  if (uncertain.test(t))
    return answer(
      'Давайте уточним. Какой именно вариант вам подходит?',
      '再确认一下，您指的是哪个选项？',
      'concerned',
    )
  // A delivery card can ask for an entrance just like a general directions question.
  const exact = lines.find(
    (l) => !['route', 'resident', 'interest'].includes(l.id) && l.ru.toLowerCase() === t,
  )
  if (exact) return answer('', '', 'nod', exact.id)
  if (/повтор|ещ[её] раз|не расслышал|помедленнее/.test(t))
    return answer(recent.at(-1)?.reply ?? talk(s, p).greeting, '重听上一句')
  if (merchandise(p).length && /^(да[,! ]*|беру|давайте|да, беру|хорошо)[. !]*$/u.test(t)) {
    const previous = recent.at(-1)
    if ((!person || person.day === s.day) && previous?.reply.endsWith('Будете брать?')) {
      const item = items.find((id) => shopItems[id].match.test(previous.me.toLowerCase()))
      if (item && previous.reply === 'Цена — ' + price(item) + '. Будете брать?')
        return answer('', '', 'nod', 'buy-' + item)
    }
  }
  if (/\d+\s*(?:руб|₽)|рублей|рубля|за сотню/.test(t) && mentioned.length === 1)
    return answer('Цена — ' + price(mentioned[0]) + '. Будете брать?', '价格为 ' + price(mentioned[0]) + '，要买吗？')
  if (/(?:во сколько|когда).{0,15}(?:при[йд]|подо[йд])/.test(t) && p==='lena' && s.cargo==='promise')
    return answer('С утра, как договаривались. Коробки у арки.', '按约定早上来。箱子在拱门边。')
  if (/(?:сколько|как).{0,16}врем|который час/.test(t))
    return answer('Сейчас ' + clock(s.minute) + '.', '现在是 ' + clock(s.minute) + '。')
  if (
    /(где|как|ищу|далеко|показ|дойти|найти|находится|пройти|подскаж).{0,40}(?:восьм|дом|магазин|лен[аыу]|арк|подъезд|вход|двор)/.test(
      t,
    )
  ) {
    const [x] = c.position
    if (x < -18)
      return answer(
        'Видите арку через дорогу? По переходу, потом в арку. Магазин слева, восьмой дом прямо.',
        '看到马路对面的拱门了吗？走斑马线穿过拱门，左边是店，直走是八号楼。',
        'point',
      )
    if (zone(c.position) === 'store')
      return answer(
        'Выйдите во двор. Справа от вас будет арка, слева — восьмой дом.',
        '走出店门，右边是拱门，左边是八号楼。',
        'point',
      )
    return answer(
      'Восьмой дом в глубине двора. Видите вывеску «Продукты»? Там работает Лена.',
      '八号楼在院子深处，列娜在挂着食品招牌的店里。',
      'point',
    )
  }
  if (p === 'petr' && /трамва/.test(t) && /жд[её]те|пройти/.test(t))
    return answer('Я жду трамвай у перехода, напротив метро.', '我在地铁对面的斑马线旁等电车。', 'point')
  if (/метро|трамва|остановк/.test(t))
    return answer(
      'Остановка у перехода. Метро через дорогу, смотрите на красную букву М.',
      '车站在斑马线旁，地铁在路对面，找红色的 M。',
      'point',
    )
  if (/где.{0,16}(коф|кафе)|перекусить/.test(t))
    return answer(
      'Во дворе за аркой есть кафе «Волна», прямо напротив магазина.',
      '拱门后的院子里有家“波浪”咖啡馆，就在店对面。',
      'point',
    )
  if (/помниш|помните|мо[её] хобби\?|чем я увлекаюсь/.test(t)) {
    if (person?.facts.length)
      return answer(
        'Помню! Вы рассказывали: «' + person.facts.at(-1) + '».',
        '我记得你上次提过的事。',
        'smile',
      )
    if (recent.length)
      return answer('Вы только что сказали: «' + recent.at(-1)!.me + '».', '你刚才这样跟我说。')
    return answer('Кажется, мы ещё не знакомы. Напомните?', '我们好像还不认识。提醒我一下？')
  }
  if (no.test(t) && !(/не могу.{0,25}завтра/.test(t) && lines.some((l) => l.id === 'promise'))) {
    return answer(
      'Хорошо, не настаиваю.',
      '好的，我不勉强。',
      'neutral',
      lines.some((l) => l.id === 'refuse') && /помо|времени|смогу|нести/.test(t) ? 'refuse' : null,
    )
  }
  if (mentioned.length > 1 || (mentioned.length && /\d|два|две|три|несколько|пару/.test(t)))
    return answer(
      'Давайте по одному. Что пробиваем первым?',
      '我们一件一件来，先结哪件？',
      'concerned',
    )
  if (mentioned.length) {
    const id = mentioned[0]
    if (/откуда|местн|свеж|производ/.test(t))
      return answer('Местные поставщики. Привезли сегодня утром.', '本地供应商今天早上送来的。')
    if (question.test(t) || !/дайте|можно|возьму|беру|хочу|куплю|мне|пожалуйста|продайте/.test(t))
      return answer('Цена — ' + price(id) + '. Будете брать?', '价格为 ' + price(id) + '，要买吗？')
    return answer('', '', 'nod', 'buy-' + id)
  }
  if (/сда[её]тся|снять квартир|аренд|квартплат|поч[её]м квартир/.test(t))
    return answer(
      'Здесь дороговато, рядом метро. Спросите хозяина, входят ли коммунальные услуги.',
      '这边靠地铁，有点贵。问问房东包不包水电。',
    )
  if (photos.test(t))
    return answer(
      p === 'sonya'
        ? 'Правда? А концерты уже снимали? Нам как раз нужен фотограф.'
        : 'Здорово! Вечером здесь красивый свет.',
      p === 'sonya' ? '真的呀？拍过演唱会吗？我们正缺一位摄影师。' : '真棒！这儿的傍晚很适合拍照。',
      'smile',
    )
  if (/шутк|анекдот|пошути|смешн/.test(t))
    return answer(
      p === 'timur'
        ? 'Мой навигатор считает, что у меня есть крылья.'
        : 'Солнце у нас бывает. Вчера на целых три секунды выглянуло!',
      p === 'timur' ? '我的导航以为我长了翅膀。' : '这儿也会出太阳。昨天足足露面了三秒钟！',
      'smile',
    )
  if (/погод|дожд|холод|осень|сентябр/.test(t))
    return answer('Дождь уже кончился. Только во дворе ещё лужи!', '雨已经停了，院子里还有积水。')
  if (/как вас зовут|как тебя зовут|кто вы|кто ты/.test(t))
    return answer(
      'Меня зовут ' + residents[p].name + '. А вас?',
      '我叫' + residents[p].name + '，您呢？',
      'smile',
    )
  if (/жив[её]те|жив[её]шь|куда (вы|ты)|местн/.test(t))
    return answer(
      p === 'petr'
        ? 'Я здесь проездом. Извините, мой трамвай!'
        : 'Часто здесь бываю. А вы недавно приехали?',
      '您是最近刚来的吗？',
    )
  if (/прощени|извини|простите/.test(t) && !lines.some((l) => l.id === 'apologize'))
    return answer('Ничего страшного. Всё в порядке.', '没关系，一切都好。', 'nod')
  if (/спасибо|благодар/.test(t))
    return answer('Пожалуйста! До встречи.', '不客气，回头见。', 'smile')
  if (/до свидани|пока|до встречи/.test(t)) return answer('До встречи!', '再见！', 'nod')
  if (/очень приятно|меня зовут|я из /.test(t))
    return answer('Очень приятно! Как вам наш район?', '很高兴认识你，觉得这里怎么样？', 'smile')
  if (/где работ|во сколько|когда открыт/.test(t))
    return answer(
      'Магазин во дворе, там можно спросить Лену.',
      '杂货店就在院子里，可以问列娜。',
      'point',
    )
  if (/ключ/.test(t) && s.key)
    return answer('Ключи уже у вас. Восьмой дом, со двора.', '钥匙已经在你手里，八号楼从院子进。')
  const matched = lines.filter(
    (l) =>
      !l.id.startsWith('buy-') &&
      !['route', 'resident', 'interest'].includes(l.id) &&
      l.match.test(t),
  )
  if (matched.length === 1) {
    const id = matched[0].id
    if (id === 'key' && !/забра|получ|дайте|отда|переда|за ключ|можно|нужн|возьму|приш[её]л/.test(t))
      return answer('Ключи у меня. Хотите забрать?', '钥匙在我这儿。要取吗？')
    if (id === 'promise' && !/завтра/.test(t))
      return answer('Перенесём на завтра или мне поискать кого-то ещё?', '改到明天，还是我找别人？', 'concerned')
    if (id === 'upgrade' && !/куплю|хочу куп|покупаю|беру|улучш|обнов/.test(t))
      return answer('Оборудование стоит 650 рублей. Решите брать — скажите.', '设备要 650 卢布。决定买的话告诉我。')
    if (id === 'key' && !/ключ/.test(t)) return answer('Вы за ключами?', '您来拿钥匙吗？')
    return answer('', '', 'nod', id)
  }
  if (/здравств|привет|добры[йе]|доброе/.test(t))
    return answer(talk(s, p).greeting, '向你打招呼。', 'smile')
  return answer(
    p === 'petr'
      ? 'Извините, я спешу. Спросите у соседей.'
      : 'Можно чуть подробнее? Что именно вы имеете в виду?',
    '可以再详细说一点吗？',
    'concerned',
  )
}
export async function respond(
  s: State,
  p: Resident,
  text: string,
  cloud: Cloud,
  temporary: Turn[],
  signal: AbortSignal,
) {
  const c = cityOf(s),
    { lines, greeting } = talk(s, p),
    relation = isLead(p) ? bond(s, p) : undefined
  const recent = relation?.recent ?? temporary
  const t = text.trim().toLowerCase()
  const topic = !uncertain.test(t) && !lines.some((l) => l.ru.toLowerCase() === t) &&
    !/пакет молок/.test(t) &&
    neighbourhood[p].find(([match]) => match.test(t))
  const base = topic ? answer(topic[1], topic[2]) : local(s, p, t, lines, recent)
  const level = c.sceneLevels[zone(c.position)] ?? 'A2'
  const context = {
    character: residents[p],
    time: clock(s.minute),
    day: s.day,
    place: zone(c.position),
    player: c.position,
    actor: positions(s)[p],
    knowledge:
      'Восток +x, юг +y. Метро (-47,0), переход (-27,0), арка (0,0), магазин (16,-14), кафе (20,15), д.8 (39,-3), трамвай (-16,12). Сентябрь, после дождя.',
    state: { key: s.key, shipment: s.cargo, photo: c.photo },
    relationship: relation ? { ...relation, recent: undefined } : null,
    sharedEvents: isLead(p) ? s.memories[p] : [],
    greeting,
    level,
    available: lines
      .filter((l) => !['route', 'resident', 'interest'].includes(l.id))
      .map((l) => [l.id, l.ru, l.zh]),
  }
  let output = base
  const shouldAsk =
    !topic && /[а-яё]/i.test(t) && !uncertain.test(t) && !lines.some((l) => l.ru.toLowerCase() === t)
  if (
    shouldAsk &&
    !(
      cloud.local &&
      (base.intent || base.gesture === 'point' || no.test(t) || question.test(t) || photos.test(t) ||
        /^(?:как (?:вас|тебя) зовут|кто (?:вы|ты)|спасибо|благодарю|до свидания|до встречи|здравствуйте|привет|повторите|который час)[.!? ]*$/u.test(t) ||
        /помниш|помните|мо[её] хобби\?|чем я увлекаюсь|будете брать/i.test(t) ||
        base.reply.endsWith('Будете брать?'))
    )
  ) {
    const result = await cloud.chat(context, recent, text, signal)
    if (result && /[а-яё]/i.test(result.reply)) {
      const valid = result.intent === null || lines.some((l) => l.id === result.intent)
      if (valid) output = result
    }
  }
  signal.throwIfAborted()
  // Price questions, uncertain commitments and negations never settle a paid action.
  if (
    output.intent &&
    ((no.test(t) && !['promise', 'refuse', 'reschedule'].includes(output.intent)) ||
      uncertain.test(t))
  )
    output = base
  if (output.intent?.startsWith('buy-') && base.intent !== output.intent) output = base
  if (
    output.intent &&
    output.intent !== 'listen' &&
    base.intent === null &&
    (/^(где|когда|сколько|почему|как|если|зачем)\s/i.test(t) || question.test(t))
  )
    output = base
  // A valid intent in the model's JSON is never proof that the player requested it.
  if (output.intent && output.intent !== base.intent && !['listen'].includes(output.intent))
    output = base
  const before = s.money
  if (output.intent) {
    const result = settle(s, p, output.intent)
    const moneyChanged = before !== s.money
    if (
      !output.reply ||
      moneyChanged ||
      output.intent.startsWith('buy-') ||
      [
        'key',
        'carry',
        'work',
        'shoot',
        'prints',
        'promise',
        'refer',
        'redirect',
        'finish',
      ].includes(output.intent)
    ) {
      output = {
        ...output,
        reply: result,
        zh: translation(result) || lines.find((l) => l.id === output.intent)?.zh || '',
      }
    }
  }
  if (relation && isLead(p)) {
    const newDay = relation.day !== s.day
    if (newDay) relation.familiarity++
    if (!Object.hasOwn(s.contacts, p)) s.contacts[p] = 0
    if (output.intent === 'listen' && relation.affection === 0) relation.affection++
    if (['apologize', 'reschedule', 'prints', 'redirect', 'finish'].includes(output.intent ?? '')) {
      relation.respect++
      relation.trust++
    }
    if (output.intent === 'blame') {
      relation.respect = Math.max(-3, relation.respect - 1)
      relation.trust--
    }
    relation.day = s.day
    const fact =
      photos.test(t) || /меня зовут|люблю|я из |увлекаюсь|работаю|мне нравится/.test(t)
        ? text
        : output.fact
    if (fact && text.includes(fact) && !no.test(t) && !relation.facts.includes(fact)) {
      relation.facts.push(fact.slice(0, 140))
      relation.facts = relation.facts.slice(-12)
    }
  }
  recent.push({ me: text, reply: output.reply })
  recent.splice(0, Math.max(0, recent.length - 8))
  s.minute = Math.min(1425, s.minute + 2)
  return output
}
export function nextDay(s: State) {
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
        ? '早班司机收走了门口的货，下一批明天抵达。'
        : '新一批货到了，可以再问问列娜是否需要帮忙。',
    )
  if (s.cargo === 'promise' && s.promised < s.day) note(s, '列娜还在等你来搬昨天的货。')
  const c = cityOf(s)
  if (c.photo === 'none' && c.bonds.sonya?.facts.some((f) => photos.test(f) && !no.test(f))) {
    c.photo = 'invited'
    c.invitations.push(
      'Соня · Привет! Ты же говорил, что любишь фотографировать. Снимешь наш концерт в кафе?',
    )
  }
  if (s.cargo === 'promise') {
    c.missed = s.day > s.promised + 1
    if (c.missed && s.day === s.promised + 2) bond(s, 'lena').trust--
    c.invitations.push(
      c.missed
        ? 'Лена · Я так и не дождалась вас. Всё в порядке?'
        : 'Лена · Доброе утро! Вы вчера обещали помочь. Заглянете?',
    )
  }
  if (s.cargo === 'done' && s.cargoDay === s.day - 1)
    c.invitations.push('Лена · Спасибо за вчерашнюю помощь! Есть для вас подработка.')
  c.seat = false
  c.position = [52, -5, 0]
  c.homeOpen = true
}
export function translation(text: string): string {
  const dictionary: Record<string, string> = {
    'Получилось? Покажешь, что снял?': '拍到了吗？能给我看看吗？',
    'Здравствуйте! Вы что-то ищете?': '您好，您在找什么吗？',
    'Слушаю вас, только у меня трамвай через минуту.': '您说吧，我的电车一分钟后就到了。',
    'Добрый вечер! Вам чай или кофе?': '晚上好！您要茶还是咖啡？',
    'Привет! Вы тоже к метро?': '你好，你也去地铁站吗？',
    'Здравствуйте. Вы к кому?': '您好，您来找谁？',
    'Привет! Нужен адрес? Я тут каждый проезд знаю.': '你好！找地址吗？这儿每条路我都认识。',
    'Привет! Слышите музыку? Это наша репетиция.': '你好！听见音乐了吗？那是我们在排练。',
    'Отлично! Жду у сцены в кафе. За фотографии заплатим четыреста рублей.':
      '好，我在咖啡馆舞台旁等你。演出照片的报酬是 400 卢布。',
    'Какие живые кадры! Спасибо. Вот твои четыреста рублей.':
      '拍得真生动！谢谢，这是你的 400 卢布。',
    'Здравствуйте! Вы за ключами от восьмого дома?': '您好，您是来取八号楼钥匙的吗？',
    'Вот ваши ключи. Восьмой дом, со двора. Если что — заходите!':
      '这是你的钥匙，八号楼，从院子进。有事再来找我！',
    'Спасибо! Видите коробки у соседнего подъезда? Их оставили не там.':
      '谢谢！看见隔壁入口的纸箱了吗？货放错地方了。',
    'Договорились. Буду ждать завтра!': '说定了，明天等你！',
    'Водителя зовут Тимур. Найдите его, пожалуйста.': '司机叫季穆尔，请找到他。',
    'Вот теперь всё на месте. Держите двести сорок рублей за помощь!':
      '货到齐了，给你 240 卢布辛苦费！',
    'Спасибо! Заберите коробку у арки и принесите её к кассе.':
      '谢谢！请把拱门旁边的纸箱拿到收银台。',
    'Вы пришли, как обещали! Коробки ещё здесь.': '你如约来了！箱子还在这儿。',
    'Коробки у чужого подъезда. Сможете перенести их или поговорить с водителем?':
      '箱子放错楼门了，能搬过来或者去找司机吗？',
    'Ты говорил, что любишь фотографировать. Поснимаешь наш концерт в кафе?':
      '你说喜欢摄影，愿意来咖啡馆拍摄我们的演出吗？',
    'Клиент просит кофе без сахара. Как уточните заказ?': '顾客想要无糖咖啡，你会怎么确认？',
    'Молоко закончилось. Есть овсяное. Что скажете гостю?':
      '牛奶没了，还有燕麦奶。你会怎么向客人说明？',
    'Посылку ждут в девятом доме. Узнайте, с какой стороны вход.':
      '九号楼有人等包裹，问问入口在哪一侧。',
    'Со двора. Получатель просит позвонить, когда вы на месте.': '从院子进，收件人请你到了打电话。',
    'Нужна площадка для группы. Сначала узнайте, сколько мест в зале.':
      '乐队需要场地，先问问大厅有多少座位。',
    'Сорок мест. Группа согласна, если будет гонорар. Что предложите?':
      '四十个座位。乐队要求有报酬，你怎么提议？',
  }
  const price = text.match(/с вас (\d+) ₽/)
  if (price) return '一共 ' + price[1] + ' 卢布，小票在袋子里。'
  if (text.startsWith('Снова здравствуйте! '))
    return '又见面了！' + translation(text.slice('Снова здравствуйте! '.length))
  return dictionary[text] ?? ''
}
