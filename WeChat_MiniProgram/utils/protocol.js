const DEVICE_PREFIX = 'RM_PowerRune'
const NUS_SERVICE = '6E400001-B5A3-F393-E0A9-E50E24DCCA9E'
const NUS_RX = '6E400002-B5A3-F393-E0A9-E50E24DCCA9E'
const NUS_TX = '6E400003-B5A3-F393-E0A9-E50E24DCCA9E'

const CMD = Object.freeze({
  STOP: 1,
  MODE: 2,
  START: 3,
  DIRECTION: 4,
  PROFILE: 5,
  COLOR: 6,
  RING_MASK: 7,
  RESET_ROUND: 8
})
const MODE = Object.freeze({ STANDBY: 0, SMALL: 1, BIG: 2, RGB_TEST: 3 })
const limits = {
  [CMD.STOP]: [0, 0],
  [CMD.MODE]: [MODE.SMALL, MODE.RGB_TEST],
  [CMD.START]: [0, 0],
  [CMD.DIRECTION]: [0, 1],
  [CMD.PROFILE]: [0, 2],
  [CMD.COLOR]: [0, 1],
  [CMD.RING_MASK]: [0, 2],
  [CMD.RESET_ROUND]: [0, 0]
}

function checksum(bytes) {
  let result = 0
  for (let i = 2; i < bytes.length - 2; i += 1) result ^= bytes[i]
  return result
}

function encodeCommand(command, parameter = 0) {
  const range = limits[command]
  if (!Number.isInteger(command) || !range || !Number.isInteger(parameter) ||
      parameter < range[0] || parameter > range[1]) {
    throw new RangeError('指令或参数无效')
  }
  const frame = Uint8Array.of(0xAA, 0x55, command, parameter, 0, 0, 0x0D)
  frame[5] = checksum(frame)
  return frame.buffer
}

function decodeStatus(buffer) {
  if (!(buffer instanceof ArrayBuffer) || buffer.byteLength !== 9) return null
  const frame = new Uint8Array(buffer)
  const mode = frame[2]
  const direction = frame[3]
  if (frame[0] !== 0xBB || frame[1] !== 0x66 || frame[8] !== 0x0D ||
      frame[7] !== checksum(frame) || mode > MODE.RGB_TEST || direction > 1) return null
  const flags = frame[6]
  return {
    mode,
    direction,
    rpm: new DataView(buffer).getInt16(4, true),
    running: Boolean(flags & 1),
    rpmValid: Boolean(flags & 2),
    receivedCommand: Boolean(flags & 4),
    resetting: Boolean(flags & 8),
    color: (flags >> 4) & 1,
    profile: (flags >> 5) & 3
  }
}

module.exports = { CMD, MODE, DEVICE_PREFIX, NUS_SERVICE, NUS_RX, NUS_TX, encodeCommand, decodeStatus }
