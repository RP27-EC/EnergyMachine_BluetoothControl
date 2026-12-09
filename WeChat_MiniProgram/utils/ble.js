const {
  CMD, DEVICE_PREFIX, NUS_SERVICE, NUS_RX, NUS_TX, encodeCommand, decodeStatus
} = require('./protocol')

function sameUuid(a, b) {
  return typeof a === 'string' && a.toUpperCase() === b.toUpperCase()
}

function cancelled(message = '蓝牙连接已断开') {
  return Object.assign(new Error(message), { cancelled: true })
}

class RuneBle {
  constructor(api, callbacks) {
    this.api = api
    this.callbacks = callbacks
    this.devices = new Map()
    this.queue = []
    this.session = 0

    this.onDevice = ({ devices }) => {
      if (!this.scanning) return
      devices.forEach(device => {
        const name = [device.localName, device.name].find(value =>
          typeof value === 'string' && value.indexOf(DEVICE_PREFIX) === 0)
        if (name && device.deviceId) {
          this.devices.set(device.deviceId, { deviceId: device.deviceId, name, rssi: device.RSSI })
        }
      })
      this.callbacks.devices(Array.from(this.devices.values()).sort((a, b) => b.rssi - a.rssi))
    }
    this.onConnection = event => {
      if (event.deviceId === this.deviceId && !event.connected) this.clearLink()
    }
    this.onAdapter = event => {
      if (!event.available) {
        this.opened = false
        this.scanning = false
        this.clearLink()
        this.callbacks.scanning(false)
      }
    }
    this.onValue = event => {
      const link = this.link
      if (!link || event.deviceId !== link.deviceId || !sameUuid(event.serviceId, link.serviceId) ||
          !sameUuid(event.characteristicId, link.txId)) return
      const status = decodeStatus(event.value)
      if (status) this.callbacks.status(status)
    }

    api.onBluetoothDeviceFound(this.onDevice)
    api.onBLEConnectionStateChange(this.onConnection)
    api.onBluetoothAdapterStateChange(this.onAdapter)
    api.onBLECharacteristicValueChange(this.onValue)
  }

  call(method, args = {}) {
    return new Promise((resolve, reject) => this.api[method]({
      ...args, success: resolve, fail: reject
    }))
  }

  async open() {
    if (this.disposed) throw cancelled()
    if (this.opened) return
    if (!this.opening) {
      this.opening = this.call('openBluetoothAdapter').then(async () => {
        if (this.disposed) {
          await this.call('closeBluetoothAdapter').catch(() => {})
          throw cancelled()
        }
        this.opened = true
      }).finally(() => { this.opening = null })
    }
    await this.opening
  }

  async scan() {
    if (this.scanning) return
    await this.open()
    if (this.scanning || this.deviceId || this.disposed) return
    this.devices.clear()
    this.callbacks.devices([])
    this.scanning = true
    this.callbacks.scanning(true)
    try {
      await this.call('startBluetoothDevicesDiscovery', {
        services: [NUS_SERVICE],
        allowDuplicatesKey: true
      })
      if (this.disposed) await this.call('stopBluetoothDevicesDiscovery').catch(() => {})
    } catch (error) {
      this.scanning = false
      this.callbacks.scanning(false)
      throw error
    }
  }

  async stopScan() {
    if (!this.scanning) return
    this.scanning = false
    if (!this.disposed) this.callbacks.scanning(false)
    await this.call('stopBluetoothDevicesDiscovery').catch(() => {})
  }

