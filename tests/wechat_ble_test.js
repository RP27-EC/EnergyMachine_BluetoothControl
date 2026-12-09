const assert = require('assert')
const { CMD, MODE, NUS_SERVICE, NUS_RX, NUS_TX, encodeCommand, decodeStatus } = require('../WeChat_MiniProgram/utils/protocol')

assert.deepStrictEqual(Array.from(new Uint8Array(encodeCommand(CMD.STOP))), [170, 85, 1, 0, 0, 1, 13])
assert.throws(() => encodeCommand(CMD.STOP, 1))
assert.throws(() => encodeCommand(CMD.MODE, 0))
assert.throws(() => encodeCommand(CMD.RESET_ROUND, 256))

const status = Uint8Array.of(0xBB, 0x66, 2, 1, 0x4A, 0xF9, 3, 0xB3, 0x0D)
assert.deepStrictEqual(decodeStatus(status.buffer), {
  mode: MODE.BIG,
  direction: 1,
  rpm: -1718,
  running: true,
  rpmValid: true,
  receivedCommand: false,
  resetting: false,
  color: 0,
  profile: 0
})
status[5] ^= 1
assert.strictEqual(decodeStatus(status.buffer), null)
assert.strictEqual(decodeStatus(status.slice(0, 8).buffer), null)
const { RuneBle } = require('../WeChat_MiniProgram/utils/ble')

function fakeWx() {
  const handlers = {}
  const api = {}
  const events = ['BluetoothDeviceFound', 'BLEConnectionStateChange',
    'BluetoothAdapterStateChange', 'BLECharacteristicValueChange']
  for (const event of events) {
    api['on' + event] = callback => { handlers[event] = callback }
    api['off' + event] = () => { delete handlers[event] }
  }
  for (const method of ['openBluetoothAdapter', 'closeBluetoothAdapter',
    'startBluetoothDevicesDiscovery', 'stopBluetoothDevicesDiscovery',
    'createBLEConnection', 'closeBLEConnection', 'notifyBLECharacteristicValueChange']) {
    api[method] = request => request.success({})
  }
  api.getBLEDeviceServices = request => request.success({ services: [{ uuid: NUS_SERVICE }] })
  api.getBLEDeviceCharacteristics = request => request.success({
    characteristics: [
      { uuid: NUS_RX, properties: { write: true, writeNoResponse: true } },
      { uuid: NUS_TX, properties: { notify: true } }
    ]
  })
  return { api, handlers }
}

async function testBleLifecycle() {
  const { api, handlers } = fakeWx()
  const writes = []
  let found, connection, telemetry
  const callbacks = {
    devices: value => { found = value },
    scanning() {},
    connection: value => { connection = value },
    status: value => { telemetry = value }
  }
  api.writeBLECharacteristicValue = request => { writes.push(request) }
  const ble = new RuneBle(api, callbacks)
  await ble.scan()
  handlers.BluetoothDeviceFound({ devices: [
    { deviceId: 'unknown', name: 'Other', RSSI: -20 },
    { deviceId: 'rune', localName: 'RM_PowerRune', RSSI: -58 }
  ] })
  assert.deepStrictEqual(found, [{ deviceId: 'rune', name: 'RM_PowerRune', rssi: -58 }])
  await ble.connect('rune')
  assert.strictEqual(connection, true)
  status[5] ^= 1
  handlers.BLECharacteristicValueChange({
    deviceId: 'rune', serviceId: NUS_SERVICE, characteristicId: NUS_TX, value: status.buffer
  })
  assert.strictEqual(telemetry.rpm, -1718)

  const mode = ble.send(CMD.MODE, MODE.SMALL)
  const start = assert.rejects(ble.send(CMD.START), { cancelled: true })
  const stop = ble.send(CMD.STOP)
  await start
  assert.deepStrictEqual(writes.map(entry => new Uint8Array(entry.value)[2]), [CMD.MODE])
  writes[0].success({})
  await mode
  assert.deepStrictEqual(writes.map(entry => new Uint8Array(entry.value)[2]), [CMD.MODE, CMD.STOP])
  writes[1].success({})
  await stop

  handlers.BLEConnectionStateChange({ deviceId: 'rune', connected: false })
  assert.strictEqual(connection, false)
  await assert.rejects(ble.send(CMD.START))
  await ble.connect('rune')
  assert.strictEqual(writes.length, 2)

  let close
  api.closeBLEConnection = request => { close = request }
  const closing = ble.disconnect()
  const reconnecting = ble.connect('rune')
  await Promise.resolve()
  assert.strictEqual(ble.deviceId, null)
  handlers.BLEConnectionStateChange({ deviceId: 'rune', connected: false })
  close.success({})
  await closing
  await reconnecting
  assert.strictEqual(connection, true)
  api.closeBLEConnection = request => request.success({})
  ble.dispose()

  const pendingApi = fakeWx().api
  let pendingOpen, scans = 0, closed = 0
  pendingApi.openBluetoothAdapter = request => { pendingOpen = request }
  pendingApi.startBluetoothDevicesDiscovery = request => { scans += 1; request.success({}) }
  pendingApi.closeBluetoothAdapter = request => { closed += 1; request.success({}) }
  const leavingPage = new RuneBle(pendingApi, callbacks)
  const pendingScan = assert.rejects(leavingPage.scan(), { cancelled: true })
  leavingPage.dispose()
  pendingOpen.success({})
  await pendingScan
  assert.strictEqual(scans, 0)
  assert.strictEqual(closed, 1)
}

testBleLifecycle().then(() => console.log('Mini Program protocol, STOP queue priority and reconnect passed'))
  .catch(error => { console.error(error); process.exitCode = 1 })
