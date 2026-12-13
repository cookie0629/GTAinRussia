import { shopQuote } from './business.ts'
import { careers, people, shipmentPresent, type Career, type Person, type State } from './world.ts'

export interface Line {
  id: string
  ru: string
  zh: string
  cue: string
  match: RegExp
}
const line = (id: string, ru: string, zh: string, cue: string, match: RegExp): Line => ({
  id,
  ru,
  zh,
  cue,
  match,
})
const key = line(
  'key',
  'Здравствуйте! Можно забрать ключи?',
  '您好，我能来取钥匙吗？',
  'забрать · ключи',
  /ключ|квартир/,
)
const help = line(
  'offer',
  'Вам помочь с коробками?',
  '这些箱子需要帮忙吗？',
  'помочь · коробки',
  /помо|помог|помощ|короб/,
)
const carry = line(
  'carry',
  'Я сам отнесу коробки в магазин.',
  '我来把箱子搬到店里。',
  'отнести · магазин',
  /отнес|перенес|перенос|перетащ|занес|занос|возьму|сам.{0,18}короб|помо.{0,15}(сейчас|нести)/,
)
const driver = line(
  'refer',
  'Я объясню водителю, где вход.',
  '我去向司机解释入口在哪儿。',
  'объяснить · водитель',
  /водител|объясн|адрес|тимур/,
)
const later = line(
  'promise',
  'Сегодня не могу. Помогу завтра.',
  '今天不行，我明天来。',
  'сегодня · завтра',
  /завтра|не могу|устал/,
)
const deliver = line(
  'redirect',
  'Коробки ждут в магазине. Вход со двора.',
  '货送到店里，请从院子进。',
  'магазин · со двора',
  /двор|магазин|короб|вход/,
)
const listen = line(
  'listen',
  'А почему для вас это важно?',
  '这件事为什么对您这么重要？',
  'почему · важно',
  /почему|важно|мечта|расскажи|как дела|о себе|как ты|как вы/,
)
const work = line(
  'work',
  'У вас есть для меня работа?',
  '您这儿有适合我的工作吗？',
  'есть · работа',
  /работ|подработ|заказ|смен|поручен/,
)
const friend = line(
  'friend',
  'Давайте встретимся вечером во дворе.',
  '晚上在院子里见吧。',
  'встретиться · вечером',
  /встрет|вечер|во дворе/,
)
const upgrade = line(
  'upgrade',
  'Я хочу купить новое оборудование.',
  '我想升级工作装备（650 ₽）。',
  'купить · оборудование',
  /оборудован|купить|техник|велосипед/,
)
const run = line(
  'operate',
  'Открываемся! Заказы на сегодня готовы.',
  '开门营业，处理今天的订单。',
  'открыться · заказы',
  /откры|заказ|готов|работ/,
)
const waves: Record<Person, string> = {
  lena: 'Добрый день! Вы, кажется, недавно в нашем дворе?',
  timur: 'Привет! Нужен адрес? Я тут каждый проезд знаю.',
  sonya: 'Привет! Слышите музыку? Это наша репетиция.',
  irina: 'Добрый день. Вы по поводу помещения на набережной?',
}
const stories: Record<Person, string> = {
  lena: 'Хочу хоть раз закрыть магазин пораньше и выпить чаю с сестрой. Только кому оставить кассу?',
  timur: 'Коплю на фургон. Будет своя команда — и никто не заставит нас ездить без перерыва.',
  sonya: 'Я обещала музыкантам гонорар. Нужен человек, который поручится за площадку.',
  irina: 'Здесь живут семьи. Мне нужен арендатор, с которым соседи смогут договориться.',
}
export const personCareer = (p: Person): Career | undefined =>
  (Object.keys(careers) as Career[]).find((c) => careers[c].person === p)
