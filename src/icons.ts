const paths: Record<string, string> = {
  city: 'M3 20V9l6-3v14m0-13 7-4v17m0-9 5 2v7M2 21h20M5 11v1m0 3v1m7-8v1m0 3v1m0 3v1m6-2v2',
  walk: 'M14 4a1.6 1.6 0 1 0 0 .1M7 13l4-5 4 1 2 4 3 1m-8-5-2 7-5 5m6-7 4 3 1 5',
  map: 'm3 5 6-2 6 3 6-2v15l-6 2-6-3-6 2V5Zm6-2v15m6-12v15',
  book: 'M3 4c4-1 6 0 9 2 3-2 6-3 9-2v15c-3-1-6 0-9 2-3-2-6-3-9-2V4Zm9 2v15',
  users:
    'M15 20v-2a5 5 0 0 0-10 0v2m11-7a4 4 0 0 1 4 4v3M10 3a4 4 0 1 0 .1 0m6 1a3.5 3.5 0 0 1 0 7',
  sound: 'M3 9h4l5-5v16l-5-5H3V9Zm13-2a7 7 0 0 1 0 10m3-13a11 11 0 0 1 0 16',
  mute: 'M3 9h4l5-5v16l-5-5H3V9Zm13 0 5 6m0-6-5 6',
  settings:
    'm10 3 4 0 1 3 3 1 2 2-1 3 1 3-2 2-3 1-1 3h-4l-1-3-3-1-2-2 1-3-1-3 2-2 3-1 1-3Zm2 6a3 3 0 1 0 .1 0',
  pin: 'M20 10c0 6-8 12-8 12S4 16 4 10a8 8 0 1 1 16 0Zm-8-3a3 3 0 1 0 .1 0',
  sun: 'M12 7a5 5 0 1 0 .1 0M12 1v3m0 16v3M1 12h3m16 0h3M4 4l2 2m12 12 2 2m0-16-2 2M6 18l-2 2',
  wallet: 'M3 7V5l14-3v5M3 7h18v13H3V7Zm18 5h-6v4h6m-4-2h.1',
  flag: 'M5 22V3m0 1c5-4 9 3 15-1v10c-6 4-10-3-15 0',
  key: 'M14 13a5.5 5.5 0 1 0-3-3L2 19v3h4v-3h3v-3l5-3Zm3-7h.01',
  arrow: 'M4 12h15m-6-6 6 6-6 6',
  chev: 'm9 5 7 7-7 7',
  down: 'm6 9 6 6 6-6',
  audio: 'M3 11v2m4-7v12m5-15v18m5-15v12m4-8v4',
  play: 'm8 4 12 8-12 8V4Z',
  pause: 'M8 4v16m8-16v16',
  home: 'm2 11 10-8 10 8m-17-2v12h14V9m-10 12v-8h6v8',
  check: 'm4 12 5 5L20 6',
  clock: 'M12 3a9 9 0 1 0 .1 0M12 6v6l4 2',
  chat: 'M3 4h18v13H9l-6 4V4Z',
  mic: 'M9 5a3 3 0 0 1 6 0v6a3 3 0 0 1-6 0V5Zm-4 5v1a7 7 0 0 0 14 0v-1m-7 8v4m-4 0h8',
  close: 'm5 5 14 14M19 5 5 19',
  plus: 'M4 12h16m-8-8v16',
  minus: 'M4 12h16',
  send: 'm3 3 18 9-18 9 4-9-4-9Zm4 9h14',
  bag: 'M4 8h16v13H4V8Zm4 0V6a4 4 0 0 1 8 0v2',
  case: 'M3 7h18v14H3V7Zm5 0V4h8v3M3 12c6 3 12 3 18 0m-9 0v4',
  truck: 'M2 5h12v12H2V5Zm12 5h4l4 5v2h-8M6 16a2 2 0 1 0 .1 0m12 0a2 2 0 1 0 .1 0',
  gift: 'M3 9h18v4H3V9Zm2 4v8h14v-8m-7-4v12m0-12C4 9 5 1 9 3c2 1 3 4 3 6Zm0 0c8 0 7-8 3-6-2 1-3 4-3 6Z',
  bus: 'M4 5q8-4 16 0v13H4V5Zm0 7h16m-13 6v3m10-3v3m-10-6h1m8 0h1',
  moon: 'M20 14A8 8 0 0 1 10 4a9 9 0 1 0 10 10Z',
  expand: 'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',
  headphones: 'M3 15v-3a9 9 0 0 1 18 0v3m-18-2h4v7H3v-7Zm14 0h4v7h-4v-7Z',
  target: 'M12 3a9 9 0 1 0 .1 0m-.1 5a4 4 0 1 0 .1 0',
  language: 'M2 5h12M8 2v3M5 7c1 4 4 7 8 9m-1-11c-1 5-4 9-9 12m11 4 4-11 4 11m-6-4h5',
  save: 'M3 3h15l3 3v15H3V3Zm4 0v6h9V3m-9 18v-8h10v8',
  leaf: 'M4 18C0 8 11 2 21 3c1 9-5 18-15 15m-3 4 13-13',
}
export const icon = (name: string, size = 18) =>
  '<svg aria-hidden="true" width="' +
  size +
  '" height="' +
  size +
  '" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.65" stroke-linecap="round" stroke-linejoin="round"><path d="' +
  (paths[name] || paths.flag) +
  '"/></svg>'
