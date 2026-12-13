import { careers, type State } from './world.ts'
export const operations = {
  retail: {
    supply: '进货',
    stock: '咖啡豆与牛奶',
    worker: '排第二位店员',
    premium: '精品咖啡',
    regular: '街坊价',
    service: '客单',
  },
  delivery: {
    supply: '备配送物料',
    stock: '运单与包装',
    worker: '培训并安排骑手',
    premium: '加急件',
    regular: '普通件',
    service: '包裹',
  },
  culture: {
    supply: '备舞台耗材',
    stock: '灯光与演出耗材',
    worker: '聘请现场统筹',
    premium: '专场票',
    regular: '社区票',
    service: '场次',
  },
} as const
export interface Business {
  stock: number
  price: 'regular' | 'premium'
  team: boolean
  lastDay: number
  partner: string
}
export function shopQuote(s: State) {
  const shop = s.business
  if (!s.lease || !shop) return null
  const capacity = 2 + Number(s.gear.includes(s.lease)) * 2 + Number(shop.team) * 2
  const demand =
    Number(s.xp.culture >= 2) +
    (shop.price === 'premium' ? 2 : 4) +
    Math.min(2, Math.floor(s.xp[s.lease] / 3))
  const units = Math.min(shop.stock, capacity, demand)
  const gross = units * (shop.price === 'premium' ? 190 : 125),
    wages = shop.team ? 95 : 0
  return { units, capacity, demand, gross, wages, net: gross - wages, title: careers[s.lease].shop }
}
