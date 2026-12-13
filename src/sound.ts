let context: AudioContext | undefined
let breeze: AudioBufferSourceNode | undefined, timer: number | undefined
export async function ambience(on: boolean) {
  if (!on) {
    breeze?.stop()
    breeze = undefined
    clearInterval(timer)
    await context?.suspend()
    return
  }
  context ??= new AudioContext()
  await context.resume()
  const a = context,
    noise = a.createBuffer(1, a.sampleRate * 2, a.sampleRate),
    data = noise.getChannelData(0)
  let last = 0
  for (let i = 0; i < data.length; i++) {
    last = (last + 0.025 * (Math.random() * 2 - 1)) / 1.025
    data[i] = last * 0.18
  }
  breeze = a.createBufferSource()
  breeze.buffer = noise
  breeze.loop = true
  breeze.connect(a.destination)
  breeze.start()
  const chirp = () => {
    if (a.state !== 'running') return
    const t = a.currentTime,
      osc = a.createOscillator(),
      gain = a.createGain()
    osc.type = 'sine'
    osc.frequency.setValueAtTime(2100 + Math.random() * 900, t)
    osc.frequency.exponentialRampToValueAtTime(3200, t + 0.075)
    gain.gain.setValueAtTime(0.0001, t)
    gain.gain.exponentialRampToValueAtTime(0.014, t + 0.025)
    gain.gain.exponentialRampToValueAtTime(0.0001, t + 0.13)
    osc.connect(gain).connect(a.destination)
    osc.start(t)
    osc.stop(t + 0.14)
  }
  timer = window.setInterval(chirp, 3700)
}
type SpeechEvent = { results: ArrayLike<ArrayLike<{ transcript: string }>> }
interface Recognition {
  lang: string
  interimResults: boolean
  continuous: boolean
  onresult: ((e: SpeechEvent) => void) | null
  onerror: ((e: { error: string }) => void) | null
  onend: (() => void) | null
  start(): void
  abort(): void
}
export function recognizer() {
  const w = window as Window & {
    SpeechRecognition?: new () => Recognition
    webkitSpeechRecognition?: new () => Recognition
  }
  const Recognize = w.SpeechRecognition ?? w.webkitSpeechRecognition
  return Recognize ? new Recognize() : null
}
export function speak(text: string, speed: number): boolean {
  if (!('speechSynthesis' in window)) return false
  const utterance = new SpeechSynthesisUtterance(text)
  utterance.lang = 'ru-RU'
  utterance.rate = speed
  const voice = speechSynthesis.getVoices().find((v) => v.lang.toLowerCase().startsWith('ru'))
  if (voice) utterance.voice = voice
  speechSynthesis.cancel()
  speechSynthesis.speak(utterance)
  return true
}
