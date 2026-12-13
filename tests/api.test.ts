import test from 'node:test'
import assert from 'node:assert/strict'
import { createServer } from 'node:http'
import { join } from 'node:path'
import { tmpdir } from 'node:os'
import { mkdtemp, rm } from 'node:fs/promises'
import { gameApi } from '../server/api.ts'

test('HTTP save survives a restart, concurrent tabs cannot repeat rewards, and anonymous sessions are isolated', async () => {
  const folder = await mkdtemp(join(tmpdir(), 'svoi-api-'))
  async function start() {
    const api = gameApi(folder),
      srv = createServer(
        (q, r) =>
          void api.middleware(q, r, () => {
            r.writeHead(404)
            r.end()
          }),
      )
    await new Promise<void>((ok) => srv.listen(0, '127.0.0.1', ok))
    return {
      url: 'http://127.0.0.1:' + (srv.address() as { port: number }).port,
      close: async () => {
        await new Promise<void>((ok, no) => srv.close((e) => (e ? no(e) : ok())))
        api.close()
      },
    }
  }
  let server = await start()
  try {
    const res = await fetch(server.url + '/api/state'),
      cookie = res.headers.get('set-cookie')!.split(';')[0]
    const post = (revision: number, choice: string) =>
      fetch(server.url + '/api/action', {
        method: 'POST',
        headers: { cookie, 'content-type': 'application/json' },
        body: JSON.stringify({ revision, action: { type: 'say', person: 'lena', choice } }),
      })
    assert.equal((await post(0, 'key')).status, 200)
    assert.equal((await post(1, 'offer')).status, 200)
    const two = await Promise.all([post(2, 'carry'), post(2, 'carry')])
    assert.deepEqual(two.map((r) => r.status).sort(), [200, 409])
    await server.close()
    server = await start()
    const saved = (await (await fetch(server.url + '/api/state', { headers: { cookie } })).json())
      .state
    assert.equal(saved.revision, 3)
    assert.equal(saved.money, 2090)
    assert.equal(saved.key, true)
    const isolated = (await (await fetch(server.url + '/api/state')).json()).state
    assert.equal(isolated.key, false)
    assert.equal(isolated.money, 1850)
    const denied = await fetch(server.url + '/api/action', {
      method: 'POST',
      headers: { cookie, origin: 'https://example.org' },
      body: '{}',
    })
    assert.equal(denied.status, 403)
  } finally {
    await server.close()
    await rm(folder, { recursive: true, force: true })
  }
})
