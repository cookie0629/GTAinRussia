import type { District } from './world.ts'
// Project individual furnishings onto the same two ground axes as the street.
export function paintInterior(canvas: HTMLCanvasElement, place: District | 'home') {
  const c = canvas.getContext('2d')!,
    w = 700,
    h = 205
  canvas.width = w * 2
  canvas.height = h * 2
  c.scale(2, 2)
  const tones: Record<string, string> = {
    yard: '#c39a72',
    campus: '#a6a98c',
    market: '#cfad79',
    depot: '#91a39b',
    center: '#a3b4ae',
    river: '#c09a80',
    home: '#c8ac8a',
  }
  const tone = tones[place],
    sky = c.createLinearGradient(0, 0, w, h)
  sky.addColorStop(0, '#d5dac5')
  sky.addColorStop(1, '#eae4cf')
  c.fillStyle = sky
  c.fillRect(0, 0, w, h)
  type P = [number, number]
  const iso = (u: number, v: number, z = 0): P => [275 + (u - v) * 27, 60 + (u + v) * 10 - z]
  function poly(points: P[], fill: string) {
    c.fillStyle = fill
    c.beginPath()
    points.forEach(([x, y], i) => (i ? c.lineTo(x, y) : c.moveTo(x, y)))
    c.closePath()
    c.fill()
  }
  function box(
    u: number,
    v: number,
    wide: number,
    deep: number,
    tall: number,
    color: string,
    front: string,
    side: string,
    z = 0,
  ) {
    poly(
      [
        iso(u, v + deep, z),
        iso(u + wide, v + deep, z),
        iso(u + wide, v + deep, z + tall),
        iso(u, v + deep, z + tall),
      ],
      front,
    )
    poly(
      [
        iso(u + wide, v, z),
        iso(u + wide, v + deep, z),
        iso(u + wide, v + deep, z + tall),
        iso(u + wide, v, z + tall),
      ],
      side,
    )
    poly(
      [
        iso(u, v, z + tall),
        iso(u + wide, v, z + tall),
        iso(u + wide, v + deep, z + tall),
        iso(u, v + deep, z + tall),
      ],
      color,
    )
  }
  box(0, 0, 10.3, 4.3, 4, '#c0a781', '#998569', '#827861')
  for (let v = 0.1; v < 4.25; v += 0.36)
    box(0.05, v, 10.2, 0.025, 0.5, '#ac946d', '#ac946d', '#ac946d', 4)
  box(0, 0, 0.16, 4.3, 50, '#c8bb9b', '#c2b499', '#a4a48b', 4)
  box(0, 0, 10.3, 0.14, 50, '#d6c8aa', tone, '#a69e87', 4)
  for (const u of [0.7, 6.5]) {
    box(u, 0.16, 1.75, 0.07, 29, '#e6d9b3', '#eadfbf', '#b1a991', 18)
    box(u + 0.12, 0.24, 1.5, 0.03, 24, '#9bb3ad', '#a4bab1', '#8ca69d', 20)
    box(u + 0.81, 0.28, 0.06, 0.03, 24, '#e3d8b7', '#e3d8b7', '#cfc7aa', 20)
    box(u + 0.1, 0.28, 1.53, 0.03, 1.5, '#e3d8b7', '#e3d8b7', '#cfc7aa', 32)
  }
  for (const u of [2.95, 3.82, 4.69]) {
    box(u, 0.32, 0.81, 0.65, 22, '#a18b6d', '#aa8867', '#8a745d', 4)
    box(u - 0.03, 0.3, 0.87, 0.72, 2, '#c2ab83', '#b09a75', '#8c815f', 26)
  }
  if (place === 'home') {
    box(0.45, 1.4, 2.55, 1.75, 9, '#b5aa82', '#8f856c', '#7a7c68', 4)
    box(0.48, 1.42, 2.5, 1.7, 4, '#e5d4ae', '#cfbd99', '#b6ac89', 13)
    box(1.25, 1.4, 1.74, 1.78, 2, '#8da28d', '#819780', '#728a77', 17)
    box(0.5, 1.65, 0.55, 1.15, 3, '#e9dfc8', '#d9ccb3', '#c5bca5', 17)
  } else {
    for (let i = 0; i < 7; i++) {
      const col = ['#ab7857', '#82927b', '#bdad7e'][i % 3]
      box(3 + i * 0.31, 0.6, 0.22, 0.25, 6 + (i % 3) * 2, col, col, '#777d65', 28)
    }
  }
  const table = place === 'home' ? '#b89970' : '#8d9c86'
  for (const u of [5.5, 7.2])
    for (const v of [1.6, 2.65]) box(u, v, 0.1, 0.1, 17, '#706c56', '#80745e', '#676f59', 4)
  box(5.39, 1.5, 2.05, 1.37, 3, table, '#97876b', '#7b8069', 21)
  box(5.8, 1.87, 0.61, 0.54, 1, '#e5dcc1', '#d3caae', '#a9a68c', 24)
  if (place === 'center' || place === 'campus') {
    box(6.7, 1.9, 0.59, 0.1, 11, '#4e5f54', '#758d81', '#576e62', 24)
  }
  if (place === 'yard' || place === 'market' || place === 'depot') {
    for (let i = 0; i < 3; i++)
      box(8.45, 0.62 + i * 0.58, 0.8, 0.55, 10, '#c8a571', '#b29060', '#9c825a', 4)
    box(8.45, 0.62, 0.8, 0.55, 10, '#d0b082', '#b79768', '#a38a61', 14)
  }
  box(9.2, 2.8, 0.43, 0.43, 7, '#b48662', '#ae7959', '#8d6d53', 4)
  const [x, y] = iso(9.43, 3, 20)
  for (let i = 0; i < 7; i++) {
    c.fillStyle = i % 2 ? '#819670' : '#667e61'
    c.beginPath()
    c.ellipse(x + ((i % 3) - 1) * 4, y - i, 3, 6, i % 2 ? 0.6 : -0.6, 0, 2 * Math.PI)
    c.fill()
  }
}
