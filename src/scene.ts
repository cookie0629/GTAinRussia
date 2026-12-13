import Phaser from 'phaser'
import * as art from './art.ts'
import { localPeople, people, shipmentPresent, type State, type Person } from './world.ts'
type Point = art.Point
export type Place = Person | 'home' | 'bus' | 'counter'
type Spot = { id: Place; uv: Point; label: string }
const positions: Record<Person, Point> = {
  lena: [8.45, 3.98],
  timur: [10.3, 6.9],
  sonya: [4.0, 6.8],
  irina: [7.5, 4.65],
}
const size = 1.5
const props: Record<string, [number, number, number, number]> = {
  building: [240, 250, 530, 445],
  tree: [42, 94, 90, 107],
  car: [57, 52, 123, 94],
  bench: [36, 35, 79, 67],
  lamp: [23, 68, 45, 82],
  bus: [40, 60, 123, 115],
  crates: [28, 40, 77, 76],
  board: [20, 30, 43, 45],
  fence: [15, 30, 190, 115],
  person: [16, 39, 33, 45],
  stall: [55, 65, 123, 104],
}
export class Street extends Phaser.Scene {
  current!: State
  activeWorld = false
  walkers: Phaser.GameObjects.Image[] = []
  playerMark!: Phaser.GameObjects.Triangle
  spots: Spot[] = []
  you!: Phaser.GameObjects.Image
  shadow!: Phaser.GameObjects.Ellipse
  avatar: Point = [6.1, 6.3]
  route: Point[] = []
  destination: Place | null = null
  standing = 0
  frame = 0
  zoomStep = 1
  keys = new Set<string>()
  objects: Phaser.GameObjects.GameObject[] = []
  serial = 0
  busy = () => false
  interact: (id: Place) => void = () => {}
  moved: (id: Place | null) => void = () => {}
  previous: Place | null = null
  constructor() {
    super('city')
  }
  create() {
    this.activeWorld = true
    this.input.on('pointerdown', (p: Phaser.Input.Pointer) => {
      if (this.busy()) return
      const point = this.cameras.main.getWorldPoint(p.x, p.y)
      const spot = this.spots.find((s) => {
        const [x, y] = art.project(...s.uv)
        return Math.abs(point.x - x) < 34 && point.y > y - 70 && point.y < y + 12
      })
      if (spot) {
        this.go(spot.id)
        return
      }
      const buildings = art.layouts(this.current.district)
      for (const b of buildings) {
        const corners = [
          [b.u, b.v, b.h],
          [b.u + b.w, b.v, b.h],
          [b.u + b.w, b.v, 0],
          [b.u + b.w, b.v + b.d, 0],
          [b.u, b.v + b.d, 0],
          [b.u, b.v + b.d, b.h],
        ]
        const polygon = new Phaser.Geom.Polygon(
          corners.map(([u, v, z]) => {
            const [x, y] = art.project(u, v, z)
            return { x, y }
          }),
        )
        if (!Phaser.Geom.Polygon.Contains(polygon, point.x, point.y)) continue
        if (b.kind === 'flat' && this.current.district === 'yard') {
          this.go('home')
          return
        }
        if (b.kind === 'store') {
          if (this.current.district !== 'yard' || this.current.key) {
            this.go('counter')
            return
          }
          if (localPeople(this.current).includes('lena')) {
            this.go('lena')
            return
          }
        }
      }
      this.destination = null
      this.route = this.path(art.unproject(point.x, point.y))
    })
    if (this.current) this.paint()
  }
  setState(s: State) {
    const old = this.current
    this.current = s
    if (!this.activeWorld) return
    if (
      !old ||
      old.district !== s.district ||
      old.day !== s.day ||
      old.key !== s.key ||
      old.cargo !== s.cargo ||
      old.lease !== s.lease ||
      localPeople(old).join() !== localPeople(s).join()
    )
      this.paint(!old || old.district !== s.district || old.day !== s.day)
  }
  private imageAt(tag: string, u: number, v: number, fn: (c: art.Ctx) => void, depth: number) {
    const [ox, oy, w, h] = props[tag],
      name = 'street-' + this.serial++
    const tex = this.textures.createCanvas(name, Math.ceil(w * size), Math.ceil(h * size))!
    const c = tex.context
    c.scale(size, size)
    c.translate(ox, oy)
    c.lineJoin = 'round'
    c.lineCap = 'round'
    fn(c)
    tex.refresh()
    const [x, y] = art.project(u, v)
    const image = this.add
      .image(x, y, name)
      .setOrigin(ox / w, oy / h)
      .setScale(1 / size)
      .setDepth(depth)
    this.objects.push(image)
    return image
  }
  private caption(s: Spot) {
    const [x, y] = art.project(...s.uv),
      isNpc = Object.hasOwn(people, s.id),
      isTask = s.id === 'lena' && !this.current.key
    const txt = this.add
      .text(x, y - (isNpc ? 44 : 12), (isTask ? '◆  ' : '') + s.label, {
        fontFamily: '"Microsoft YaHei", sans-serif',
        fontSize: '13px',
        fontStyle: 'bold',
        color: isTask ? '#fff3d4' : '#f5f0dc',
        backgroundColor: isTask ? '#92542f' : '#405347',
        padding: { x: 7, y: 4 },
      })
      .setOrigin(0.5, 1)
      .setResolution(1)
      .setDepth(100)
    const tri = this.add
      .triangle(x, y - (isNpc ? 42 : 10), 0, 0, 7, 0, 3.5, 4, isTask ? 0x92542f : 0x405347)
      .setDepth(100)
    this.objects.push(txt, tri)
  }
  paint(reposition = true) {
    const s = this.current
    this.route = []
    this.destination = null
    this.previous = null
    this.moved(null)
    for (const o of this.objects) {
      const key = o instanceof Phaser.GameObjects.Image ? o.texture.key : null
      o.destroy()
      if (key && key.startsWith('street-')) this.textures.remove(key)
    }
    this.objects = []
    const bg = 'street-' + this.serial++
    const tex = this.textures.createCanvas(bg, art.W * size, art.H * size)!
    tex.context.scale(size, size)
    art.terrain(tex.context, s.district)
    tex.refresh()
    this.objects.push(
      this.add
        .image(0, 0, bg)
        .setOrigin(0)
        .setScale(1 / size)
        .setDepth(-100),
    )
    for (const b of art.layouts(s.district)) {
      if (s.district === 'river' && s.lease && b.kind === 'store')
        b.sign = { retail: 'КАФЕ', delivery: 'ДОСТАВКА', culture: 'СТУДИЯ' }[s.lease]
      this.imageAt(
        'building',
        b.u,
        b.v,
        (c) => {
          art.building(c, b, s.district)
          art.landmark(c, b, s.district)
        },
        b.u + b.v + b.w + b.d - 0.1,
      )
    }
    this.walkers = [
      this.imageAt('person', 1, 8.1, (c) => art.person(c, 'irina'), 10),
      this.imageAt('person', 4, 11.5, (c) => art.person(c, 'timur'), 16),
    ]
    const trees: Point[] = [
      [-0.4, 0.1],
      [1, -0.5],
      [4.8, -0.4],
      [10.9, -0.25],
      [15.9, 0.05],
      [16.25, 3.25],
      [15.9, 5.7],
      [0.05, 4.9],
      [-0.45, 7.8],
      [2.55, 7.85],
      [11.95, 6],
      [13, 6.4],
      [14.2, 7.3],
      [0.6, 11.98],
      [3.35, 11.94],
      [8.55, 11.94],
      [15.7, 11.86],
    ]
    trees.forEach(([u, v], i) =>
      this.imageAt(
        'tree',
        u,
        v,
        (c) => art.tree(c, i * 27 + 42, i % 4 === 1, i % 3 === 0 ? 0.85 : 1),
        u + v + 0.1,
      ),
    )
    for (const [u, v] of [
      [6, 5.72],
      [8.4, 5.72],
      [12.55, 7.25],
    ])
      this.imageAt('bench', u, v, art.bench, u + v + 0.5)
    for (const [u, v] of [
      [4, 8.25],
      [11.6, 8.2],
      [0.2, 4.03],
      [15.9, 4.05],
    ])
      this.imageAt('lamp', u, v, art.lamp, u + v)
    this.imageAt('bus', 13.25, 7.48, art.bus, 22)
    this.imageAt('car', 3.2, 9.1, (c) => art.car(c, '#ae654d'), 12.9)
    this.imageAt('car', 12.8, 10.6, (c) => art.car(c, '#719b8b', true), 24)
    this.imageAt('board', 7, 3.65, art.board, 10.8)
    const cratePos = s.cargo === 'done' ? [9.65, 3.62] : [4.3, 3.44]
    if (shipmentPresent(s))
      this.imageAt('crates', cratePos[0], cratePos[1], art.crates, cratePos[0] + cratePos[1] + 0.4)
    this.imageAt('fence', -0.4, 8.1, (c) => art.fence(c, 3.3), 9.7)
    this.imageAt('fence', 12.2, 5.35, (c) => art.fence(c, 3.1), 19.1)
    if (s.district === 'market' || s.district === 'campus' || s.district === 'river') {
      for (const [i, u] of [5.4, 8.25].entries())
        this.imageAt(
          'stall',
          u,
          6.9,
          (c) => {
            c.save()
            c.transform(1, 0.44, 0, 1, 0, 0)
            c.fillStyle = '#936d49'
            c.fillRect(-19, -12, 37, 11)
            c.fillStyle = '#5e6a56'
            c.fillRect(-18, -36, 2, 36)
            c.fillRect(17, -36, 2, 36)
            for (let j = 0; j < 8; j++) {
              c.fillStyle = j % 2 ? '#e3d6ac' : i ? '#bd8861' : '#768a6b'
              c.fillRect(-24 + j * 6, -38, 6, 7)
            }
            c.fillStyle = '#bca375'
            c.fillRect(-20, -16, 39, 4)
            c.restore()
          },
          u + 7.7,
        )
    }
    this.spots = localPeople(s).map((id) => ({
      id,
      uv: [...positions[id]] as Point,
      label: people[id].zh,
    }))
    if (s.district === 'yard') this.spots.push({ id: 'home', uv: [2.2, 4.05], label: '8 号楼' })
    this.spots.push({ id: 'bus', uv: [13.2, 8.03], label: '公交站' })
    if (s.district !== 'yard' || s.key)
      this.spots.push({
        id: 'counter',
        uv: [9.8, 4.15],
        label:
          s.district === 'river' && s.lease
            ? '我的店铺'
            : s.district === 'yard'
              ? '店门'
              : '服务台',
      })
    for (const spot of this.spots) {
      if (Object.hasOwn(people, spot.id))
        this.imageAt(
          'person',
          ...spot.uv,
          (c) => art.person(c, spot.id as Person),
          spot.uv[0] + spot.uv[1] + 0.03,
        )
      this.caption(spot)
    }
    if (reposition) {
      this.avatar = [6.05, 6.7]
      try {
        const saved = JSON.parse(sessionStorage.getItem('street-position/' + s.district) || 'null')
        if (Array.isArray(saved) && saved.length === 2 && this.walkable(saved[0], saved[1]))
          this.avatar = saved as Point
      } catch {}
    }
    this.shadow = this.add.ellipse(0, 0, 24, 10, 0xf6e8bc, 0.75).setStrokeStyle(1.5, 0x64765d)
    this.objects.push(this.shadow)
    this.you = this.imageAt('person', ...this.avatar, (c) => art.person(c, 'you'), 22)
    this.playerMark = this.add
      .triangle(0, 0, 0, 0, 8, 0, 4, 5, 0xf2ca77)
      .setStrokeStyle(0.9, 0x786341)
    this.objects.push(this.playerMark)
    this.cameras.main.setBackgroundColor('#ccd4bb')
    if (s.minute >= 1080) {
      const dusk = this.add
        .rectangle(art.W / 2, art.H / 2, art.W, art.H, 0x3b4054, s.minute >= 1200 ? 0.27 : 0.12)
        .setDepth(95)
      this.objects.push(dusk)
    }
    this.placePlayer()
    this.setZoom(this.zoomStep)
  }
  walkable(u: number, v: number) {
    return (
      Number.isFinite(u) &&
      Number.isFinite(v) &&
      u >= -0.55 &&
      u <= 16.65 &&
      v >= -0.5 &&
      v <= 11.96 &&
      !art
        .layouts(this.current.district)
        .some(
          (b) => u > b.u - 0.14 && u < b.u + b.w + 0.14 && v > b.v - 0.14 && v < b.v + b.d + 0.14,
        )
    )
  }
  path(target: Point): Point[] {
    const snap = (p: Point): Point => [Math.round(p[0] * 2), Math.round(p[1] * 2)]
    const origin = snap(this.avatar),
      goal = snap(target),
      queue = [origin],
      from = new Map<string, Point | null>([[origin.join(), null]])
    let best = origin
    const dist = (p: Point) => Math.hypot(p[0] - goal[0], p[1] - goal[1])
    for (let i = 0; i < queue.length; i++) {
      const n = queue[i]
      if (dist(n) < dist(best)) best = n
      if (dist(n) === 0) break
      for (const [a, b] of [
        [-1, 0],
        [1, 0],
        [0, -1],
        [0, 1],
      ]) {
        const m: Point = [n[0] + a, n[1] + b]
        if (!from.has(m.join()) && this.walkable(m[0] / 2, m[1] / 2)) {
          from.set(m.join(), n)
          queue.push(m)
        }
      }
    }
    const out: Point[] = []
    for (let n: Point | null = best; n && from.get(n.join()); n = from.get(n.join())!) {
      out.push([n[0] / 2, n[1] / 2])
    }
    out.reverse()
    if (this.walkable(...target) && dist(best) < 2) out.push(target)
    return out
  }
  go(id: Place) {
    const spot = this.spots.find((s) => s.id === id)
    if (!spot) return
    this.destination = id
    this.route = this.path(spot.uv)
    if (!this.route.length) this.arrive()
  }
  arrive() {
    const id = this.destination
    this.destination = null
    if (id && this.near(id)) this.interact(id)
  }
  near(id: Place) {
    const spot = this.spots.find((s) => s.id === id)
    return spot && Math.hypot(spot.uv[0] - this.avatar[0], spot.uv[1] - this.avatar[1]) < 1.42
  }
  nearest() {
    return (
      this.spots
        .filter((s) => this.near(s.id))
        .sort(
          (a, b) =>
            Math.hypot(a.uv[0] - this.avatar[0], a.uv[1] - this.avatar[1]) -
            Math.hypot(b.uv[0] - this.avatar[0], b.uv[1] - this.avatar[1]),
        )[0]?.id ?? null
    )
  }
  placePlayer(bob = 0) {
    const [x, y] = art.project(...this.avatar),
      z = this.avatar[0] + this.avatar[1] + 0.2
    this.you.setPosition(x, y - bob).setDepth(z)
    this.shadow.setPosition(x, y + 1).setDepth(z - 0.01)
    this.playerMark.setPosition(x, y - 36 - bob).setDepth(z + 0.01)
  }
  setZoom(k: number) {
    this.zoomStep = Phaser.Math.Clamp(k, 1, 1.6)
    this.cameras.main.setZoom(this.zoomStep)
    this.cameras.main.centerOn(art.W / 2, art.H / 2)
  }
  update(t: number, dt: number) {
    if (!this.you) return
    this.walkers.forEach((walker, i) => {
      const phase = (t * 0.000022 + i * 0.37) % 1,
        u = 0.45 + (phase < 0.5 ? phase : 1 - phase) * 28,
        v = i ? 11.55 : 8.16
      const [x, y] = art.project(u, v)
      walker
        .setPosition(x, y - Math.abs(Math.sin(t * 0.01)) * 0.7)
        .setFlipX(phase > 0.5)
        .setDepth(u + v + 0.05)
    })
    if (this.busy()) return
    const down = (k: string) => Number(this.keys.has(k))
    let x = down('d') + down('arrowright') - down('a') - down('arrowleft'),
      y = down('s') + down('arrowdown') - down('w') - down('arrowup')
    const step = Math.min(dt, 40) * 0.004
    if (x || y) {
      this.route = []
      this.destination = null
      const du = x + y,
        dv = y - x,
        len = Math.hypot(du, dv)
      const [u, v] = this.avatar
      if (this.walkable(u + (du / len) * step, v)) this.avatar[0] += (du / len) * step
      if (this.walkable(this.avatar[0], v + (dv / len) * step)) this.avatar[1] += (dv / len) * step
    } else if (this.route.length) {
      const [u, v] = this.route[0],
        du = u - this.avatar[0],
        dv = v - this.avatar[1],
        len = Math.hypot(du, dv)
      if (len <= step) {
        this.avatar = [u, v]
        this.route.shift()
      } else {
        this.avatar[0] += (du / len) * step
        this.avatar[1] += (dv / len) * step
      }
      x = du
      y = dv
      if (!this.route.length) this.arrive()
    }
    if (x || y) {
      this.placePlayer(Math.abs(Math.sin(t * 0.016)) * 1.2)
      this.standing = t
      this.frame++
    } else if (this.frame) {
      this.placePlayer()
      this.frame = 0
      try {
        sessionStorage.setItem(
          'street-position/' + this.current.district,
          JSON.stringify(this.avatar),
        )
      } catch {}
    }
    if (this.zoomStep > 1)
      this.cameras.main.centerOn(
        Phaser.Math.Clamp(
          this.you.x,
          art.W / (2 * this.zoomStep),
          art.W - art.W / (2 * this.zoomStep),
        ),
        Phaser.Math.Clamp(
          this.you.y,
          art.H / (2 * this.zoomStep),
          art.H - art.H / (2 * this.zoomStep),
        ),
      )
    const nearest = this.nearest()
    if (nearest !== this.previous) {
      this.previous = nearest
      this.moved(nearest)
    }
  }
}
export function mountWorld(parent: HTMLElement, street: Street) {
  return new Phaser.Game({
    type: Phaser.CANVAS,
    width: art.W,
    height: art.H,
    parent,
    backgroundColor: '#ccd4bb',
    banner: false,
    audio: { noAudio: true },
    scene: street,
    scale: { mode: Phaser.Scale.FIT, autoCenter: Phaser.Scale.CENTER_BOTH },
    render: { antialias: true, roundPixels: false },
    fps: { target: 40 },
  })
}