const orders: Record<Career, [string, Line, string, Line]> = {
  retail: [
    'Клиент просит кофе без сахара. Как уточните заказ?',
    line(
      'confirm',
      'Вам кофе без сахара, верно?',
      '确认无糖咖啡订单。',
      'кофе · без сахара',
      /без сахар|неслад|не добав.{0,12}сах/,
    ),
    'Молоко закончилось. Есть овсяное. Что скажете гостю?',
    line(
      'finish',
      'Можно предложить овсяное молоко?',
      '向客人询问能否换成燕麦奶。',
      'предложить · овсяное',
      /овсян|замен.{0,15}молок/,
    ),
  ],
  delivery: [
    'Посылку ждут в девятом доме. Узнайте, с какой стороны вход.',
    line(
      'confirm',
      'Подскажите, где вход в девятый дом?',
      '问清九号楼从哪一边进。',
      'подскажите · вход',
      /вход|подъезд|как.{0,12}попасть/,
    ),
    'Со двора. Получатель просит позвонить, когда вы на месте.',
    line(
      'finish',
      'Я уже во дворе. Можете забрать посылку?',
      '到院子后联系收件人。',
      'во дворе · забрать',
      /во дворе|на месте|забра.{0,10}посыл|приехал/,
    ),
  ],
  culture: [
    'Нужна площадка для группы. Сначала узнайте, сколько мест в зале.',
    line(
      'confirm',
      'Сколько человек помещается в зале?',
      '确认场地容纳人数。',
      'сколько · мест',
      /сколько|вместимост|помеща/,
    ),
    'Сорок мест. Группа согласна, если будет гонорар. Что предложите?',
    line(
      'finish',
      'Мы оплатим выступление из выручки за билеты.',
      '商定从门票收入支付演出费。',
      'оплатить · билеты',
      /оплат|гонорар|выручк|билет|заплат/,
    ),
  ],
}
const followUps: Record<Career, [string, Line, string, Line]> = {
  retail: [
    'Поставщик привёз меньше молока, чем в накладной. Как начнёте разговор?',
    line(
      'confirm',
      'Давайте сверим количество с накладной.',
      '核对送货数量。',
      'сверить · количество',
      /количеств|накладн|сверим/,
    ),
    'Он может довезти остальное только завтра. Вам открываться в восемь.',
    line(
      'finish',
      'Договорились, если привезёте до восьми утра.',
      '商定开门前补货。',
      'до восьми · утром',
      /до восьми|до 8|до открыти|к восьми/,
    ),
  ],
  delivery: [
    'Заказчик дал адрес без подъезда. Что уточните до выезда?',
    line(
      'confirm',
      'Подскажите номер подъезда и код двери.',
      '核实门栋和门禁。',
      'номер · код',
      /подъезд|код|домофон/,
    ),
    'Второй подъезд. Получатель опаздывает, а у вас следующий адрес.',
    line(
      'finish',
      'Я вернусь после следующей доставки. Встретимся через час?',
      '调整路线并约定一小时后交接。',
      'вернуться · через час',
      /через час|вернусь|после.{0,15}достав|позже/,
    ),
  ],
  culture: [
    'Соседи просят закончить концерт раньше. Как выслушаете их?',
    line(
      'confirm',
      'Подскажите, до какого часа вам удобно?',
      '询问邻居能接受的结束时间。',
      'до какого часа · удобно',
      /до как|удобн|когда/,
    ),
    'До девяти. Музыкантам нужно два часа на программу.',
    line(
      'finish',
      'Начнём в семь и закончим к девяти.',
      '提前开演，晚上九点结束。',
      'в семь · к девяти',
      /в семь|в 7|девяти|в 19/,
    ),
  ],
}
function orderFor(s: State, c: Career) {
  return s.xp[c] % 2 === 0 ? orders[c] : followUps[c]
}
const blamed = '把交接失误推给了我。'
const apologized = '主动承认失误，一起修正了交接地址。'
const disputeOpen = (s: State) =>
  s.memories.timur?.includes(blamed) && !s.memories.timur.includes(apologized)
