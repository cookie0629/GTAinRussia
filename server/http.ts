import { createServer } from 'node:http'
import { readFile, stat } from 'node:fs/promises'
import { resolve, extname, sep } from 'node:path'
import { gameApi } from './api.ts'
const root = resolve('dist')
try {
  await stat(resolve(root, 'index.html'))
} catch {
  console.error('请先运行 npm run build')
  process.exit(1)
}
const api = gameApi()
const types: Record<string, string> = {
  '.html': 'text/html; charset=utf-8',
  '.css': 'text/css',
  '.js': 'text/javascript',
  '.png': 'image/png',
  '.webp': 'image/webp',
  '.ico': 'image/x-icon',
  '.wav': 'audio/wav',
}
const app = createServer((req, res) => {
  void api.middleware(req, res, async () => {
    try {
      const url = new URL(req.url || '/', 'http://localhost')
      const file = resolve(
        root,
        '.' + decodeURIComponent(url.pathname === '/' ? '/index.html' : url.pathname),
      )
      if (!file.startsWith(root + sep)) {
        res.writeHead(403)
        res.end()
        return
      }
      const data = await readFile(file)
      res.writeHead(200, { 'Content-Type': types[extname(file)] || 'application/octet-stream' })
      res.end(data)
    } catch {
      res.writeHead(404)
      res.end()
    }
  })
})
app.on('close', api.close)
app.listen(Number(process.env.PORT || 4173), process.env.HOST || '127.0.0.1', () =>
  console.log(
    'Свои люди · http://' +
      (process.env.HOST || '127.0.0.1') +
      ':' +
      (app.address() as { port: number }).port,
  ),
)
