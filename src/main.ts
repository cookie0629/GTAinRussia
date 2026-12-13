import './style.css'
import {
  assist,
  careers,
  inbox,
  wherePerson,
  transitMinutes,
  supplyPrice,
  achievements,
  chapter,
  chapters,
  clock,
  districtOf,
  districts,
  glossary,
  landlordZh,
  levels,
  localPeople,
  objective,
  opening,
  people,
  rank,
  type Career,
  type Level,
  type Person,
  type State,
} from './world.ts'
import { backrooms, invited } from './rooms.ts'
import { paintInterior } from './interior.ts'
import { shopQuote, operations } from './business.ts'
import { conversation } from './dialogue.ts'
import { icon } from './icons.ts'
import { portrait } from './art.ts'
import { Street, mountWorld, type Place } from './scene.ts'
import { ambience, recognizer, speak } from './sound.ts'
import type { Action } from '../server/game.ts'

const el = <T extends HTMLElement = HTMLElement>(id: string) => document.getElementById(id) as T
const esc = (v: unknown) =>
  String(v).replace(
    /[&<>"']/g,
    (ch) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' })[ch]!,
  )
const btn = (id: string, body: string, cls = 'ui-button') =>
  '<button type="button" data-act="' + esc(id) + '" class="' + cls + '">' + body + '</button>'
const avatars = Object.fromEntries(
  [...Object.keys(people), 'landlord'].map((p) => [p, portrait(p as Person | 'landlord')]),
)
const face = (p: string, cls = 'avatar') =>
  '<img class="' + cls + '" src="' + avatars[p] + '" alt="">'
const modal = el<HTMLDialogElement>('modal'),
  street = new Street(),
  audio = new Audio('/audio/landlord.wav')
let s: State,
  view = '',
  tab = 'journal',
  speaker: Person = 'lena',
  chat: { who: string; text: string }[] = [],
  draft = '',
  openHints = false,
  showTranslation = false,
  busy = false,
  ambientOn = false,
  speed = 0.93,
  toastTimer = 0,
  listen = recognizer(),
  recording = false,
  wordHelp = '',
  localWord = '',
  voiceIssue = '',
  chatAssisted = false,
  cloze = false,
  usedSample = ''
const tabDefs = [
  ['street', 'walk', '街区漫游'],
  ['map', 'map', '城市地图'],
  ['journal', 'book', '生活手账'],
  ['people', 'users', '人物关系'],
]
const tips: Record<Level, string> = {
  A2: '完整俄语示例 · 中文意图与点词释义',
  B1: '关键词与句首提示 · 自主组织句子',
  'B2–C1': '自由表达 · 按需展开提示',
}
const levelOpts = () =>
  levels
    .map((n) => '<option ' + (assist(s) === n ? 'selected' : '') + '>' + n + '</option>')
    .join('')
const nav = () => {
  el('nav').innerHTML = tabDefs
    .map(
      ([k, i, n]) =>
        '<button class="nav-item" data-act="nav:' +
        k +
        '" aria-label="' +
        n +
        '" ' +
        (view === k || (k === 'street' && !['map', 'journal', 'people'].includes(view))
          ? 'aria-current="page"'
          : '') +
        '>' +
        icon(i, 17) +
        n +
        '</button>',
    )
    .join('')
}
const toast = (m: string) => {
  const t = el('toast')
  t.textContent = m
  t.classList.add('on')
  clearTimeout(toastTimer)
  toastTimer = window.setTimeout(() => t.classList.remove('on'), 3400)
}
function headerIcons() {
  document
    .querySelectorAll<HTMLElement>('[data-icon]')
    .forEach((x) => (x.innerHTML = icon(x.dataset.icon!)))
}
function updateAudio() {
  el('ambience').innerHTML = icon(ambientOn ? 'sound' : 'mute', 16) + '环境音'
  el('ambience').setAttribute('aria-pressed', String(ambientOn))
  el('ambience').title = ambientOn ? '关闭街区环境音' : '开启街区环境音'
}
function locationLabel(id: Place) {
  return Object.hasOwn(people, id)
    ? '和' + people[id as Person].zh + '交谈'
    : id === 'bus'
      ? '查看公交线路'
      : id === 'home'
        ? '进入公寓'
        : '查看服务台'
}
street.busy = () => modal.open || busy
street.moved = (id) => {
  const b = el<HTMLButtonElement>('explore')
  b.disabled = !id
  b.innerHTML = id ? '<b>E</b> ' + locationLabel(id) : '<i class="pulse"></i> 自由探索'
}
street.interact = (id) => {
  if (busy) return
  if (Object.hasOwn(people, id)) openChat(id as Person)
  else if (id === 'home') open('home')
  else if (id === 'bus') open('map')
  else open('counter')
}
const waves = [
  5, 10, 6, 14, 18, 9, 16, 21, 11, 8, 14, 19, 10, 6, 15, 20, 12, 17, 9, 6, 13, 19, 11, 8, 17, 12, 6,
  9, 15, 7, 11, 5,
]
function messageCard() {
  const mail = inbox(s)
  if (mail) {
    el('message').innerHTML =
      '<div class="top"><span class="cap">' +
      icon('chat') +
      '邻里来信</span><span class="ru-label">ПОЧТА</span></div><div class="sender">' +
      face(mail.person) +
      '<div><b>' +
      people[mail.person].zh +
      ' · ' +
      people[mail.person].ru +
      '</b><small>第 ' +
      s.day +
      ' 天</small></div></div><div class="quote" lang="ru">«' +
      esc(mail.text) +
      '»</div>' +
      btn('translation', showTranslation ? '收起译文' : '查看译文', 'link') +
      (showTranslation ? '<p>' + mail.zh + '</p>' : '') +
      '<div class="hint-row">' +
      btn('find:' + mail.person, '去找' + people[mail.person].zh + ' ' + icon('arrow', 13)) +
      btn('landlord-audio', '重听房东原留言') +
      '</div>'
    return
  }
  const quoting = Object.keys(glossary).filter((w) => opening.includes(w))
  let quote = esc(opening)
  for (const w of quoting) quote = quote.replace(w, btn('word:' + w, esc(w), 'word'))
  el('message').innerHTML =
    '<div class="top"><span class="cap">' +
    icon('headphones') +
    '语音留言</span><span class="ru-label">ПОЧТА</span></div><div class="sender">' +
    face('landlord') +
    '<div><b>房东 · Виктор</b><small>抵达时收到</small></div></div><button class="voice ' +
    (!audio.paused ? 'active' : '') +
    '" data-act="play" aria-label="' +
    (!audio.paused ? '暂停房东语音' : '播放房东语音') +
    '"><span>' +
    icon(!audio.paused ? 'pause' : 'play') +
    '</span><span class="wave">' +
    waves
      .map((n) => '<i style="height:' + n + 'px;animation-delay:' + n / 16 + 's"></i>')
      .join('') +
    '</span><time>0:' +
    String(Math.round(audio.duration || 4)).padStart(2, '0') +
    '</time></button><div class="quote" lang="ru">«' +
    quote +
    '»</div>' +
    btn('translation', showTranslation ? '收起译文' : '查看译文', 'link') +
    (showTranslation ? '<p>' + landlordZh + '</p>' : '') +
    (localWord ? '<p>' + esc(localWord) + ' · ' + esc(glossary[localWord]) + '</p>' : '')
}
function render() {
  nav()
  const d = districtOf(s.district),
    [goal, desc] = objective(s),
    n = chapter(s)
  el('stats').innerHTML =
    '<span class="stat">' +
    icon('sun') +
    '第 ' +
    String(s.day).padStart(2, '0') +
    ' 天<i class="divider"></i><b>' +
    clock(s.minute) +
    '</b></span><span class="stat money">' +
    icon('wallet') +
    '<b>' +
    s.money.toLocaleString('ru-RU') +
    ' ₽</b></span>'
  el('d-zh').textContent = d.zh
  el('d-ru').textContent = d.ru
  el('story').innerHTML =
    '<span class="cap">' +
    icon('flag') +
    '主线故事</span><span class="chapter-count">ГЛ. 0' +
    (n + 1) +
    '</span><span class="task-art">' +
    icon(n === 0 ? 'key' : n === 3 ? 'home' : 'case') +
    '</span><div class="chapter-line">第 ' +
    ['一', '二', '三', '四'][n] +
    ' 章 · ' +
    chapters[n] +
    '</div><h2>' +
    goal +
    '</h2><p>' +
    desc +
    '</p>' +
    btn('track', '<span>' + icon('target') + '前往目标</span>' + icon('arrow'), 'task-btn')
  messageCard()
  el('language').innerHTML =
    '<button class="top" data-act="level"><span class="cap">' +
    icon('language') +
    '俄语辅助</span><span class="level-pill">' +
    assist(s) +
    '</span>' +
    icon('chev') +
    '</button><p>' +
    tips[assist(s)] +
    '</p>'
  el('nearby').innerHTML =
    localPeople(s)
      .map((p) =>
        btn(
          'go:' + p,
          face(p) +
            '<span><b>' +
            people[p].zh +
            '</b><small>' +
            people[p].role +
            '</small></span>' +
            icon('chev'),
          'neighbor',
        ),
      )
      .join('') || '<p class="muted">附近的街坊出门了，可在人物关系里查看他们现在的位置。</p>'
  el('save-state').textContent = '进度已保存'
  street.setState(s)
}
async function loadGame() {
  try {
    const r = await fetch('/api/state', { cache: 'no-store' })
    if (!r.ok) throw Error()
    s = (await r.json()).state
    render()
    street.moved(street.activeWorld ? street.nearest() : null)
  } catch {
    el('save-state').textContent = '读档失败'
    el('story').innerHTML =
      '<h2>暂时无法读档</h2><p>检查与游戏服务器的连接后重试。</p>' +
      btn('retry', '重新连接', 'ui-button primary')
  }
}
async function action(a: Action): Promise<string | null> {
  if (busy) return null
  busy = true
  el('save-state').textContent = '正在保存'
  el('modal-inner').classList.add('pending')
  try {
    const r = await fetch('/api/action', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ revision: s.revision, action: a }),
    })
    const data = await r.json()
    if (!r.ok) {
      if (data.state) {
        s = data.state
        render()
        closeView()
      }
      throw Error(data.error || '操作未完成，请重试。')
    }
    s = data.state
    render()
    return data.reply
  } catch (e) {
    toast(e instanceof TypeError ? '连接中断，重新读档后可继续。' : (e as Error).message)
    el('save-state').textContent = '请确认进度'
    await loadGame()
    return null
  } finally {
    busy = false
    el('modal-inner').classList.remove('pending')
  }
}
function stopMic() {
  if (recording) {
    listen?.abort()
    recording = false
  }
}
function closeView() {
  if (modal.open) {
    modal.close()
  }
  view = ''
  stopMic()
  nav()
}
function open(k: string) {
  if (busy) return
  stopMic()
  view = k
  wordHelp = ''
  if (!modal.open) modal.showModal()
  drawModal()
  nav()
}
function openChat(p: Person) {
  const turn = conversation(s, p)
  speaker = p
  chat = [{ who: people[p].zh, text: turn.greeting }]
  draft = ''
  openHints = assist(s) !== 'B2–C1'
  chatAssisted = false
  usedSample = ''
  cloze = false
  voiceIssue = ''
  open('chat')
}
function frame(title: string, body: string) {
  el('modal-inner').innerHTML =
    '<div class="modal-top"><h2>' +
    title +
    '</h2>' +
    btn('close', icon('close'), 'square') +
    '</div><div class="modal-body">' +
    body +
    '</div>'
  const close = el('modal-inner').querySelector<HTMLButtonElement>('[data-act="close"]')
  close?.setAttribute('aria-label', '关闭窗口')
}
function perLevel(global: boolean) {
  return (
    '<div class="level-options">' +
    levels
      .map((l) =>
        btn(
          'setlevel:' + (global ? 'global' : 'local') + ':' + l,
          '<b>' +
            l +
            '</b><span>' +
            tips[l] +
            '</span>' +
            ((global ? s.level : assist(s)) === l ? icon('check') : ''),
          'ui-button',
        ),
      )
      .join('') +
    '</div>'
  )
}
function drawModal() {
  if (!view) return
  if (view === 'map') {
    frame(
      '城市地图',
      '<div class="eyeline">Светлоград · 公交线路</div><div class="places">' +
        districts
          .map(
            (d, i) =>
              '<button class="district-card ' +
              (d.id === s.district ? 'in' : '') +
              '" data-act="travel:' +
              d.id +
              '"><span class="district-icon" style="color:' +
              d.roof +
              '">' +
              icon(d.icon, 20) +
              '</span><span class="chip">' +
              (d.id === s.district ? '当前位置' : s.visits.includes(d.id) ? '已到访' : '可前往') +
              '</span><b>' +
              d.zh +
              '</b><small>0' +
              (i + 1) +
              ' · ' +
              d.ru +
              '</small><p>' +
              d.blurb +
              '</p></button>',
          )
          .join('') +
        '</div><p class="foot-note">点击街区乘公交前往 · 市内通票已包含车费，本程 ' +
        transitMinutes(s) +
        ' 分钟。</p>',
    )
  } else if (view === 'people') {
    frame(
      '人物关系',
      '<div class="relations">' +
        (Object.keys(people) as Person[])
          .map(
            (p) =>
              '<article class="item-card">' +
              face(p) +
              '<h3>' +
              people[p].zh +
              ' · ' +
              people[p].ru +
              '</h3><p>' +
              people[p].bio +
              '</p><p>' +
              ((s.contacts[p] ?? -1) < 0
                ? '尚未结识'
                : (s.contacts[p] ?? 0) >= 2
                  ? '互相信任'
                  : '已经认识') +
              ' · ' +
              people[p].role +
              '</p>' +
              (s.memories[p] || []).map((m) => '<p>“' + esc(m) + '”</p>').join('') +
              (localPeople(s).includes(p)
                ? btn('go:' + p, '去找对方 ' + icon('arrow', 14))
                : btn('find:' + p, '去' + districtOf(wherePerson(s, p)).zh + '找对方')) +
              '</article>',
          )
          .join('') +
        '</div>',
    )
  } else if (view === 'journal') {
    const tabs = [
      ['journal', '经历'],
      ['career', '职业'],
      ['items', '收藏'],
    ]
      .map(([k, n]) => btn('tab:' + k, n, 'tab ' + (tab === k ? 'active' : '')))
      .join('')
    let body = ''
    if (tab === 'journal') {
      body =
        (s.job
          ? '<div class="item-card"><b>进行中的委托 · ' +
            careers[s.job.career].zh +
            '</b><p>前往' +
            districtOf(careers[s.job.career].district).zh +
            '，与' +
            people[careers[s.job.career].person].zh +
            '交谈。</p></div>'
          : '') +
        [...s.journal]
          .reverse()
          .map(
            (j) =>
              '<div class="log-item"><small>DAY ' +
              String(j.day).padStart(2, '0') +
              '</small><p>' +
              esc(j.text) +
              '</p></div>',
          )
          .join('')
    }
    if (tab === 'career') {
      body = (Object.keys(careers) as Career[])
        .map(
          (c) =>
            '<div class="row-line"><div><b>' +
            careers[c].zh +
            '</b><p>' +
            rank(s, c) +
            ' · ' +
            s.xp[c] +
            ' 份已完成订单</p><p>专长 · ' +
            {
              retail: '采购议价，补货减免 20 ₽',
              delivery: '熟悉近路，公交行程缩短 6 分钟',
              culture: '社区号召力，每日需求增加一单',
            }[c] +
            '（' +
            (s.xp[c] >= 2 ? '已获得' : '两单后获得') +
            '）</p><small>' +
            careers[c].gear +
            ' · ' +
            (s.gear.includes(c) ? careers[c].perk : '首单后可花 650 ₽ 购置') +
            '</small></div>' +
            icon('case') +
            '</div>',
        )
        .join('')
    }
    if (tab === 'items')
      body =
        '<h3>城市成就 · ' +
        achievements(s).length +
        ' / 5</h3><p>' +
        esc(achievements(s).join(' · ') || '从拿到第一串钥匙开始。') +
        '</p><h3>我的收藏</h3><div class="cards">' +
        s.collections
          .map((item) => '<div class="item-card">' + icon('gift') + ' ' + esc(item) + '</div>')
          .join('') +
        '</div>'
    frame('生活手账', '<div class="tabs">' + tabs + '</div>' + body)
  } else if (view === 'settings') {
    frame(
      '游戏设置',
      '<h3>默认俄语辅助</h3><p>选择默认档位会同步更新各街区的辅助设置。</p>' +
        perLevel(true) +
        '<h3>朗读语速</h3><label>播放速度 <select id="speed">' +
        [0.75, 0.93, 1.1]
          .map(
            (v, i) =>
              '<option value="' +
              v +
              '" ' +
              (speed === v ? 'selected' : '') +
              '>' +
              ['慢速', '自然', '稍快'][i] +
              '</option>',
          )
          .join('') +
        '</select></label><h3>游戏存档</h3><p>进度随操作自动保存到当前浏览器对应的服务器存档。</p>'+btn('desktop-save','导出《俄区生活》Windows 存档')+'<h3>试玩观察</h3><p>开启后，记录首次主动追问的俄语原文、场景与辅助档位，用于本次试玩复盘。</p>' +
        btn(
          'study:' + (s.playtest ? 'stop' : 'start'),
          s.playtest ? '停止并清除追问记录' : '开启试玩观察',
        ) +
        (s.playtest ? btn('export', '导出本次试玩记录') : ' '),
    )
  } else if (view === 'level') {
    frame(
      '街区俄语辅助',
      '<div class="eyeline">' + districtOf(s.district).ru + '</div>' + perLevel(false),
    )
  } else if (view === 'home') {
    frame(
      '8 号楼 · 公寓',
      '<div class="eyeline">Дом № 8</div><p>' +
        (s.key
          ? '把行李放下，明早 08:20 醒来。当天生活费 90 ₽，余额不足时仍能休息。'
          : '院门锁着。房东说钥匙放在列娜的店里。') +
        '</p>' +
        btn(
          s.key ? 'rest' : 'go:lena',
          s.key ? icon('moon') + ' 休息到明早' : icon('pin') + ' 去找列娜',
          'ui-button primary',
        ),
    )
  } else if (view === 'counter' && s.district === 'river' && s.lease && s.business) {
    const op = operations[s.lease],
      q = shopQuote(s)!,
      shop = s.business
    const partner = people[shop.partner as Person]
    frame(
      careers[s.lease].shop,
      '<div class="eyeline">Набережная · 合伙人 ' +
        partner.zh +
        '</div><div class="row-line"><div><b>' +
        op.stock +
        ' · ' +
        shop.stock +
        ' 份</b><p>每次补给四份，花费 ' +
        supplyPrice(s) +
        ' ₽。</p></div>' +
        btn('shop:stock', op.supply) +
        '</div><div class="row-line"><b>报价</b><div class="tabs">' +
        (['regular', 'premium'] as const)
          .map((k) => btn('shop:' + k, op[k], 'tab ' + (shop.price === k ? 'active' : '')))
          .join('') +
        '</div></div><div class="row-line"><div><b>今天的人手</b><p>多两单容量，当天营业时付薪 95 ₽。</p></div>' +
        btn('shop:' + (shop.team ? 'solo' : 'team'), shop.team ? '改为独自经营' : op.worker) +
        '</div><p>预计受理 ' +
        q.units +
        ' 单，净收入 ' +
        q.net +
        ' ₽。由物料、需求和接待能力共同决定。</p>' +
        btn('go:irina', '和伊琳娜商量营业 ' + icon('arrow'), 'ui-button primary'),
    )
  } else if (view === 'counter') {
    const p = localPeople(s)[0]
    frame(
      '街区服务台',
      '<div class="eyeline">' +
        districtOf(s.district).sign +
        '</div><p>' +
        districtOf(s.district).blurb +
        '</p>' +
        (p
          ? btn('go:' + p, '去找' + people[p].zh + ' ' + icon('arrow'))
          : btn('nav:people', '查看街坊的日程')),
    )
  } else if (view === 'private') {
    const room = backrooms[s.district]
    frame(
      room.zh,
      '<div class="eyeline">' +
        room.ru +
        '</div><div class="bubble"><small>' +
        people[room.host].zh +
        '</small><p lang="ru">' +
        room.description +
        '</p></div><p>' +
        icon('gift', 14) +
        ' 已收进生活手账：' +
        room.object +
        '</p>',
    )
  } else if (view === 'chat') drawChat()
  if (['home', 'private', 'counter'].includes(view)) {
    const body = el('modal-inner').querySelector('.modal-body')!,
      picture = document.createElement('canvas')
    picture.className = 'room-art'
    picture.setAttribute('role', 'img')
    picture.setAttribute(
      'aria-label',
      view === 'home' ? '8 号楼的公寓' : districtOf(s.district).zh + '的室内陈设',
    )
    body.prepend(picture)
    paintInterior(picture, view === 'home' ? 'home' : s.district)
    if (view === 'counter') {
      const room = backrooms[s.district]
      body.insertAdjacentHTML(
        'beforeend',
        '<h3>' +
          room.zh +
          '</h3>' +
          (invited(s)
            ? btn('visit', icon('key') + ' 接受邀请，进去看看')
            : '<p>' +
              (s.district === 'center'
                ? '签订租约后可进入会议室。'
                : '获得' + people[room.host].zh + '的信任后可进入。') +
              '</p>'),
      )
    }
  }
}
function drawChat() {
  const convo = conversation(s, speaker),
    lvl = assist(s),
    a2 = lvl === 'A2',
    hints = openHints
  const log = chat
    .map(
      (m, i) =>
        '<div class="bubble ' +
        (m.who === '你' ? 'user' : '') +
        '">' +
        btn('speak:' + i, icon('sound', 14), 'square') +
        '<small>' +
        esc(m.who) +
        '</small><p lang="ru">' +
        esc(m.text) +
        '</p></div>',
    )
    .join('')
  const choices = hints
    ? '<div class="options">' +
      convo.lines
        .map((l) =>
          btn(
            (a2 ? 'sample:' : 'cue:') + l.id,
            '<strong lang="ru">' +
              esc(a2 ? (cloze ? l.ru.replace(/[^ ]+[.!?]?$/, '_____') : l.ru) : l.cue) +
              '</strong><small>' +
              esc(l.zh) +
              '</small>',
            'line-choice',
          ),
        )
        .join('') +
      '</div>'
    : ''
  frame(
    '街头对话',
    '<div class="dialog-head">' +
      face(speaker) +
      '<div><b>' +
      people[speaker].zh +
      '</b> <small>' +
      people[speaker].ru +
      '</small><p>' +
      people[speaker].role +
      '</p></div></div><div class="chatlog" id="chatlog" aria-live="polite">' +
      log +
      '</div><div class="chat-tools"><button data-act="hints">' +
      (hints ? '收起表达提示' : lvl === 'B1' ? '查看关键词' : '表达提示') +
      '</button><label>辅助 <select id="chat-level">' +
      levelOpts() +
      '</select></label></div>' +
      (a2 && hints ? btn('cloze', cloze ? '显示完整台词' : '练习补全短句', 'link') : '') +
      choices +
      (wordHelp ? '<p>' + esc(wordHelp) + '</p>' : '') +
      '<form id="chat-form"><div class="input-row"><button type="button" data-act="mic" aria-label="俄语语音输入" class="' +
      (recording ? 'recording' : '') +
      '">' +
      icon('mic') +
      '</button><textarea id="draft" rows="1" maxlength="600" lang="ru" placeholder="用俄语回应…" aria-label="俄语回应">' +
      esc(draft) +
      '</textarea><button class="primary" aria-label="发送俄语回应">' +
      icon('send') +
      '</button></div></form><p class="foot-note" id="voice-info">' +
      esc(
        voiceIssue ||
          (recording
            ? '正在听俄语，转写完成后可编辑发送。'
            : hints && a2
              ? '点选台词可编辑，回车发送。'
              : '回车发送 · 麦克风转写后可以修改。'),
      ) +
      '</p>',
  )
  const logEl = el('chatlog')
  logEl.scrollTop = logEl.scrollHeight
}
function startMic() {
  if (recording) {
    stopMic()
    drawChat()
    return
  }
  listen ??= recognizer()
  if (!listen) {
    voiceIssue = '此浏览器未提供语音识别。可用 Chrome 或 Edge 开启麦克风，也可继续打字。'
    drawChat()
    return
  }
  voiceIssue = ''
  listen.lang = 'ru-RU'
  listen.interimResults = false
  listen.continuous = false
  listen.onresult = (e) => {
    if (view !== 'chat') return
    draft = (draft + ' ' + e.results[0][0].transcript).trim()
    voiceIssue = '已转写，可以修改后发送。'
  }
  listen.onerror = (e) => {
    voiceIssue =
      e.error === 'not-allowed'
        ? '麦克风权限未开启，可在浏览器中授权。'
        : '本次语音未识别，可重试或继续打字。'
  }
  listen.onend = () => {
    recording = false
    if (view === 'chat') {
      drawChat()
      el('draft').focus()
    }
  }
  try {
    listen.start()
    recording = true
    drawChat()
  } catch {
    recording = false
    voiceIssue = '麦克风暂时不可用，可继续打字。'
    drawChat()
  }
}
async function send() {
  const text = draft.trim()
  if (!text || busy) return
  stopMic()
  const picked = conversation(s, speaker).lines.find((l) => l.ru === text)
  const isExample = picked && usedSample === picked.id
  const reply = await action({
    type: 'say',
    person: speaker,
    ...(isExample ? { choice: picked.id } : { text }),
    assisted: chatAssisted,
  })
  if (reply && view === 'chat') {
    chat.push({ who: '你', text }, { who: people[speaker].zh, text: reply })
    draft = ''
    chatAssisted = false
    usedSample = ''
    if (!localPeople(s).includes(speaker)) {
      frame(
        '街头对话',
        '<div class="bubble"><small>' +
          people[speaker].zh +
          '</small><p lang="ru">' +
          esc(reply) +
          '</p></div><p>接下来可在' +
          districtOf(wherePerson(s, speaker)).zh +
          '找到对方。</p>' +
          btn('find:' + speaker, '前往会合 ' + icon('arrow')),
      )
    } else {
      drawChat()
      el('draft').focus()
    }
  }
}
async function track() {
  if (!s.key) {
    await dispatch('find:lena')
    return
  }
  const nextShift = !s.job && chapter(s) < 2 && Object.values(s.lastJob).includes(s.day)
  if (s.day === 1 || nextShift || (s.lease && !s.ending && s.day === s.opened)) {
    if (s.district !== 'yard') await action({ type: 'travel', target: 'yard' })
    street.go('home')
    return
  }
  if (s.job) {
    const c = careers[s.job.career]
    if (s.district !== c.district) await action({ type: 'travel', target: c.district })
    street.go(c.person)
    return
  }
  if (chapter(s) <= 1) {
    const mail = inbox(s)
    if (mail) await dispatch('find:' + mail.person)
    else open('map')
    return
  }
  if (s.ending) {
    if (s.district !== 'river') await action({ type: 'travel', target: 'river' })
    street.go('counter')
    return
  }
  if (!s.lease && wherePerson(s, 'irina') !== 'center') {
    toast('物业办公室已下班，明早再来。')
    if (s.district !== 'yard') await action({ type: 'travel', target: 'yard' })
    street.go('home')
    return
  }
  await dispatch('find:irina')
}
async function dispatch(k: string) {
  if (k === 'retry') {
    await loadGame()
    return
  }
  if (!s || busy) return
  if (k.startsWith('nav:')) {
    const v = k.slice(4)
    if (v === 'street') closeView()
    else open(v)
    return
  }
  if (k === 'close') {
    closeView()
    return
  }
  if (k === 'translation') {
    showTranslation = !showTranslation
    messageCard()
    return
  }
  if (k.startsWith('word:')) {
    localWord = k.slice(5)
    messageCard()
    return
  }
  if (k === 'play') {
    if (audio.paused) {
      audio.playbackRate = speed
      try {
        await audio.play()
      } catch {
        toast('语音播放失败，请重试。')
      }
    } else audio.pause()
    return
  }
  if (k === 'track') {
    await track()
    return
  }
  if (k === 'landlord-audio') {
    audio.currentTime = 0
    audio.playbackRate = speed
    try {
      await audio.play()
    } catch {
      toast('语音播放失败，请重试。')
    }
    return
  }
  if (k.startsWith('find:')) {
    const p = k.slice(5) as Person
    closeView()
    if (!localPeople(s).includes(p)) {
      const d = wherePerson(s, p, Math.min(1425, s.minute + transitMinutes(s)))
      if (!(await action({ type: 'travel', target: d }))) return
    }
    street.go(p)
    return
  }
  if (k.startsWith('shop:')) {
    if (await action({ type: 'shop', target: k.slice(5) })) drawModal()
    return
  }
  if (k.startsWith('study:')) {
    if (await action({ type: 'playtest', target: k.slice(6) })) drawModal()
    return
  }
  if (k === 'desktop-save') {
    const file = URL.createObjectURL(new Blob([JSON.stringify(s)], { type: 'application/json' }))
    const download = document.createElement('a')
    download.href = file
    download.download = 'import.json'
    download.click()
    setTimeout(() => URL.revokeObjectURL(file), 1000)
    return
  }
  if (k === 'export') {
    const blob = new Blob(
      [JSON.stringify({ study: s.playtest, turns: s.metrics, journal: s.journal }, null, 2)],
      { type: 'application/json' },
    )
    const url = URL.createObjectURL(blob),
      link = document.createElement('a')
    link.href = url
    link.download = 'svoi-playtest-day-' + s.day + '.json'
    link.click()
    setTimeout(() => URL.revokeObjectURL(url), 1000)
    return
  }
  if (k === 'visit') {
    if (await action({ type: 'visit' })) open('private')
    return
  }
  if (k === 'cloze') {
    cloze = !cloze
    drawChat()
    return
  }
  if (k.startsWith('go:')) {
    closeView()
    street.go(k.slice(3) as Place)
    return
  }
  if (k.startsWith('travel:')) {
    const id = k.slice(7)
    if (id !== s.district) {
      const r = await action({ type: 'travel', target: id })
      if (!r) return
      toast(r)
    }
    closeView()
    return
  }
  if (k === 'rest') {
    const reply = await action({ type: 'rest' })
    if (reply) {
      closeView()
      toast(reply)
    }
    return
  }
  if (k.startsWith('tab:')) {
    tab = k.slice(4)
    drawModal()
    return
  }
  if (k.startsWith('setlevel:')) {
    const [, scope, lv] = k.split(':')
    if (await action({ type: 'level', target: lv, global: scope === 'global' })) {
      drawModal()
      toast('语言辅助已更新。')
    }
    return
  }
  if (k === 'hints') {
    openHints = !openHints
    chatAssisted ||= openHints
    drawChat()
    return
  }
  if (k.startsWith('sample:') || k.startsWith('cue:')) {
    const l = conversation(s, speaker).lines.find((v) => v.id === k.split(':')[1])
    if (l) {
      chatAssisted = true
      if (k.startsWith('sample:')) {
        usedSample = cloze ? '' : l.id
        draft = cloze ? l.ru.replace(/[^ ]+[.!?]?$/, '') : l.ru
        wordHelp = cloze ? l.cue + ' · ' + l.zh : ''
      } else {
        draft = l.ru.split(' ').slice(0, 2).join(' ') + ' '
        wordHelp = l.cue + ' · ' + l.zh
      }
      drawChat()
      el('draft').focus()
    }
    return
  }
  if (k === 'mic') {
    startMic()
    return
  }
  if (k.startsWith('speak:')) {
    if (!speak(chat[Number(k.slice(6))].text, speed)) {
      voiceIssue = '当前浏览器未提供语音朗读。'
      drawChat()
    }
    return
  }
  if (['map', 'journal', 'people', 'settings', 'level', 'counter'].includes(k)) open(k)
}
document.addEventListener('click', (e) => {
  const b = (e.target as HTMLElement).closest<HTMLElement>('[data-act]')
  if (b) void dispatch(b.dataset.act!)
})
document.addEventListener('input', (e) => {
  if ((e.target as HTMLElement).id === 'draft') draft = (e.target as HTMLTextAreaElement).value
})
document.addEventListener('change', async (e) => {
  const sel = e.target as HTMLSelectElement
  if (sel.id === 'speed') {
    speed = Number(sel.value)
    localStorage.setItem('speech-speed', String(speed))
  }
  if (sel.id === 'chat-level') {
    if (await action({ type: 'level', target: sel.value })) {
      openHints = assist(s) !== 'B2–C1'
      chatAssisted = false
      usedSample = ''
      drawChat()
    }
  }
})
document.addEventListener('submit', (e) => {
  if ((e.target as HTMLElement).id === 'chat-form') {
    e.preventDefault()
    void send()
  }
})
document.addEventListener('keydown', (e) => {
  if (!s || e.isComposing) return
  if (e.target instanceof HTMLTextAreaElement) {
    if (e.key === 'Enter' && !e.shiftKey) {
      e.preventDefault()
      void send()
    }
    return
  }
  if (modal.open || e.target instanceof HTMLInputElement || e.target instanceof HTMLSelectElement)
    return
  const k = e.key.toLowerCase()
  if (['arrowup', 'arrowdown', 'arrowleft', 'arrowright', 'w', 'a', 's', 'd'].includes(k)) {
    e.preventDefault()
    street.keys.add(k)
  }
  if (e.repeat) return
  if (k === 'e') {
    const id = street.nearest()
    if (id) street.interact(id)
  }
  if (k === 'm') open('map')
})
document.addEventListener('keyup', (e) => street.keys.delete(e.key.toLowerCase()))
window.addEventListener('blur', () => street.keys.clear())
modal.addEventListener('cancel', (event) => {
  event.preventDefault()
  closeView()
})
modal.addEventListener('close', () => {
  if (modal.open) return
  view = ''
  stopMic()
  street.keys.clear()
  nav()
})
modal.addEventListener('click', (e) => {
  if (e.target === modal) {
    const r = modal.getBoundingClientRect()
    if (e.clientX < r.left || e.clientX > r.right || e.clientY < r.top || e.clientY > r.bottom)
      closeView()
  }
})
el('settings').onclick = () => s && open('settings')
el('all-people').onclick = () => s && open('people')
el('explore').onclick = () => {
  const id = street.nearest()
  if (id) street.interact(id)
}
el('plus').onclick = () => street.setZoom(street.zoomStep + 0.2)
el('minus').onclick = () => street.setZoom(street.zoomStep - 0.2)
el('ambience').onclick = async () => {
  try {
    await ambience(!ambientOn)
    ambientOn = !ambientOn
    updateAudio()
  } catch {
    toast('当前浏览器暂时无法播放环境音。')
  }
}
document.querySelector('.brand')!.addEventListener('click', (e) => {
  e.preventDefault()
  closeView()
})
for (const ev of ['play', 'pause', 'ended', 'loadedmetadata'])
  audio.addEventListener(ev, () => s && messageCard())
try {
  speed = Number(localStorage.getItem('speech-speed')) || 0.93
} catch {}
headerIcons()
updateAudio()
nav()
street.moved(null)
mountWorld(el('game'), street)
void loadGame()
