import type { City } from '../server/block.ts'
import type { Business } from './business.ts'
export const districts = [
  {
    id: 'yard',
    zh: '老住宅区',
    ru: 'Старый квартал',
    sign: 'ПРОДУКТЫ',
    home: 'Дом № 8',
    color: '#bc7957',
    shop: '#839c8d',
    roof: '#587775',
    icon: 'home',
    blurb: '院门后的杂货店和租来的第一间房。',
  },
  {
    id: 'campus',
    zh: '大学区',
    ru: 'Университет',
    sign: 'РАДИО',
    home: 'Общежитие',
    color: '#c49a72',
    shop: '#b0a485',
    roof: '#777f83',
    icon: 'book',
    blurb: '电台传来试音声，演出正在招募帮手。',
  },
  {
    id: 'market',
    zh: '中央市场',
    ru: 'Центральный рынок',
    sign: 'РЫНОК',
    home: 'Торговые ряды',
    color: '#c99868',
    shop: '#ad795e',
    roof: '#698878',
    icon: 'bag',
    blurb: '在摊位间听单、比价，认识供货商。',
  },
  {
    id: 'depot',
    zh: '车站与仓储区',
    ru: 'Вокзальная',
    sign: 'СКЛАД',
    home: 'Диспетчерская',
    color: '#a58d73',
    shop: '#78949c',
    roof: '#69787c',
    icon: 'truck',
    blurb: '进仓的车要从后门走，先打电话确认。',
  },
  {
    id: 'center',
    zh: '商务中心',
    ru: 'Деловой центр',
    sign: 'АРЕНДА',
    home: 'Деловой дом',
    color: '#ab9f90',
    shop: '#849ca4',
    roof: '#657e84',
    icon: 'case',
    blurb: '在物业办公室谈妥你的第一份商业租约。',
  },
  {
    id: 'river',
    zh: '河岸旧厂区',
    ru: 'Набережная',
    sign: 'ПРИЧАЛ',
    home: 'Старый завод',
    color: '#b16f56',
    shop: '#a9a184',
    roof: '#537a79',
    icon: 'flag',
    blurb: '旧厂房的空铺，等待下一个点亮招牌的人。',
  },
] as const
export type District = (typeof districts)[number]['id']
export const people = {
  lena: {
    zh: '列娜',
    ru: 'Лена',
    role: '社区店主',
    color: '#b15e45',
    bio: '记得每位老客人咖啡里要加几匙糖。',
  },
  timur: {
    zh: '季穆尔',
    ru: 'Тимур',
    role: '配送员',
    color: '#527875',
    bio: '熟悉每条近路，正在为第一辆货车攒钱。',
  },
  sonya: {
    zh: '索尼娅',
    ru: 'Соня',
    role: '电台编辑',
    color: '#877392',
    bio: '想让本地乐队在河岸办一场有报酬的演出。',
  },
  irina: {
    zh: '伊琳娜',
    ru: 'Ирина',
    role: '物业经理',
    color: '#5e718a',
    bio: '喜欢有据可查的账目，也在意邻居的意见。',
  },
} as const
export type Person = keyof typeof people
export const careers = {
  retail: {
    zh: '餐饮与零售',
    shop: '社区咖啡馆',
    gear: '双头咖啡机',
    perk: '一次处理两杯订单',
    collectible: '熟客手写的配方',
    person: 'lena',
    district: 'market',
    levels: ['替班店员', '值班经理', '咖啡馆主理人'],
  },
  delivery: {
    zh: '配送与物流',
    shop: '同城配送站',
    gear: '货运自行车',
    perk: '一次运送两件包裹',
    collectible: '第一张签收单',
    person: 'timur',
    district: 'depot',
    levels: ['单车跑腿', '路线调度员', '配送站主理人'],
  },
  culture: {
    zh: '活动与文化',
    shop: '河岸工作室',
    gear: '便携调音台',
    perk: '同时承接两场试音',
    collectible: '第一场演出的海报',
    person: 'sonya',
    district: 'campus',
    levels: ['活动助手', '演出统筹', '工作室主理人'],
  },
} as const
export type Career = keyof typeof careers
export type Level = 'A2' | 'B1' | 'B2–C1'
export const levels: Level[] = ['A2', 'B1', 'B2–C1']
export const chapters = ['落脚', '有人找你', '合伙', '开门以后']
export const opening = 'Ключи у Лены в магазине. Вход со двора.'
export const landlordZh = '钥匙在列娜的店里，从院子进。'
export const glossary: Record<string, string> = {
  Ключи: '钥匙（复数）',
  'у Лены': '在列娜那里',
  'в магазине': '在店里',
  Вход: '入口',
  'со двора': '从院子一侧',
  смена: '班次',
  аренда: '租赁',
  посылка: '包裹',
}
export type Job = { career: Career; stage: number; day: number }
export interface State {
  version: 1 | 2
  city?: City
  lastPhrase?: {ru:string;zh:string;voice:'lena'|'timur'|'sonya'|'landlord'}
  revision: number
  day: number
  minute: number
  money: number
  district: District
  key: boolean
  contacts: Partial<Record<Person, number>>
  memories: Partial<Record<Person, string[]>>
  cargo: 'none' | 'offered' | 'referred' | 'done' | 'promise'
  promised: number
  cargoDay?: number
  shiftDay?: number
  xp: Record<Career, number>
  gear: Career[]
  lastJob: Partial<Record<Career, number>>
  job: Job | null
  lease: Career | null
  opened: number
  ending: string
  guests: string[]
  collections: string[]
  visits: District[]
  business?: Business
  playtest?: {
    level: Level
    firstQuestion?: { text: string; day: number; npc: Person; district: District }
  }
  journal: { day: number; text: string }[]
  hints: Partial<Record<District, Level>>
  level: Level
  shift: string
  friendDay: number
  metrics: {
    day: number
    scene: string
    kind: string
    level: Level
    assisted: boolean
    intent: string
  }[]
}
export function initial(): State {
  return {
    version: 1,
    revision: 0,
    day: 1,
    minute: 16 * 60 + 40,
    money: 1850,
    district: 'yard',
    key: false,
    contacts: {},
    memories: {},
    cargo: 'none',
    promised: 0,
    xp: { retail: 0, delivery: 0, culture: 0 },
    gear: [],
    lastJob: {},
    job: null,
    lease: null,
    opened: 0,
    ending: '',
    guests: [],
    collections: ['来城时的行李箱'],
    visits: ['yard'],
    journal: [{ day: 1, text: '房东发来了取钥匙的语音。' }],
    hints: {},
    level: 'A2',
    shift: '',
    friendDay: 0,
    metrics: [],
  }
}
export const shipmentPresent = (s: State) => s.cargo !== 'none' || s.day % 2 === 1
export const clock = (m: number) =>
  String(Math.floor(m / 60)).padStart(2, '0') + ':' + String(m % 60).padStart(2, '0')
