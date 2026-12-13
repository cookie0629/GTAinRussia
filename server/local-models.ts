import { spawn, type ChildProcess } from 'node:child_process'
import { randomBytes } from 'node:crypto'
import { existsSync } from 'node:fs'
import { join } from 'node:path'
import { fileURLToPath } from 'node:url'
import { setTimeout as delay } from 'node:timers/promises'

export function installedModels() {
  for (const base of ['../models/', '../.local/models/', '../../../../.local/models/']) {
    const dir = fileURLToPath(new URL(base, import.meta.url))
    if (
      existsSync(join(dir, 'whisper.bin')) &&
      existsSync(join(dir, 'whisper/Release/whisper-cli.exe'))
    )
      return dir
  }
}

export class LocalModels {
  root: string
  server?: ChildProcess
  port = 0
  key = randomBytes(24).toString('hex')
  constructor(root: string) {
    this.root = root
  }
  get canChat() {
    return (
      existsSync(join(this.root, 'llama/llama-server.exe')) &&
      existsSync(join(this.root, 'qwen.gguf'))
    )
  }
  close() {
    this.server?.kill()
    this.server = undefined
  }
  // Only start the local process. The first conversation and its scripted
  // greeting can proceed while the weights are being loaded.
  warm() {
    if (this.canChat && !this.server) {
      this.port = 30000 + Math.floor(Math.random() * 16000)
      const gpu =
        existsSync(join(this.root, 'vulkan/llama-server.exe')) && process.env.CITY_GPU !== 'off'
      const proc = spawn(
        join(this.root, gpu ? 'vulkan/llama-server.exe' : 'llama/llama-server.exe'),
        [
          '-m',
          join(this.root, 'qwen.gguf'),
          '--host',
          '127.0.0.1',
          '--port',
          String(this.port),
          '--api-key',
          this.key,
          '--no-webui',
          '--reasoning',
          'off',
          '-c',
          '4096',
          '-np',
          '1',
          '-t',
          '6',
          '-tb',
          '8',
          '-ngl',
          gpu ? '99' : '0',
        ],
        { windowsHide: true, stdio: 'ignore' },
      )
      this.server = proc
      const clear = () => {
        if (this.server === proc) this.server = undefined
      }
      proc.once('error', clear)
      proc.once('exit', clear)
    }
  }
  async chat(body: Record<string, unknown>, signal: AbortSignal) {
    if (!this.canChat) throw Error('本地对话模型未安装。')
    this.warm()
    const url = 'http://127.0.0.1:' + this.port
    const headers = { Authorization: 'Bearer ' + this.key, 'Content-Type': 'application/json' }
    for (let index = 0; index < 120 && this.server; index++) {
      signal.throwIfAborted()
      const ok = await fetch(url + '/v1/models', { headers, signal, redirect: 'error' })
        .then((r) => r.ok)
        .catch(() => false)
      if (ok) {
        return await fetch(url + '/v1/chat/completions', {
          headers,
          signal,
          method: 'POST',
          redirect: 'error',
          body: JSON.stringify({
            ...body,
            model: 'qwen',
            max_tokens: 125,
            temperature: 0.45,
            chat_template_kwargs: { enable_thinking: false },
          }),
        })
      }
      await delay(180, undefined, { signal })
    }
    throw Error('对话模型尚未就绪。')
  }
  recognize(audio: Buffer, signal: AbortSignal) {
    return new Promise<string>((resolve, reject) => {
      const command = join(this.root, 'whisper/Release/whisper-cli.exe')
      const proc = spawn(
        command,
        [
          '-m',
          join(this.root, 'whisper.bin'),
          '-l',
          'ru',
          '-t',
          '4',
          '-np',
          '-nt',
          '-otxt',
          '-of',
          '-',
          '-f',
          '-',
        ],
        { windowsHide: true, signal, timeout: 15000, stdio: ['pipe', 'pipe', 'ignore'] },
      )
      let line = ''
      proc.stdout.setEncoding('utf8').on('data', (part) => {
        line += part
      })
      proc.stdin.on('error', reject)
      proc.on('error', reject)
      proc.once('close', (code) => {
        if (code || !/[а-яё]/i.test(line) || line.length > 600)
          reject(Error('没有听清俄语，请重试或按 Enter 打字。'))
        else resolve(line.trim())
      })
      proc.stdin.end(audio)
    })
  }
}