  async connect(deviceId) {
    if (this.closing) await this.closing
    if (this.deviceId || this.disposed) throw new Error('蓝牙连接正在使用')
    const session = ++this.session
    this.deviceId = deviceId
    const check = () => {
      if (session !== this.session) throw cancelled()
    }

    try {
      await this.stopScan()
      await this.open()
      check()
      await this.call('createBLEConnection', { deviceId, timeout: 10000 })
      check()
      const { services } = await this.call('getBLEDeviceServices', { deviceId })
      check()
      const service = services.find(item => sameUuid(item.uuid, NUS_SERVICE))
      if (!service) throw new Error('找不到能量机关 NUS 服务')
      const serviceId = service.uuid
      const { characteristics } = await this.call('getBLEDeviceCharacteristics', { deviceId, serviceId })
      check()
      const rx = characteristics.find(item => sameUuid(item.uuid, NUS_RX))
      const tx = characteristics.find(item => sameUuid(item.uuid, NUS_TX))
      if (!rx || !tx || (!rx.properties.write && !rx.properties.writeNoResponse) ||
          !tx.properties.notify) throw new Error('设备的蓝牙特征值不匹配')

      await this.call('notifyBLECharacteristicValueChange', {
        state: true, deviceId, serviceId, characteristicId: tx.uuid
      })
      check()
      this.link = {
        deviceId, serviceId, rxId: rx.uuid, txId: tx.uuid, linkedAt: Date.now(),
        writeType: rx.properties.write ? 'write' : 'writeNoResponse'
      }
      this.callbacks.connection(true)
    } catch (error) {
      if (session === this.session) this.clearLink()
      await this.closeConnection(deviceId)
      throw error
    }
  }

  clearLink() {
    ++this.session
    this.deviceId = null
    this.link = null
    this.queue.splice(0).forEach(item => item.reject(cancelled()))
    if (!this.disposed) this.callbacks.connection(false)
  }

  closeConnection(deviceId) {
    if (!this.closing) {
      this.closing = this.call('closeBLEConnection', { deviceId }).catch(() => {})
        .finally(() => { this.closing = null })
    }
    return this.closing
  }

  async disconnect() {
    const deviceId = this.deviceId
    this.clearLink()
    if (deviceId) await this.closeConnection(deviceId)
  }

  send(command, parameter) {
    if (!this.link) return Promise.reject(new Error('请先连接能量机关'))
    return new Promise((resolve, reject) => {
      const value = encodeCommand(command, parameter)
      if (command === CMD.STOP) {
        this.queue.splice(0).forEach(item => item.reject(cancelled('已取消待发指令')))
      } else if (this.queue.length >= 4) {
        reject(new Error('正在发送，请稍后重试'))
        return
      }
      this.queue.push({ command, value, resolve, reject })
      void this.drain()
    })
  }

  async drain() {
    if (this.writing) return
    this.writing = true
    while (this.link && this.queue.length) {
      const { command, value, resolve, reject } = this.queue.shift()
      const { deviceId, serviceId, rxId, writeType, linkedAt } = this.link
      const session = this.session
      const args = { deviceId, serviceId, characteristicId: rxId, value }
      try {
        try {
          await this.call('writeBLECharacteristicValue', { ...args, writeType })
        } catch (error) {
          if (session !== this.session) throw cancelled()
          if (error.errCode === 10007) {
            // Older clients may require the platform-selected write mode.
            await this.call('writeBLECharacteristicValue', args)
          } else if (error.errCode === 10008 && command === CMD.STOP && Date.now() - linkedAt < 350) {
            // Some Android clients report busy immediately after enabling notifications.
            await new Promise(resolveDelay => setTimeout(resolveDelay, 120))
            if (session !== this.session) throw cancelled()
            await this.call('writeBLECharacteristicValue', { ...args, writeType })
          } else {
            throw error
          }
        }
        if (session !== this.session) throw cancelled()
        resolve()
      } catch (error) {
        reject(error)
      }
    }
    this.writing = false
  }

  dispose() {
    this.disposed = true
    const handlers = {
      offBluetoothDeviceFound: this.onDevice,
      offBLEConnectionStateChange: this.onConnection,
      offBluetoothAdapterStateChange: this.onAdapter,
      offBLECharacteristicValueChange: this.onValue
    }
    Object.keys(handlers).forEach(key => {
      if (typeof this.api[key] === 'function') this.api[key](handlers[key])
    })
    void this.stopScan()
    void this.disconnect()
    if (this.opened) void this.call('closeBluetoothAdapter').catch(() => {})
  }
}

module.exports = { RuneBle }
