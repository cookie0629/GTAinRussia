import type { City } from '../server/block.ts'

export const people = {
  lena: { zh: '列娜' },
  timur: { zh: '季穆尔' },
  sonya: { zh: '索尼娅' },
} as const
export type Person = keyof typeof people
export const careers = {
  retail: { person: 'lena', zh: '餐饮与零售', gear: '双头咖啡机', collectible: '熟客手写的配方' },
  delivery: { person: 'timur', zh: '配送与物流', gear: '货运自行车', collectible: '第一张签收单' },
  culture: { person: 'sonya', zh: '活动与文化', gear: '便携调音台', collectible: '第一场演出的海报' },
} as const
export type Career = keyof typeof careers
export const levels = ['A2', 'B1', 'B2', 'C1'] as const
export type Level = (typeof levels)[number]
export const opening = 'Ключи у Лены в магазине. Вход со двора.'

export type Job = { career: Career; stage: number; day: number }
export interface State {
  version: 2
  city?: City
  lastPhrase?: { ru: string; zh: string; voice: Person | 'landlord' }
  revision: number
  day: number
  minute: number
  money: number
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
  collections: string[]
  journal: { day: number; text: string }[]
  shift: string
  friendDay: number
}
export function initial(): State {
  return {
    version: 2,
    revision: 0,
    day: 1,
    minute: 16 * 60 + 40,
    money: 1850,
    key: false,
    contacts: {},
    memories: {},
    cargo: 'none',
    promised: 0,
    xp: { retail: 0, delivery: 0, culture: 0 },
    gear: [],
    lastJob: {},
    job: null,
    collections: ['来城时的行李箱'],
    journal: [{ day: 1, text: '房东发来了取钥匙的语音。' }],
    shift: '',
    friendDay: 0,
  }
}
export const shipmentPresent = (s: State) => s.cargo !== 'none' || s.day % 2 === 1
export const clock = (m: number) =>
  String(Math.floor(m / 60)).padStart(2, '0') + ':' + String(m % 60).padStart(2, '0')