const solutions = [
  line(
    'keep',
    'Мы уже обещали вечер соседям. Давайте выберем другой день.',
    '守住约定，另约包场日期。',
    'обещали · другой день',
    /другой день|обещал|сохран.{0,15}обещ/,
  ),
  line(
    'split',
    'До шести зал ваш, а вечером здесь встречаются соседи.',
    '白天包场，晚上留给街坊。',
    'до шести · вечером',
    /до шести|дн[её]м|по времени|раздел|по очереди/,
  ),
  line(
    'move',
    'Предлагаю оплатить соседям соседнюю площадку.',
    '支付 150 ₽ 为社区活动换场。',
    'оплатить · площадку',
    /площадк|перенес|перенос|опла/,
  ),
  line(
    'decline',
    'Эти условия нам не подходят. Откажемся от заказа.',
    '结束谈判，承担准备成本。',
    'условия · отказаться',
    /не подход|откаж|отказ/,
  ),
]
const shifts = [
  line(
    'cover',
    'Да, выйду вечером. Я предупредил друзей.',
    '接受夜班并通知朋友。',
    'выйти · вечером',
    /да|выйду|соглас|могу вечером/,
  ),
  line(
    'reschedule',
    'Я обещал прийти во двор. Можно выйти утром?',
    '提出改上早班，保住约定。',
    'обещал · утром',
    /утр|завтра|обещал|помен/,
  ),
]
export function conversation(s: State, p: Person): { greeting: string; lines: Line[] } {
  const c = personCareer(p)
  let greeting = waves[p]
  const lines: Line[] = []
  if (p === 'lena') {
    if (!s.key) {
      greeting = 'Здравствуйте! Вы за ключами от восьмого дома?'
      lines.push(key)
    } else if (s.cargo === 'none' && shipmentPresent(s)) lines.push(help)
    if (s.cargo === 'offered' || (s.cargo === 'promise' && s.day > s.promised)) {
      greeting =
        s.cargo === 'promise' && s.day > s.promised
          ? 'Вы пришли, как обещали! Коробки ещё здесь.'
          : 'Коробки у чужого подъезда. Сможете перенести их или поговорить с водителем?'
      lines.push(carry, driver, ...(s.cargo === 'offered' ? [later] : []))
    }
    if (s.cargo === 'referred')
      greeting = 'Тимур ждёт во дворе или на складе. Объясните ему, где вход.'
    if (s.cargo === 'done')
      greeting =
        s.day > (s.cargoDay ?? 1)
          ? 'Здравствуйте! Товар уже на полках. Спасибо, что тогда помогли!'
          : 'Спасибо, товар на месте!'
  }
  if (p === 'timur' && s.cargo === 'referred') {
    greeting = 'Куда везти коробки? У какого входа ждут?'
    lines.push(deliver)
  }
  if (c && s.job?.career === c) {
    const o = orderFor(s, c)
    if (s.district === careers[c].district) {
      greeting = s.job.stage === 0 ? o[0] : o[2]
      lines.unshift(s.job.stage === 0 ? o[1] : o[3])
      if (c === 'delivery' && s.job.stage === 1 && !s.memories.timur?.includes(blamed)) {
        lines.push(
          line(
            'blame',
            'Я ждал у другого входа. Это ты дал неверный адрес!',
            '把走错入口的责任推给季穆尔。',
            'другой вход · неверный адрес',
            /ты дал неверный|ты виноват/,
          ),
        )
      }
    } else greeting = 'Встретимся на месте. Адрес уже в вашем журнале.'
  }
  if (p === 'timur' && disputeOpen(s)) {
    greeting = 'Ты тогда обвинил меня при клиенте. Давай сначала разберёмся, кто перепутал вход.'
    lines.unshift(
      line(
        'apologize',
        'Прости, я перепутал вход. Давай исправим адрес вместе.',
        '承认走错入口，一起补救。',
        'прости · перепутал вход',
        /прости|извини|моя ошибк/,
      ),
    )
  }
  if (p === 'lena' && s.friendDay === s.day && !s.shift) {
    greeting = 'Меня срочно просят остаться с сестрой. Вы сможете выйти вечером вместо меня?'
    lines.unshift(...shifts)
  }
  if (s.key && c && !s.job && s.lastJob[c] !== s.day && s.day > 1) lines.push(work)
  if (c && s.xp[c] > 0 && !s.gear.includes(c) && s.money >= 650) lines.push(upgrade)
  if (s.key && p === 'sonya' && s.day > 1 && !s.friendDay) lines.push(friend)
  if (p === 'irina' && s.district === 'center' && !s.lease) {
    for (const k of Object.keys(careers) as Career[])
      if (
        s.xp[k] >= 2 &&
        (s.contacts[careers[k].person] ?? 0) >= 2 &&
        s.money >= 600 &&
        !(k === 'delivery' && disputeOpen(s))
      ) {
        const words = {
          retail: ['кафе', 'каф'],
          delivery: ['службу доставки', 'достав'],
          culture: ['студию', 'студи'],
        }[k]
        lines.push(
          line(
            'lease-' + k,
            'Я хочу открыть ' + words[0] + '. Обсудим аренду?',
            '缴纳 600 ₽ 签下' + careers[k].shop + '租约。',
            'открыть · ' + words[0],
            new RegExp(words[1]),
          ),
        )
      }
    if (!lines.length)
      greeting =
        'Аванс — шестьсот рублей. Принесите два выполненных заказа по вашей специальности и рекомендацию коллеги.'
  }
  if (p === 'irina' && s.district === 'river' && s.lease) {
    if (!s.ending && s.day > s.opened) {
      greeting =
        'Клиент хочет снять весь зал на вечер. Но вы уже пригласили соседей. Что им предложим?'
      lines.push(...solutions.filter((l) => l.id !== 'move' || s.money >= 150))
    } else if (s.ending && s.business?.lastDay !== s.day && (s.business?.stock ?? 0) > 0)
      lines.push(run)
    else if (!s.ending) greeting = 'Ключи у вас. Завтра обсудим первый большой заказ.'
  }
  lines.push(listen)
  return { greeting, lines }
}
export const note = (s: State, text: string) => {
  s.journal.push({ day: s.day, text })
}
function remember(s: State, p: Person, m: string, trust = 1) {
  const mem = (s.memories[p] ??= [])
  if (!mem.includes(m)) {
    mem.push(m)
    s.contacts[p] = (s.contacts[p] ?? 0) + trust
  }
}
function collect(s: State, item: string) {
  if (!s.collections.includes(item)) s.collections.push(item)
}
export function resolveLine(s: State, p: Person, id: string): string {
  const c = personCareer(p)
  s.contacts[p] ??= 0
  switch (id) {
    case 'key':
      s.key = true
      collect(s, '8 号楼的钥匙')
      note(s, '从列娜手里接过钥匙，可以回家了。')
      return 'Вот ваши ключи. Восьмой дом, со двора. Если что — заходите!'
    case 'offer':
      s.cargo = 'offered'
      return 'Спасибо! Видите коробки у соседнего подъезда? Их оставили не там.'
    case 'promise':
      s.cargo = 'promise'
      s.promised = s.day
      note(s, '答应列娜明天来帮忙搬货。')
      return 'Договорились. Буду ждать завтра!'
    case 'refer':
      s.cargo = 'referred'
      note(s, '去院子或仓库找到季穆尔，告诉他正确的送货入口。')
      return 'Водителя зовут Тимур. Найдите его, пожалуйста.'
    case 'carry':
    case 'redirect':
      s.cargo = 'done'
      s.cargoDay = s.day
      s.money += 240
      remember(s, 'lena', '帮忙把货送到了店里。', 2)
      if (id === 'redirect') remember(s, 'timur', '帮我问清了卸货地址。')
      note(s, '货物进店，列娜付了 240 ₽。')
      return 'Вот теперь всё на месте. Держите двести сорок рублей за помощь!'
    case 'listen':
      remember(s, p, '认真听过我的心事。')
      return stories[p]
    case 'friend':
      s.friendDay = s.day
      note(s, '约好今晚与索尼娅在院子里见面。去问问列娜的排班。')
      return 'Отлично! Вечером во дворе. Я принесу новые записи.'
    case 'cover':
    case 'reschedule':
      s.shift = id
      if (id === 'cover') {
        s.money += 260
        remember(s, 'lena', '为我顶过晚班。')
        note(s, '顶班得到 260 ₽。索尼娅把歌单发到了手机上。')
      } else {
        remember(s, 'sonya', '守住了院子里的约定。')
        remember(s, 'lena', '提前商量了改班。')
        s.shiftDay = s.day
        note(s, '列娜同意改班，晚上仍能和索尼娅见面。')
      }
      return id === 'cover'
        ? 'Спасибо! Соня передала вам плейлист.'
        : 'Хорошо, утром так утром. Спасибо, что предупредили.'
    case 'work':
      if (!c) break
      s.job = { career: c, stage: 0, day: s.day }
      note(
        s,
        '接下' +
          careers[c].zh +
          '委托，请前往' +
          { retail: '中央市场', delivery: '车站与仓储区', culture: '大学区' }[c] +
          '找' +
          people[p].zh +
          '。',
      )
      return 'Договорились! Адрес у вас в журнале. Увидимся на месте.'
    case 'confirm':
      if (!s.job) break
      s.job.stage = 1
      return orderFor(s, s.job.career)[2]
    case 'finish':
      if (!c || !s.job) break
      {
        const pay = s.gear.includes(c) ? 640 : 320
        s.money += pay
        s.xp[c]++
        s.lastJob[c] = s.day
        s.job = null
        remember(s, p, '完成第 ' + s.xp[c] + ' 份职业订单。')
        collect(s, careers[c].collectible)
        note(s, careers[c].zh + '订单完成，收入 ' + pay + ' ₽。')
        return 'Отличная работа. Ваш заработок — ' + pay + ' рублей!'
      }
    case 'blame':
      remember(s, p, blamed, 0)
      s.contacts[p] = Math.max(0, (s.contacts[p] ?? 0) - 1)
      note(s, '季穆尔记下了这次争执。想合伙开配送站，得先把话讲开。')
      return 'Я записал адрес правильно. До разговора о партнёрстве надо разобраться.'
    case 'apologize':
      remember(s, p, apologized)
      note(s, '季穆尔接受道歉，愿意重新谈合作。')
      return 'Спасибо, что сказал. Теперь сработаемся.'
    case 'upgrade':
      if (!c) break
      s.money -= 650
      s.gear.push(c)
      collect(s, careers[c].gear)
      note(s, '购置' + careers[c].gear + '，每天订单容量翻倍。')
      return 'Всё готово. Теперь сможете брать двойной заказ!'
    case 'operate': {
      const quote = shopQuote(s)
      if (!quote || !s.business || !quote.units) break
      s.money += quote.net
      s.business.stock -= quote.units
      s.business.lastDay = s.day
      note(
        s,
        '开店结算：完成 ' +
          quote.units +
          ' 单，营业收入 ' +
          quote.gross +
          ' ₽，工资 ' +
          quote.wages +
          ' ₽。',
      )
      return 'Всё готово! Сегодня мы обслужили заказов: ' + quote.units + '. Выручка уже в кассе.'
    }
  }
  if (id.startsWith('lease-')) {
    const k = id.slice(6) as Career
    s.money -= 600
    s.lease = k
    s.opened = s.day
    s.business = { stock: 4, price: 'regular', team: false, lastDay: 0, partner: careers[k].person }
    collect(s, '河岸铺面的租约')
    note(s, '租下河岸空铺，开设' + careers[k].shop + '。')
    return 'Договор подписан. Завтра увидимся на набережной!'
  }
  if (solutions.some((l) => l.id === id)) {
    const result = (
      {
        keep: ['守住社区之约', 280],
        split: ['分时共享店铺', 620],
        move: ['另租社区场地', 370],
        decline: ['包场谈判告吹', -120],
      } as const
    )[id as 'keep' | 'split' | 'move' | 'decline']
    s.ending = result[0]
    s.money = Math.max(0, s.money + result[1])
    s.guests = (Object.keys(s.contacts) as Person[])
      .filter((k) => (s.contacts[k] ?? 0) >= 1 && (id !== 'decline' || k !== 'irina'))
      .map((k) => people[k].zh)
    if (id === 'split') s.guests.push('包场客户')
    collect(s, '开业日的合照')
    note(
      s,
      s.ending +
        '，经营净收入 ' +
        result[1] +
        ' ₽。开门当天到场：' +
        (s.guests.join('、') || '附近的邻居') +
        '。',
    )
    return 'Запишем наше решение. Поздравляю с открытием!'
  }
  throw Error('未知对话结果')
}