export const districtOf = (id: District) => districts.find((d) => d.id === id)!
export const chapter = (s: State) =>
  s.lease ? 3 : Math.max(...Object.values(s.xp)) >= 2 ? 2 : s.key && s.day > 1 ? 1 : 0
export function objective(s: State): [string, string] {
  if (!s.key) return ['第一串钥匙', '去院子里的杂货店，找列娜拿到公寓钥匙。']
  if (s.day === 1) return ['院子里的第一晚', '和邻居聊聊，或回到 8 号楼休息。']
  if (s.job) {
    const job = careers[s.job.career]
    return [
      '进行中的委托',
      '到' +
        districtOf(job.district).zh +
        '找' +
        people[job.person].zh +
        '，完成' +
        job.zh +
        '订单。',
    ]
  }
  if (!s.lease && chapter(s) < 2 && Object.values(s.lastJob).includes(s.day))
    return ['明天还有一班', '本职订单已结算。回家休息后可再接一单，或继续探索其他职业。']
  if (!s.lease && chapter(s) < 2)
    return ['有人找你', '找列娜、季穆尔或索尼娅接活。在同一职业完成两次委托。']
  if (!s.lease) return ['河岸的空铺', '带上 600 ₽ 和熟人的引荐，前往商务中心找伊琳娜谈租约。']
  if (!s.ending) return ['开门以后', '次日到河岸找伊琳娜，协商社区活动和包场订单。']
  return ['自己的日子', '回到河岸经营店铺，或继续探望老朋友。']
}
export function wherePerson(s: State, p: Person, minute = s.minute): District {
  if (s.job && careers[s.job.career].person === p) return careers[s.job.career].district
  switch (p) {
    case 'lena':
      return !s.key || minute < 570 || minute >= 930 ? 'yard' : 'market'
    case 'timur':
      return minute >= 900 && minute < 1150 ? 'yard' : 'depot'
    case 'sonya':
      return minute < 960 ? 'campus' : minute < 1150 ? 'yard' : 'river'
    case 'irina':
      return s.lease || minute >= 1120 ? 'river' : 'center'
  }
}
export function localPeople(s: State): Person[] {
  return (Object.keys(people) as Person[]).filter((p) => wherePerson(s, p) === s.district)
}
export const transitMinutes = (s: State) => (s.xp.delivery >= 2 ? 12 : 18)
export const supplyPrice = (s: State) => (s.xp.retail >= 2 ? 100 : 120)
export function achievements(s: State): string[] {
  return [
    ...(s.key ? ['终于到家了'] : []),
    ...(s.cargo === 'done' ? ['街坊搭把手'] : []),
    ...(s.visits.length === 6 ? ['走遍六个街区'] : []),
    ...(Object.values(s.xp).every((v) => v > 0) ? ['三行都熟'] : []),
    ...(s.ending ? ['开门那天'] : []),
  ]
}
export function inbox(s: State): { person: Person; text: string; zh: string } | null {
  if (!s.key || s.day === 1) return null
  if (s.lease)
    return {
      person: 'irina',
      text: s.ending
        ? 'Как идут дела? Соседи снова спрашивали про ваш магазин.'
        : 'Клиент хочет зал на вечер. Давайте встретимся на набережной.',
      zh: s.ending
        ? '开业顺利吗？邻居们又来打听你的店了。'
        : '有客人想包下晚上的场地。我们在河岸见面谈吧。',
    }
  if (s.cargo === 'promise')
    return {
      person: 'lena',
      text: 'Доброе утро! Вы вчера обещали помочь. Заглянете?',
      zh: '早上好！昨天我们说好来帮忙，你什么时候过来？',
    }
  const p: Person =
    (s.contacts.timur ?? 0) > 0 ? 'timur' : (s.contacts.sonya ?? 0) > 0 ? 'sonya' : 'lena'
  const messages = {
    lena: ['У нас сегодня есть смена. Я сразу подумала о вас.', '今天有个空班，我马上想到了你。'],
    timur: ['Есть заказ. Доверю его тебе. Позвонишь?', '我想把这单交给你，方便聊聊吗？'],
    sonya: ['Нужна помощь с концертом. Загляни на радио!', '演出缺个帮手，来电台找我吧！'],
  }
  return { person: p, text: messages[p][0], zh: messages[p][1] }
}
export const timeOf = (s: State) =>
  s.minute < 720 ? '清晨' : s.minute < 1020 ? '午后' : s.minute < 1140 ? '傍晚' : '夜间'
export const assist = (s: State) => s.hints[s.district] ?? s.level
export const rank = (s: State, c: Career) =>
  careers[c].levels[s.lease === c ? 2 : s.xp[c] >= 2 ? 1 : 0]
