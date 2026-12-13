import { districtOf, type District, type Person, people } from './world.ts'
export type Ctx = CanvasRenderingContext2D
export type Point = [number, number]
export const W = 1040,
  H = 640
export const iso = (u: number, v: number, z = 0): Point => [(u - v) * 36, (u + v) * 16 - z]
export const project = (u: number, v: number, z = 0): Point => {
  const [x, y] = iso(u, v, z)
  return [435 + x, 135 + y]
}
export const unproject = (x: number, y: number): Point => [
  ((x - 435) / 36 + (y - 135) / 16) / 2,
  ((y - 135) / 16 - (x - 435) / 36) / 2,
]
function rng(seed: number) {
  return () => {
    seed = (Math.imul(1664525, seed) + 1013904223) >>> 0
    return seed / 4294967296
  }
}
function poly(c: Ctx, p: Point[], fill: string, stroke?: string, lw = 1) {
  c.beginPath()
  p.forEach(([x, y], i) => (i ? c.lineTo(x, y) : c.moveTo(x, y)))
  c.closePath()
  c.fillStyle = fill
  c.fill()
  if (stroke) {
    c.strokeStyle = stroke
    c.lineWidth = lw
    c.stroke()
  }
}
function line(c: Ctx, a: Point, b: Point, color: string, lw = 1) {
  c.strokeStyle = color
  c.lineWidth = lw
  c.beginPath()
  c.moveTo(...a)
  c.lineTo(...b)
  c.stroke()
}
function oval(c: Ctx, x: number, y: number, rx: number, ry: number, color: string) {
  c.fillStyle = color
  c.beginPath()
  c.ellipse(x, y, rx, ry, 0, 0, Math.PI * 2)
  c.fill()
}
function tile(
  c: Ctx,
  u: number,
  v: number,
  w: number,
  d: number,
  z: number,
  col: string,
  edge?: string,
) {
  poly(c, [iso(u, v, z), iso(u + w, v, z), iso(u + w, v + d, z), iso(u, v + d, z)], col, edge)
}
function box(
  c: Ctx,
  u: number,
  v: number,
  w: number,
  d: number,
  h: number,
  top: string,
  front: string,
  side: string,
  z = 0,
  edge?: string,
) {
  poly(
    c,
    [iso(u, v + d, z), iso(u + w, v + d, z), iso(u + w, v + d, z + h), iso(u, v + d, z + h)],
    front,
    edge,
  )
  poly(
    c,
    [iso(u + w, v, z), iso(u + w, v + d, z), iso(u + w, v + d, z + h), iso(u + w, v, z + h)],
    side,
    edge,
  )
  tile(c, u, v, w, d, z + h, top, edge)
}
const ink = '#3d493e'
export function terrain(c: Ctx, id: District) {
  const r = rng(784 + id.length),
    bg = c.createLinearGradient(0, 0, W, H)
  bg.addColorStop(0, '#ccd7be')
  bg.addColorStop(0.55, '#e0dfc1')
  bg.addColorStop(1, '#b7c6ad')
  c.fillStyle = bg
  c.fillRect(0, 0, W, H)
  c.save()
  c.translate(...project(0, 0))
  for (let i = -32; i < 37; i++) {
    line(c, iso(i, -30), iso(i, 38), '#65775e15')
    line(c, iso(-30, i), iso(38, i), '#65775e15')
  }
  for (let i = 0; i < 4200; i++) {
    const x = r() * W - 435,
      y = r() * H - 135
    c.fillStyle = i % 2 ? '#f8eed33a' : '#536c5521'
    c.fillRect(x, y, 1 + r() * 2, 1)
  }
  poly(
    c,
    [iso(-0.9, -0.7), iso(17.05, -0.7, -8), iso(17.4, 12.7, -10), iso(-0.5, 13, -10)],
    '#687b6959',
  )
  box(c, -1, -1, 18, 13.2, 7, '#abb891', '#ac9976', '#8e876e', -7, '#8a8d73')
  for (let i = 0; i < 4300; i++) {
    const u = -0.9 + r() * 17.8,
      v = -0.9 + r() * 13.1
    tile(c, u, v, 0.025 + r() * 0.1, 0.025, 0, r() > 0.55 ? '#899c78' : '#c8cca2')
  }
  tile(c, -1, 8.05, 18, 3.65, 0, '#dfcbaa', '#ac9e83')
  tile(c, -1, 8.43, 18, 2.83, 0, '#767d70')
  for (let t = -1; t < 17; t += 0.22) {
    line(c, iso(t, 8.04), iso(t, 8.43), '#9f967b', 0.75)
    line(c, iso(t, 11.28), iso(t, 11.68), '#9f967b', 0.75)
  }
  for (let t = -0.8; t < 17; t += 1.6) tile(c, t, 9.81, 0.77, 0.048, 0, '#c9c6a1')
  for (let i = 0; i < 1150; i++) {
    const u = -1 + r() * 18,
      v = 8.45 + r() * 2.78
    tile(c, u, v, 0.06 + r() * 0.18, 0.018, 0, '#56675850')
  }
  for (let k = 0; k < 7; k++) tile(c, 10.6, 8.55 + k * 0.39, 0.62, 0.17, 0, '#e2dbc1')
  tile(c, 0.15, 3.7, 16.1, 1.66, 0, '#d8c9a4')
  tile(c, 4.2, -0.9, 1.4, 9, 0, '#d8c9a4')
  tile(c, 10.45, -0.95, 1.38, 9, 0, '#d8c9a4')
  tile(c, 3.5, 5.36, 9.6, 2.66, 0, '#c0bba0')
  for (let u = 3.5; u < 13.1; u += 0.29)
    for (let v = 5.36; v < 7.9; v += 0.38)
      tile(c, u, v, 0.263, 0.345, 0, r() > 0.55 ? '#d0c4a5' : '#c7bda2')
  for (let i = 0; i < 600; i++) {
    const u = 0.15 + r() * 15.9,
      v = 3.72 + r() * 1.6
    tile(c, u, v, 0.07, 0.025, 0, '#ac9f815f')
  }
  if (id === 'depot') {
    tile(c, -1, 11.65, 18, 0.53, 0, '#9c9c85')
    for (let u = -1; u < 17; u += 0.23) tile(c, u, 11.65, 0.085, 0.52, 0, '#726e5d')
    for (const v of [11.75, 12.03]) tile(c, -1, v, 18, 0.035, 0, '#c9c9b5')
  }
  if (id === 'river') {
    poly(c, [iso(-1, 12.18), iso(17, 12.18), iso(17, 16), iso(-1, 16)], '#83a8a1')
    for (let i = 0; i < 500; i++) {
      const u = -1 + r() * 17.8,
        v = 12.3 + r() * 3.7
      tile(c, u, v, 0.1 + r() * 0.36, 0.025, 0, i % 3 ? '#a4bfb0' : '#739b94')
    }
    for (const u of [2.5, 7]) {
      box(c, u, 12.1, 0.8, 1.6, 3, '#ae976e', '#948363', '#82765c')
      for (let v = 12.15; v < 13.7; v += 0.15) line(c, iso(u, v, 3), iso(u + 0.8, v, 3), '#847858')
    }
  }
  if (id === 'river') {
    tile(c, -1, 11.72, 18, 0.49, 0, '#799e98')
    for (let i = 0; i < 80; i++)
      tile(c, -1 + r() * 17.8, 11.77 + r() * 0.39, 0.2, 0.02, 0, '#adcac0')
  }
  // Low, warm shadows tie each building to its plot.
  for (const b of layouts(id)) {
    poly(
      c,
      [
        iso(b.u, b.v + b.d),
        iso(b.u + b.w, b.v + b.d),
        iso(b.u + b.w + 1.1, b.v + b.d + 0.75),
        iso(b.u + 0.35, b.v + b.d + 0.72),
      ],
      '#68725d55',
    )
  }
  c.restore()
}
export interface Building {
  u: number
  v: number
  w: number
  d: number
  h: number
  kind: 'flat' | 'store' | 'cottage' | 'works'
  color: string
  roof: string
  sign: string
}
export function layouts(id: District): Building[] {
  const d = districtOf(id)
  return [
    {
      u: 0.2,
      v: 1.05,
      w: 3.8,
      d: 2.5,
      h: id === 'campus' ? 108 : 96,
      kind: 'flat',
      color: d.color,
      roof: d.roof,
      sign: '8',
    },
    {
      u: 5.8,
      v: 0.85,
      w: 4.33,
      d: 2.55,
      h: id === 'center' ? 79 : 56,
      kind: 'store',
      color: d.shop,
      roof: '#647c70',
      sign: d.sign,
    },
    {
      u: 0.06,
      v: 5.67,
      w: 2.9,
      d: 1.9,
      h: 49,
      kind: 'cottage',
      color: '#c2ad77',
      roof: '#8b6657',
      sign: 'ПОЧТА',
    },
    {
      u: 12.22,
      v: 0.14,
      w: 3.56,
      d: 2.4,
      h: id === 'depot' ? 62 : 84,
      kind: 'works',
      color: id === 'yard' ? '#c3ab80' : d.color,
      roof: d.roof,
      sign: id === 'yard' ? '12' : d.sign,
    },
  ]
}
function face(c: Ctx, b: Building, side: boolean, paint: (len: number) => void) {
  c.save()
  const [x, y] = side ? iso(b.w, b.d) : iso(0, b.d)
  c.transform(side ? 1 : 1, side ? -16 / 36 : 16 / 36, 0, 1, x, y)
  paint((side ? b.d : b.w) * 36)
  c.restore()
}
function windowPane(c: Ctx, x: number, y: number, w: number, h: number, seed: number) {
  c.fillStyle = '#6a6551'
  c.fillRect(x - 1, y - 1, w + 3, h + 3)
  c.fillStyle = '#d5c9a7'
  c.fillRect(x - 1, y - 1, w + 1, h + 1)
  c.fillStyle = ['#50706f', '#647b76', '#9b9978', '#ad9667'][seed % 4]
  c.fillRect(x + 1, y + 1, w - 3, h - 3)
  c.fillStyle = '#bdc5a359'
  c.fillRect(x + 2, y + 2, w * 0.37, h - 5)
  c.fillStyle = '#dfd5b2'
  c.fillRect(x + w * 0.46, y + 1, 1.6, h - 2)
  c.fillRect(x + 1, y + h * 0.4, w - 3, 1.4)
  c.fillRect(x - 2, y + h - 1, w + 4, 2.8)
}
export function building(c: Ctx, b: Building, id: District = 'yard') {
  const { w, d, h, color, roof, kind } = b,
    r = rng(Math.round((w + h) * 373))
  box(c, -0.07, -0.07, w + 0.14, d + 0.14, 4, '#b8ab89', '#aca084', '#827e68', 0)
  box(c, 0, 0, w, d, h, '#b7a789', color, '#97896c', 4, '#6c7059')
  for (const side of [false, true])
    face(c, b, side, (len) => {
      c.fillStyle = side ? '#514d403b' : '#fff2c316'
      for (let j = 0; j < 260; j++) {
        const x = r() * len,
          y = -4 - r() * (h - 3)
        c.fillRect(x, y, 2 + r() * 6, 0.7 + r() * 0.65)
      }
      if (kind === 'flat' || kind === 'works') {
        for (let i = 0; i < h - 10; i += 5.5) {
          c.fillStyle = '#77644835'
          for (let x = i % 11 === 0 ? 0 : 7; x < len - 9; x += 14) c.fillRect(x, -h + i, 10, 0.8)
        }
      }
      c.fillStyle = side ? '#7d7964' : '#b1a383'
      c.fillRect(0, -9, len, 8)
      const cols = side ? 3 : kind === 'flat' ? 5 : 4
      const rows = kind === 'flat' || kind === 'works' ? 3 : 1
      if (kind !== 'store' || side) {
        for (let j = 0; j < rows; j++)
          for (let i = 0; i < cols; i++) {
            const x = ((i + 0.5) * len) / cols - 6.5,
              y = -h + 10 + (j * (h - 17)) / rows
            if (!side && j === rows - 1 && i === Math.floor(cols / 2)) {
              c.fillStyle = '#55685b'
              c.fillRect(x - 2, y, 16, -y - 3)
              c.strokeStyle = '#ccc2a4'
              c.strokeRect(x, y + 2, 12, -y - 7)
              c.fillStyle = '#f2ca79'
              c.fillRect(x + 9, y + 12, 2, 2)
              continue
            }
            windowPane(c, x, y, 13, kind === 'cottage' ? 19 : 15, i + j + Number(side))
            if (kind === 'flat' && !side && j < 2 && (i === 1 || i === 3)) {
              c.fillStyle = '#aa9d81'
              c.fillRect(x - 4, y + 13, 22, 5)
              c.fillStyle = '#6c7364'
              c.fillRect(x - 4, y + 9, 22, 1.5)
              for (let k = 0; k < 5; k++) c.fillRect(x - 4 + k * 5, y + 9, 1, 7)
            }
          }
      } else {
        c.fillStyle = '#e7d4a4'
        c.fillRect(2, -h + 3, len - 4, 12)
        c.fillStyle = '#465949'
        c.font = 'bold 10px Georgia'
        c.textAlign = 'center'
        c.fillText(b.sign, len / 2, -h + 13, len - 8)
        for (let k = 0; k < 3; k++)
          windowPane(c, 6 + (k * (len - 39)) / 3, -h + 23, (len - 48) / 3, 24, k)
        c.fillStyle = '#435d52'
        c.fillRect(len - 30, -h + 21, 22, h - 22)
        windowPane(c, len - 28, -h + 23, 17, 18, 0)
      }
      if (kind !== 'store' && !side) {
        c.fillStyle = '#536a5b'
        c.fillRect(len - 17, -23, 13, 10)
        c.fillStyle = '#e9e1bd'
        c.font = 'bold 7px Georgia'
        c.textAlign = 'center'
        c.fillText(kind === 'cottage' ? 'П' : b.sign.slice(0, 2), len - 10, -15)
      }
      c.fillStyle = '#605f4a'
      c.fillRect(len - 3, -h + 4, 2, h - 8)
      c.fillStyle = '#c4b994'
      c.fillRect(len - 4, -h + 4, 1, h - 8)
    })
  if (kind === 'works' && id === 'center') {
    for (const side of [false, true])
      face(c, b, side, (len) => {
        c.fillStyle = side ? '#748b86' : '#8ba3a0'
        c.fillRect(1, -h + 2, len - 2, h - 6)
        for (let y = -h + 5; y < -8; y += 17) {
          for (let x = 3; x < len - 5; x += 12) {
            c.fillStyle = (x + y) % 3 === 0 ? '#c3cebc' : '#a4b9b1'
            c.fillRect(x, y, 9, 14)
          }
        }
      })
  }
  if (kind === 'store') {
    const count = 17
    for (let i = 0; i < count; i++) {
      const u = (i * w) / count
      poly(
        c,
        [
          iso(u, d, h - 17),
          iso(u + w / count, d, h - 17),
          iso(u + w / count, d + 0.32, h - 21),
          iso(u, d + 0.32, h - 21),
        ],
        i % 2 ? '#e2dabe' : '#64836c',
      )
      poly(
        c,
        [
          iso(u, d + 0.32, h - 21),
          iso(u + w / count, d + 0.32, h - 21),
          iso(u + w / count, d + 0.32, h - 26),
          iso(u, d + 0.32, h - 26),
        ],
        i % 2 ? '#c7c0a1' : '#4f715c',
      )
    }
    box(c, -0.08, -0.06, w + 0.16, d + 0.12, 4, '#9ba78d', '#ddd2ae', '#969780', h + 4)
    box(c, 0.12, 0.12, w - 0.24, d - 0.24, 2, '#79897b', '#8d9783', '#69776c', h + 8)
    box(c, 2.7, 0.45, 0.68, 0.46, 7, '#c8c2a5', '#a7a58a', '#868a78', h + 10)
    for (let i = 0; i < 4; i++)
      line(c, iso(2.8, 0.5 + i * 0.08, h + 17), iso(3.28, 0.5 + i * 0.08, h + 17), '#798375', 1)
  } else {
    const z = h + 5
    box(c, -0.1, -0.1, w + 0.2, d + 0.2, 3, '#b9b298', '#a39b80', '#827f69', z - 3)
    const ridge = kind === 'cottage' ? 18 : 13
    poly(
      c,
      [
        iso(-0.12, -0.13, z),
        iso(w + 0.12, -0.13, z),
        iso(w + 0.02, d / 2, z + ridge),
        iso(0, d / 2, z + ridge),
      ],
      roof,
    )
    poly(
      c,
      [
        iso(-0.12, d + 0.13, z),
        iso(w + 0.12, d + 0.13, z),
        iso(w + 0.02, d / 2, z + ridge),
        iso(0, d / 2, z + ridge),
      ],
      roof,
      '#596858',
    )
    poly(
      c,
      [iso(w + 0.12, -0.13, z), iso(w + 0.12, d + 0.13, z), iso(w + 0.02, d / 2, z + ridge)],
      '#687469',
      '#586558',
    )
    for (let j = 0; j < w; j += 0.23)
      line(c, iso(j, d + 0.12, z), iso(j, d / 2, z + ridge), '#d2cba04d', 1.1)
    box(c, 0.55, 0.76, 0.33, 0.28, 14, '#d6b793', '#b18d70', '#887862', z + 8)
    box(c, 0.48, 0.7, 0.46, 0.4, 2, '#9e9d85', '#b8aa8e', '#8f8871', z + 21)
    if (kind === 'flat') {
      box(c, 2.7, 1, 0.36, 0.27, 11, '#d6b793', '#ad896e', '#887862', z + 10)
      line(c, iso(1.68, 0.5, z + 10), iso(1.68, 0.5, z + 34), '#556455', 1.5)
      for (let k = 0; k < 3; k++)
        line(
          c,
          iso(1.68, 0.5, z + 22 + k * 4).map((n, i) => n - (i ? 1 : 7)) as Point,
          iso(1.68, 0.5, z + 22 + k * 4).map((n, i) => n + (i ? 1 : 7)) as Point,
          '#606959',
        )
    }
  }
}
export function landmark(c: Ctx, b: Building, id: District) {
  if (b.kind !== 'works') return
  if (id === 'river' || id === 'depot') {
    const z = b.h + 15
    for (const [u, v, h] of [
      [0.7, 0.6, 44],
      [2, 0.6, 55],
    ]) {
      box(c, u, v, 0.35, 0.35, h, '#a69a7e', '#a86f50', '#865b45', z)
      for (const k of [0.32, 0.7])
        box(c, u - 0.02, v - 0.02, 0.39, 0.39, 4, '#c1af90', '#d0b79a', '#9e8d75', z + h * k)
      box(c, u - 0.04, v - 0.04, 0.43, 0.43, 3, '#646f60', '#94765c', '#73654f', z + h)
    }
  }
  if (id === 'campus') {
    const [x, y] = iso(1.8, 1, b.h + 15)
    line(c, [x, y], [x, y - 42], '#5d675c', 2)
    poly(
      c,
      [
        [x, y - 42],
        [x + 22, y - 38],
        [x + 19, y - 26],
        [x, y - 30],
      ],
      '#9c5c48',
    )
    line(c, [x + 3, y - 37], [x + 15, y - 34], '#e5d8b7', 1.8)
  }
  if (id === 'center') {
    box(c, 1, 0.7, 1, 0.45, 11, '#a9b3a0', '#8a998c', '#758778', b.h + 16)
    line(c, iso(1.35, 0.9, b.h + 27), iso(1.35, 0.9, b.h + 54), '#66746d', 2)
  }
}
export function tree(c: Ctx, seed: number, autumn = false, scale = 1) {
  const r = rng(seed)
  c.save()
  c.scale(scale, scale)
  oval(c, 7, 3, 21, 7, '#52684d45')
  poly(
    c,
    [
      [-3, 0],
      [2, 0],
      [3, -37],
      [-1, -38],
    ],
    '#776a4f',
  )
  line(c, [0, -20], [-9, -34], '#756749', 2)
  line(c, [1, -27], [12, -43], '#736447', 2)
  const colors = autumn
    ? ['#a17b43', '#b78a45', '#c79a4f', '#dbaf60', '#eac276']
    : ['#617a56', '#76915e', '#87a066', '#9bad70', '#b1bb80']
  for (let i = 0; i < 66; i++) {
    const a = r() * Math.PI * 2,
      rad = Math.sqrt(r())
    const x = Math.cos(a) * rad * 23,
      y = -42 + Math.sin(a) * rad * 25
    oval(
      c,
      x,
      y,
      6 + r() * 7,
      6 + r() * 6,
      colors[Math.min(4, Math.max(0, Math.floor(((-x - y - 20) / 65 + r() * 0.5) * 3.3)))],
    )
  }
  for (let i = 0; i < 46; i++) {
    const a = r() * 6.28,
      rad = Math.sqrt(r())
    const x = Math.cos(a) * rad * 20,
      y = -43 + Math.sin(a) * rad * 23
    line(c, [x, y], [x + 2, y - 0.8], colors[r() > 0.5 ? 4 : 0], 0.9)
  }
  c.restore()
}
export function car(c: Ctx, col: string, van = false) {
  oval(c, 0, 1, 40, 11, '#47584741')
  const u = -0.84,
    v = -0.4,
    w = 1.68,
    d = 0.79
  box(c, u, v, w, d, 9, col, col, '#666c5e', 4, ink)
  box(
    c,
    u + 0.29,
    v + 0.04,
    van ? 1.23 : 0.89,
    d - 0.08,
    van ? 17 : 11,
    van ? '#c5c5af' : col,
    van ? '#b9bba7' : col,
    '#6d827d',
    13,
    ink,
  )
  c.save()
  const [x, y] = iso(u + 0.29, v + d - 0.04)
  c.transform(1, 16 / 36, 0, 1, x, y)
  c.fillStyle = '#566f6e'
  c.fillRect(2, van ? -28 : -23, van ? 10 : 13, van ? 9 : 8)
  if (!van) c.fillRect(17, -23, 12, 8)
  c.fillStyle = '#c5ccb2'
  c.fillRect(3, van ? -27 : -22, 3, 6)
  if (van) {
    c.fillStyle = '#748774'
    c.fillRect(16, -25, 22, 3)
  }
  c.restore()
  for (const k of [0.3, 1.4]) {
    const [x, y] = iso(u + k, v + d + 0.015, 5)
    oval(c, x, y, 5, 6, '#3e493f')
    oval(c, x, y, 2.4, 3, '#a49e88')
  }
  const [hx, hy] = iso(u + w, v + 0.06, 9)
  line(c, [hx - 1, hy], [hx - 6, hy + 2], '#ead7a1', 2.5)
}
export function bench(c: Ctx) {
  for (const u of [-0.43, 0.43]) box(c, u, 0, 0.08, 0.22, 8, '#515f53', '#50594d', '#445347')
  for (let k = 0; k < 3; k++)
    box(c, -0.54, k * 0.072, 1.08, 0.064, 2, '#b18455', '#9b784f', '#79694e', 8)
  for (let j = 0; j < 2; j++)
    box(c, -0.54, -0.055, 1.08, 0.045, 3, '#bd9360', '#9c774d', '#776345', 14 + j * 5)
}
export function lamp(c: Ctx) {
  oval(c, 4, 1, 8, 3, '#64745d46')
  box(c, -0.07, -0.07, 0.14, 0.14, 4, '#818777', '#657566', '#536356')
  line(c, [0, -3], [0, -51], '#49594c', 2.4)
  line(c, [0, -50], [-7, -54], '#49594c', 2)
  poly(
    c,
    [
      [-14, -54],
      [-4, -54],
      [-6, -48],
      [-12, -48],
    ],
    '#e4d3a1',
    '#626954',
  )
  poly(
    c,
    [
      [-15, -54],
      [-8, -59],
      [-3, -54],
    ],
    '#485b4c',
  )
}
export function bus(c: Ctx) {
  box(c, 0, 0, 1.52, 0.59, 3, '#babba3', '#999a86', '#8a927e')
  for (const u of [0.05, 1.45])
    for (const v of [0.03, 0.55]) line(c, iso(u, v, 3), iso(u, v, 32), '#4e675b', 2.1)
  poly(
    c,
    [iso(0.05, 0.02, 4), iso(1.45, 0.02, 4), iso(1.45, 0.02, 30), iso(0.05, 0.02, 30)],
    '#91b0a09c',
    '#758f7e',
  )
  box(c, -0.05, -0.04, 1.64, 0.7, 3, '#708f7f', '#587768', '#4f6b61', 32)
  c.save()
  c.translate(...iso(0.7, 0.25, 0))
  bench(c)
  c.restore()
  const [x, y] = iso(1.84, 0.17)
  line(c, [x, y], [x, y - 40], '#5d6b5e', 2)
  c.fillStyle = '#527470'
  c.fillRect(x - 5, y - 44, 11, 11)
  c.fillStyle = '#e9dfc4'
  c.fillRect(x - 3, y - 42, 7, 6)
  c.fillStyle = '#6a8981'
  c.fillRect(x - 2, y - 41, 5, 2)
}
export function crates(c: Ctx) {
  for (const [u, v, z] of [
    [0, 0, 0],
    [0.42, 0, 0],
    [0.05, 0, 12],
  ]) {
    box(c, u, v, 0.4, 0.38, 12, '#c49c65', '#b78d5b', '#9c794e', z, '#816d4f')
    for (let k = 1; k < 3; k++)
      line(c, iso(u, v + 0.38, z + k * 4), iso(u + 0.4, v + 0.38, z + k * 4), '#d4b078', 1)
    line(c, iso(u + 0.04, v + 0.38, z + 1), iso(u + 0.37, v + 0.38, z + 11), '#86704e', 1.5)
  }
}
export function board(c: Ctx) {
  poly(
    c,
    [
      [-10, 1],
      [4, 8],
      [6, -15],
      [-8, -22],
    ],
    '#a88559',
    '#776b50',
    1.4,
  )
  poly(
    c,
    [
      [-8, -1],
      [2, 4],
      [4, -14],
      [-6, -18],
    ],
    '#516956',
  )
  for (let i = 0; i < 3; i++) line(c, [-5, -12 + i * 4], [1, -10 + i * 4], '#d9d2aa', 1)
  line(c, [6, -15], [11, 4], '#836f4e', 2)
}
export function fence(c: Ctx, len: number) {
  for (const z of [5, 11]) line(c, iso(0, 0, z), iso(len, 0, z), '#8a886d', 2.2)
  for (let u = 0; u < len + 0.05; u += 0.22) line(c, iso(u, 0), iso(u, 0, 14), '#a59a76', 3)
}
export function person(c: Ctx, p: Person | 'you', walk = 0) {
  const you = p === 'you',
    coat = you ? '#be6c43' : people[p].color
  oval(c, 1, 0, 8, 3, '#42564456')
  line(c, [-2, -10], [-3 - walk, 0], '#414e48', 3.2)
  line(c, [2, -10], [3 + walk, -0.4], '#3e4942', 3.2)
  poly(
    c,
    [
      [-4, -21],
      [3, -21],
      [6, -10],
      [2, -8],
      [-5, -10],
    ],
    coat,
    '#5c6151',
    0.8,
  )
  line(c, [-4, -19], [-6 - walk * 0.3, -12], coat, 3)
  line(c, [4, -19], [6 + walk * 0.3, -13], coat, 3)
  oval(c, 6 + walk * 0.3, -12, 1.5, 2, '#c59b72')
  oval(c, 0, -25, 4.2, 5, '#d4ad87')
  oval(c, -0.5, -28, 4.8, 2.8, you ? '#535947' : p === 'lena' ? '#864e3c' : '#655b48')
  if (you || p === 'timur') {
    c.fillStyle = you ? '#526957' : '#586e6c'
    c.fillRect(-5, -30, 9, 3)
    c.fillRect(-3, -28, 10, 1.8)
  }
  if (you) {
    poly(
      c,
      [
        [-5, -20],
        [-1, -19],
        [-2, -11],
        [-6, -12],
      ],
      '#596e59',
    )
    line(c, [-1, -20], [3, -11], '#c6a070', 1)
  }
}
export function portrait(p: Person | 'landlord', size = 80): string {
  const canvas = document.createElement('canvas')
  canvas.width = canvas.height = size
  const c = canvas.getContext('2d')!
  c.scale(size / 64, size / 64)
  const palettes = {
    lena: ['#d9bba3', '#8b4937', '#bd7158'],
    timur: ['#bed0c1', '#443f32', '#598178'],
    sonya: ['#d8c8b9', '#69483c', '#89758e'],
    irina: ['#c0cbd3', '#66574b', '#64778d'],
    landlord: ['#d9cba9', '#6e6552', '#85866a'],
  }
  const [bg, hair, shirt] = palettes[p]
  c.fillStyle = bg
  c.fillRect(0, 0, 64, 64)
  for (let i = 0; i < 12; i++) line(c, [i * 8 - 30, 64], [i * 8 + 25, 0], '#f5ebcc32', 1)
  oval(c, 31, 66, 26, 24, shirt)
  poly(
    c,
    [
      [24, 39],
      [37, 39],
      [38, 48],
      [32, 54],
      [24, 48],
    ],
    '#c39270',
  )
  if (p === 'sonya' || p === 'lena') oval(c, 30, 28, 16, p === 'sonya' ? 21 : 16, hair)
  oval(c, 32, 29, 12, 16, '#deb18a')
  oval(c, 20, 32, 3, 4, '#ce9c77')
  poly(
    c,
    [
      [20, 28],
      [17, 18],
      [22, 10],
      [34, 8],
      [44, 14],
      [45, 20],
      [34, 18],
      [30, 22],
      [23, 21],
      [23, 29],
    ],
    hair,
  )
  if (p === 'timur' || p === 'landlord') {
    oval(c, 30, 14, 15, 7, shirt)
    poly(
      c,
      [
        [16, 16],
        [39, 14],
        [48, 18],
        [40, 20],
        [19, 19],
      ],
      shirt,
    )
  }
  line(c, [26, 27], [30, 26], hair, 1.5)
  line(c, [36, 26], [40, 26], hair, 1.5)
  oval(c, 29, 29, 1, 1.3, '#4e4b3d')
  oval(c, 38, 29, 1, 1.3, '#4e4b3d')
  line(c, [34, 29], [33, 34], '#b98064', 1)
  line(c, [30, 38], [36, 37], '#986545', 1.4)
  if (p === 'landlord') {
    line(c, [29, 35], [37, 35], hair, 2.2)
    c.strokeStyle = hair
    c.strokeRect(24, 26, 8, 6)
    c.strokeRect(34, 26, 8, 6)
  }
  poly(
    c,
    [
      [22, 45],
      [31, 52],
      [27, 57],
      [18, 46],
    ],
    '#e3d3b5',
  )
  poly(
    c,
    [
      [39, 45],
      [32, 52],
      [35, 56],
      [44, 47],
    ],
    '#c8ba9e',
  )
  return canvas.toDataURL()
}
