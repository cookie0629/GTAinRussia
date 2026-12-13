import { chromium } from 'playwright-core'
import assert from 'node:assert/strict'
import { existsSync, mkdirSync } from 'node:fs'
const binary =
  process.env.CHROME_PATH ||
  [
    process.env.PROGRAMFILES + '/Google/Chrome/Application/chrome.exe',
    process.env['ProgramFiles(x86)'] + '/Microsoft/Edge/Application/msedge.exe',
    '/usr/bin/chromium',
    '/usr/bin/google-chrome',
  ].find(existsSync)
if (!binary) throw new Error('Set CHROME_PATH to the installed Chrome or Edge executable.')
const browser = await chromium.launch({ executablePath: binary, headless: true })
try {
  const ctx = await browser.newContext({
    viewport: { width: 1440, height: 960 },
    deviceScaleFactor: 1,
  })
  // Simulate only the browser's recognition result; the game still runs its real edit/send path.
  await ctx.addInitScript(() => {
    window.SpeechRecognition = class {
      start() {
        setTimeout(() => {
          this.onresult?.({ results: [[{ transcript: 'Почему для вас это важно' }]] })
          this.onend?.()
        }, 50)
      }
      abort() {
        this.onend?.()
      }
    }
  })
  const page = await ctx.newPage(),
    errors = []
  page.on('pageerror', (e) => errors.push(e.message))
  await page.goto(process.env.GAME_URL || 'http://127.0.0.1:4173')
  await page.locator('#save-state').filter({ hasText: '进度已保存' }).waitFor()
  await page.waitForFunction(() => document.querySelectorAll('#game canvas').length === 1)
  mkdirSync('.local/qa', { recursive: true })
  await page.screenshot({ path: '.local/qa/street.png', fullPage: true })
  await page.getByRole('button', { name: '播放房东语音' }).click()
  await page.getByRole('button', { name: '暂停房东语音' }).waitFor()
  await page.getByRole('button', { name: '前往目标' }).click()
  await page.getByRole('heading', { name: '街头对话' }).waitFor()
  const say = async (id) => {
    await page.locator('[data-act="sample:' + id + '"]').click()
    await page.getByRole('button', { name: '发送俄语回应' }).click()
    await page.waitForFunction(
      () => !document.getElementById('modal-inner').classList.contains('pending'),
    )
    await page.waitForTimeout(80)
  }
  await say('key')
  await say('offer')
  await say('promise')
  await page.getByRole('button', { name: '关闭窗口' }).click()
  await page.reload()
  await page.getByRole('heading', { name: '院子里的第一晚' }).waitFor()
  await page.getByRole('button', { name: '前往目标' }).click()
  await page.getByRole('button', { name: '休息到明早' }).click()
  await page.getByRole('heading', { name: '有人找你' }).waitFor()
  await page.locator('#nearby [data-act="go:lena"]').click()
  await page.getByText('Вы пришли, как обещали!', { exact: false }).first().waitFor()
  await say('carry')
  await page.getByRole('button', { name: '关闭窗口' }).click()
  await page.keyboard.press('m')
  await page.locator('[data-act="travel:campus"]').click()
  await page.locator('#d-zh').filter({ hasText: '大学区' }).waitFor()
  await page.locator('#nearby [data-act="go:sonya"]').click()
  await page.locator('#chat-level').selectOption('B2–C1')
  await page.getByRole('button', { name: '俄语语音输入' }).click()
  await page.waitForFunction(
    () => document.getElementById('draft')?.value === 'Почему для вас это важно',
  )
  await page.locator('#draft').fill('Почему для вас это важно?')
  await page.locator('#draft').press('Enter')
  await page.getByText('Я обещала музыкантам гонорар.', { exact: false }).first().waitFor()
  await page.screenshot({ path: '.local/qa/dialogue.png', fullPage: true })
  await page.keyboard.press('Escape')
  await page.setViewportSize({ width: 390, height: 844 })
  await page.screenshot({ path: '.local/qa/phone.png', fullPage: true })
  assert.equal(await page.evaluate(() => document.documentElement.scrollWidth > innerWidth), false)
  await page.setViewportSize({ width: 1440, height: 960 })
  const close = async () => {
    if (await page.locator('#modal').evaluate((m) => m.open)) {
      await page.getByRole('button', { name: '关闭窗口' }).click()
      await page.waitForFunction(() => !document.getElementById('modal').open)
    }
  }
  const travel = async (id) => {
    await close()
    await page.getByRole('button', { name: '城市地图', exact: true }).click()
    await page.locator('[data-act="travel:' + id + '"]').click()
    await page.waitForFunction(() => !document.getElementById('modal').open)
  }
  const talk = async (p) => {
    await page.locator('#nearby [data-act="go:' + p + '"]').click()
    await page.getByRole('heading', { name: '街头对话' }).waitFor()
  }
  const rest = async () => {
    await travel('yard')
    // Click the apartment's map label and walk to its doorway.
    await page
      .locator('#game canvas')
      .click({
        position: await page
          .locator('#game canvas')
          .evaluate((canvas) => ({
            x: ((435 + (2.2 - 4.05) * 36) * canvas.clientWidth) / 1040,
            y: ((135 + (2.2 + 4.05) * 16 - 20) * canvas.clientHeight) / 640,
          })),
      })
    await page.getByRole('button', { name: '休息到明早' }).click()
    await page.waitForFunction(() => !document.getElementById('modal').open)
  }
  await talk('sonya')
  await page.locator('#chat-level').selectOption('A2')
  await say('work')
  await say('confirm')
  await say('finish')
  await say('upgrade')
  await rest()
  await travel('campus')
  await talk('sonya')
  await say('work')
  await say('confirm')
  await say('finish')
  await travel('center')
  await talk('irina')
  await say('lease-culture')
  await rest()
  await travel('river')
  await talk('irina')
  await say('split')
  await say('operate')
  await close()
  await page.getByRole('button', { name: '生活手账', exact: true }).click()
  await page.getByText('分时共享店铺，经营净收入', { exact: false }).first().waitFor()
  await page.getByText('开店结算：完成', { exact: false }).first().waitFor()
  assert.deepEqual(errors, [])
  console.log(
    'Browser OK: map, recorded Russian audio, pathfinding, assisted/free dialogue, reload, overnight promise, travel, responsive layout, simulated dictation/edit, two career orders, equipment, lease, opening conflict and business settlement.',
  )
} finally {
  await browser.close()
}
