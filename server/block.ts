import { people, type State, type Person, type Level } from '../src/world.ts'
import { conversation, note, resolveLine, type Line } from '../src/dialogue.ts'

export type Vec = [number, number, number]
export const places = {
  metro: [-47, 0, 0],
  arch: [0, 0, 0],
  counter: [18, -21, 0],
  store: [16, -14, 0],
  entrance: [39, -3, 0],
  door: [44, -3, 0],
  luggage: [47, -2, 0],
  bed: [54, -7, 0],
  cafe: [20, 15, 0],
  chair: [17, 21, 0],
  boxes: [9, 2, 0],
  stop: [-16, 12, 0],
  farStop: [-16, 130, 0],
  camera: [14, 22, 0],
  stage: [24, 25, 0],
  bench: [30, 8, 0],
  locker: [51, 2, 0],
} satisfies Record<string, Vec>
export const residents = {
  lena: {
    name: 'Лена',
    role: 'Хозяйка магазина. Общительная, практичная, за прилавком с утра. Хочет навестить сестру.',
    voice: 'lena',
  },
  timur: {
    name: 'Тимур',
    role: 'Курьер. Шутит, экономит время. Хочет купить фургон и собрать команду.',
    voice: 'timur',
  },
  sonya: {
    name: 'Соня',
    role: 'Редактор студенческого радио, любит музыку и фотографию. Ищет фотографа для концерта.',
    voice: 'sonya',
  },
  nina: {
    name: 'Нина',
    role: 'Соседка из дома №8, гуляет, знает двор и может показать дорогу.',
    voice: 'lena',
  },
  petr: { name: 'Пётр', role: 'Пассажир, спешит на трамвай. Отвечает коротко.', voice: 'timur' },
  vera: {
    name: 'Вера',
    role: 'Официантка в кафе «Волна». Знает меню и местные концерты.',
    voice: 'sonya',
  },
  olga: {
    name: 'Ольга',
    role: 'Студентка, идёт на метро. Недавно здесь, любит шутить.',
    voice: 'sonya',
  },
  maxim: {
    name: 'Максим',
    role: 'Сосед. Едет на работу, знает остановки и ближайшие магазины.',
    voice: 'timur',
  },
} as const
export type Resident = keyof typeof residents
export type Lead = Extract<Person, Resident>
export const isLead = (id: Resident): id is Lead => Object.hasOwn(people, id)
export type Relationship = {
  familiarity: number
  trust: number
  affection: number
  respect: number
  facts: string[]
  recent: { me: string; reply: string }[]
  day: number
}
export type City = {
  position: Vec
  inventory: Record<string, number>
  words: { ru: string; zh: string }[]
  bonds: Partial<Record<Lead, Relationship>>
  sceneLevels: Record<string, Level | 'B2' | 'C1'>
  invitations: string[]
  photo: 'none' | 'invited' | 'booked' | 'taken' | 'paid'
  dropped: boolean
  carrying: boolean
  collecting: boolean
  missed: boolean
  seat: boolean
  homeOpen: boolean
}
export function cityOf(s: State): City {
  return (s.city ??= {
    position: [...places.metro],
    inventory: {},
    words: [],
    bonds: {},
    sceneLevels: {},
    invitations: [],
    photo: 'none',
    dropped: false,
    carrying: false,
    collecting: false,
    missed: false,
    seat: false,
    homeOpen: false,
  })
}
export function bond(s: State, p: Lead) {
  return (cityOf(s).bonds[p] ??= {
    familiarity: 0,
    trust: s.contacts[p] ?? 0,
    affection: 0,
    respect: 0,
    facts: [],
    recent: [],
    day: 0,
  })
}
export function positions(s: State): Record<Resident, Vec> {
  const morning = s.minute < 720
  return {
    lena: [18, -22, 0],
    timur: morning ? [10, 4, 0] : [8, 7, 0],
    sonya: ['booked', 'taken', 'paid'].includes(cityOf(s).photo)
      ? [25, 24, 0]
      : morning
        ? [30, 8, 0]
        : [22, 21, 0],
    nina: [-42, 3, 0],
    petr: [-16, 9, 0],
    vera: [25, 18, 0],
    olga: [-10, -5, 0],
    maxim: [34, -2, 0],
  }
}
export const distance = (a: Vec, b: Vec) => Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2])
export function zone(p: Vec) {
  const [x, y] = p
  if (x >= 8 && x <= 26 && y >= -27 && y <= -14) return 'store'
  if (x >= 13 && x <= 30 && y >= 15 && y <= 29) return 'cafe'
  if (x > 44 && x <= 57 && y >= -12 && y <= 6) return 'flat'
  if (x >= 39 && x <= 44 && y >= -12 && y <= 6) return 'hall'
  if (x < -36) return 'metro'
  if (x < 6) return 'street'
  return 'yard'
}
export function verifyPosition(s: State, point: unknown): asserts point is Vec {
  if (
    !Array.isArray(point) ||
    point.length !== 3 ||
    !point.every(Number.isFinite) ||
    Math.abs(point[0]) > 200 ||
    Math.abs(point[1]) > 200 ||
    point[2] < -1 ||
    point[2] > 10
  )
    throw Error('位置超出了街区边界。')
  if (zone(point as Vec) === 'flat' && !(s.key && cityOf(s).homeOpen))
    throw Error('先用钥匙打开公寓。')
}
export const shopItems = {
  water: { ru: 'бутылку воды', zh: '一瓶水', price: 45, match: /вод[ауы]/ },
  bread: { ru: 'буханку хлеба', zh: '一条面包', price: 69, match: /хлеб|батон/ },
  milk: { ru: 'пакет молока', zh: '一盒牛奶', price: 95, match: /молок/ },
  soap: { ru: 'мыло', zh: '肥皂', price: 73, match: /мыл[оа]/ },
  coffee: { ru: 'кофе', zh: '咖啡', price: 160, match: /кофе|латте|капучино/ },
  tea: { ru: 'чай', zh: '茶', price: 90, match: /ча[йя]/ },
}
export type Item = keyof typeof shopItems
export function merchandise(p: Resident): Item[] {
  if (p === 'lena') return ['water', 'bread', 'milk', 'soap']
  if (p === 'vera') return ['coffee', 'tea']
  return []
}
export function talk(s: State, p: Resident) {
  const c = cityOf(s)
  const base = isLead(p)
    ? conversation(s, p)
    : {
        greeting: {
          nina: 'Здравствуйте! Вы что-то ищете?',
          petr: 'Слушаю вас, только у меня трамвай через минуту.',
          vera: 'Добрый вечер! Вам чай или кофе?',
          olga: 'Привет! Вы тоже к метро?',
          maxim: 'Здравствуйте. Вы к кому?',
        }[p],
        lines: [] as Line[],
      }
  if (
    s.job &&
    isLead(p) &&
    s.job.career === ({ lena: 'retail', timur: 'delivery', sonya: 'culture' } as const)[p]
  ) {
    // The corner shop, courier stop and pop-up stage host the first local orders.
    const workDistrict = ({ lena: 'market', timur: 'depot', sonya: 'campus' } as const)[p]
    const work = conversation({ ...s, district: workDistrict }, p)
    base.lines = work.lines
    base.greeting = work.greeting
  }
  if (!isLead(p)) {
    base.lines.push({
      id: 'route',
      ru: 'Как пройти к восьмому дому?',
      zh: '去八号楼怎么走？',
      cue: 'как пройти · дом',
      match: /пройти/,
    })
    base.lines.push({
      id: 'resident',
      ru: 'Вы здесь живёте?',
      zh: '您住在这里吗？',
      cue: 'здесь · жить',
      match: /жив[ёе]те/,
    })
  }
  if (p === 'lena' && c.missed && s.cargo === 'promise')
    base.greeting = 'Вчера я так и не дождалась вас. Что случилось? Коробки пока здесь.'
  if (p === 'sonya' && c.photo === 'none' && !c.bonds.sonya?.facts.some((f) => /фото/.test(f)))
    base.lines.push({
      id: 'interest',
      ru: 'Я люблю фотографировать.',
      zh: '我喜欢摄影',
      cue: 'любить · фотографировать',
      match: /люблю фотографировать/,
    })
  if (p === 'sonya' && c.photo === 'invited') {
    base.greeting = 'Ты говорил, что любишь фотографировать. Поснимаешь наш концерт в кафе?'
    base.lines.unshift({
      id: 'shoot',
      ru: 'Да, я могу снять концерт.',
      zh: '答应拍摄演出',
      cue: 'снять · концерт',
      match: /сниму|могу сня|поснимаю|согласен|конечно/,
    })
  }
  if (p === 'sonya' && c.photo === 'taken') base.greeting = 'Получилось? Покажешь, что снял?'
  if (p === 'sonya' && c.photo === 'taken')
    base.lines.unshift({
      id: 'prints',
      ru: 'Вот фотографии с концерта.',
      zh: '把照片交给索尼娅',
      cue: 'фотографии · концерта',
      match: /фотографи|снимки|фото готов/,
    })
  if (p === 'lena' && c.collecting)
    base.lines = base.lines.filter((l) => !['carry', 'refer', 'promise'].includes(l.id))
  if (p === 'lena' && s.cargo === 'offered')
    base.lines.push({
      id: 'refuse',
      ru: 'Простите, у меня сегодня нет времени.',
      zh: '婉拒帮忙',
      cue: 'нет времени',
      match: /не смогу|нет времени|не хочу|не получится/,
    })
  for (const id of merchandise(p)) {
    const item = shopItems[id]
    base.lines.push({
      id: 'buy-' + id,
      ru: 'Дайте, пожалуйста, ' + item.ru + '.',
      zh: item.zh + ' · ' + item.price + ' ₽',
      cue: 'дайте · ' + item.ru,
      match: item.match,
    })
  }
  if (
    isLead(p) &&
    c.bonds[p]?.day &&
    c.bonds[p]!.day < s.day &&
    !(p === 'lena' && s.cargo === 'promise') &&
    !(p === 'sonya' && c.photo === 'invited')
  )
    base.greeting = 'Снова здравствуйте! ' + base.greeting
  return base
}
export function settle(s: State, p: Resident, id: string) {
  const c = cityOf(s)
  if (id.startsWith('buy-')) {
    const key = id.slice(4) as Item
    if (!merchandise(p).includes(key)) throw Error('此处没有这件商品。')
    const item = shopItems[key]
    if (s.money < item.price) return 'Не хватает денег. Хотите посмотреть что-нибудь подешевле?'
    s.money -= item.price
    c.inventory[key] = (c.inventory[key] ?? 0) + 1
    note(s, '购买' + item.zh + '，支付 ' + item.price + ' ₽。')
    return 'Пожалуйста, с вас ' + item.price + ' ₽. Чек в пакете.'
  }
  if (id === 'route') return 'Магазин слева за аркой, восьмой дом в глубине двора.'
  if (id === 'resident') return p === 'petr' ? 'Я здесь проездом.' : 'Часто здесь бываю.'
  if (!isLead(p)) throw Error('路人不能结算任务。')
  switch (id) {
    case 'refuse':
      s.cargo = 'none'
      return 'Ничего страшного, я попрошу кого-нибудь ещё.'
    case 'carry':
      c.collecting = true
      note(s, '去院子西侧拿纸箱，再搬到杂货店柜台。')
      return 'Спасибо! Заберите коробку у арки и принесите её к кассе.'
    case 'interest':
      return 'Правда? А концерты уже снимали? Нам как раз нужен фотограф.'
    case 'shoot':
      c.photo = 'booked'
      note(s, '索尼娅邀请你在咖啡馆拍演出。靠近舞台，按 E 拍照。')
      return 'Отлично! Жду у сцены в кафе. За фотографии заплатим четыреста рублей.'
    case 'prints':
      c.photo = 'paid'
      s.money += 400
      s.xp.culture++
      s.collections.push('咖啡馆演出的底片')
      note(s, '交付演出照片，收入 400 ₽。')
      return 'Какие живые кадры! Спасибо. Вот твои четыреста рублей.'
  }
  const result = resolveLine(s, p, id)
  if (id === 'work') {
    s.journal.at(-1)!.text = '接下本地兼职，继续与' + people[p].zh + '商量细节。'
    return talk(s, p).greeting
  }
  return result
}
export function localAction(s: State, action: string) {
  const c = cityOf(s)
  const near = (spot: keyof typeof places, radius = 2.6) => {
    if (distance(c.position, places[spot]) > radius) throw Error('请再靠近一点。')
  }
  switch (action) {
    case 'door':
      near('door')
      if (!s.key) throw Error('钥匙还在列娜那里。')
      c.homeOpen = true
      return 'Добро пожаловать домой!'
    case 'drop':
      near('luggage')
      if (!c.homeOpen || c.dropped) throw Error('行李已经放好了。')
      c.dropped = true
      note(s, '放下行李，终于有了自己的家。')
      return 'Наконец-то дома.'
    case 'seat':
      near('chair')
      c.seat = !c.seat
      return c.seat ? 'Хорошо здесь посидеть.' : 'Пора идти.'
    case 'pickup':
      near('boxes')
      if (!c.collecting || c.carrying) throw Error('先和列娜说好搬货。')
      c.carrying = true
      return 'Теперь к кассе.'
    case 'unload':
      near('counter', 3)
      if (!c.collecting || !c.carrying || s.cargo === 'done') throw Error('没有要交付的货物。')
      c.carrying = c.collecting = false
      bond(s, 'lena').trust += 2
      return resolveLine(s, 'lena', 'carry')
    case 'shoot':
      near('stage', 4)
      if (c.photo !== 'booked') throw Error('先和索尼娅约好拍摄。')
      c.photo = 'taken'
      note(s, '拍下舞台瞬间，去找索尼娅交照片。')
      return 'Отличный кадр!'
    case 'tram': {
      const nearMain = distance(c.position, places.stop) < 3
      if (!nearMain) near('farStop', 3)
      if (s.money < 55) throw Error('车票需要 55 ₽。')
      s.money -= 55
      s.minute = Math.min(s.minute + 10, 1425)
      c.position = [...(nearMain ? places.farStop : places.stop)]
      note(s, '乘电车，支付 55 ₽。')
      return 'Следующая остановка — ' + (nearMain ? 'Парк.' : 'Метро.')
    }
    case 'locker':
      near('locker')
      return 'Вещи на месте.'
    default:
      throw Error('未知互动。')
  }
}
