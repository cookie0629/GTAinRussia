import type { District, Person, State } from './world.ts'
export const backrooms: Record<
  District,
  { zh: string; ru: string; host: Person; object: string; description: string }
> = {
  yard: {
    zh: '杂货店后间',
    ru: 'Подсобка',
    host: 'lena',
    object: '列娜妹妹的茶叶罐',
    description: 'Здесь я завариваю чай, когда магазин затихает. Эта банка от сестры.',
  },
  campus: {
    zh: '电台录音间',
    ru: 'Радиорубка',
    host: 'sonya',
    object: '校园电台歌单',
    description: 'Эти песни мы поставили в эфир в ночь перед первым концертом.',
  },
  market: {
    zh: '供应商样品间',
    ru: 'Склад образцов',
    host: 'lena',
    object: '供货商名片',
    description: 'Вот номер поставщика. Скажите, что вы от меня.',
  },
  depot: {
    zh: '配送调度室',
    ru: 'Диспетчерская',
    host: 'timur',
    object: '季穆尔的手绘路线图',
    description: 'Красным я отметил закрытые дворы. С этой картой ты точно не заблудишься.',
  },
  center: {
    zh: '签约会议室',
    ru: 'Переговорная',
    host: 'irina',
    object: '第一家店的平面图',
    description: 'Окна выходят на реку. Сохраните план, он пригодится при ремонте.',
  },
  river: {
    zh: '河岸后台',
    ru: 'За кулисами',
    host: 'sonya',
    object: '后台通行证',
    description: 'Здесь мы ждём выхода на сцену. Сегодня вы тоже в списке.',
  },
}
export function invited(s: State) {
  const room = backrooms[s.district]
  return s.district === 'center'
    ? !!s.lease
    : (s.contacts[room.host] ?? 0) >= 2 || (s.lease !== null && s.district === 'river')
}
