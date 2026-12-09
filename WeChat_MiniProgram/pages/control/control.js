const { CMD, MODE } = require('../../utils/protocol')
const { RuneBle } = require('../../utils/ble')

const modeNames = ['待机', '小符', '大符', '灯光自检']
const smallProfiles = ['限时换靶', '不限时换靶', '单点训练']
const bigProfiles = ['双目标', '单目标']
const errorMessages = {
  10001: '请开启手机蓝牙并授予微信蓝牙权限',
  10002: '找不到设备，请重新扫描',
  10003: '连接失败，请靠近设备后重试',
  10006: '连接已断开，请重新连接',
  10008: '蓝牙通信失败，请重试',
  10012: '连接超时，请重试'
}

Page({
  data: {
    cmd: CMD,
    modes: [
      { id: MODE.SMALL, text: '小符' },
      { id: MODE.BIG, text: '大符' },
      { id: MODE.RGB_TEST, text: '灯光自检' }
    ],
    masks: ['全环', '屏蔽 1–3 环', '屏蔽 1–6 环'],
    devices: [],
    ready: false,
    connecting: false,
    scanning: false,
    lastDevice: '',
    deviceName: '',
    status: null,
    modeName: '—',
    profileNames: [],
    stale: true,
    fault: '',
    transfer: '等待连接',
    stopPending: false
  },

  onLoad() {
    this.ble = new RuneBle(wx, {
      devices: devices => this.setData({ devices }),
      scanning: scanning => this.setData({ scanning }),
      connection: ready => {
        this.lastStatusAt = 0
        this.stopSentAt = 0
        this.stopDeadline = 0
        this.setData({
          ready, status: null, stale: true, modeName: '—',
          profileNames: [], stopPending: false,
          transfer: ready ? '等待 C 板状态' : '蓝牙已断开'
        })
      },
      status: status => {
        this.lastStatusAt = Date.now()
        const stopped = this.stopSentAt && status.mode === MODE.STANDBY && !status.running
        if (stopped) {
          this.stopSentAt = 0
          this.stopDeadline = 0
        }
        this.setData({
          status,
          stale: false,
          modeName: modeNames[status.mode],
          profileNames: status.mode === MODE.SMALL ? smallProfiles :
            (status.mode === MODE.BIG ? bigProfiles : []),
          ...(stopped ? { stopPending: false, transfer: '已收到 C 板待机状态' } : {})
        })
      }
    })
    this.timer = setInterval(() => {
      const now = Date.now()
      if (this.data.ready && this.lastStatusAt && now - this.lastStatusAt > 1200 && !this.data.stale) {
        this.setData({ stale: true })
      }
      if (this.stopDeadline && now >= this.stopDeadline) {
        this.stopDeadline = 0
        this.setData({ stopPending: false, transfer: '停止尚未收到 C 板确认，可重试' })
      }
    }, 250)
  },

  onUnload() {
    clearInterval(this.timer)
    this.ble.dispose()
  },

  showError(error) {
    if (!error.cancelled) {
      this.setData({ fault: errorMessages[error.errCode] || error.message || error.errMsg || '蓝牙操作失败' })
    }
  },

  async toggleScan() {
    if (this.data.connecting || this.data.ready) return
    this.setData({ fault: '' })
    try {
      if (this.data.scanning) await this.ble.stopScan()
      else await this.ble.scan()
    } catch (error) {
      this.showError(error)
    }
  },

  chooseDevice(event) {
    const { id, name } = event.currentTarget.dataset
    return this.connect(id, name)
  },

  reconnect() {
    return this.connect(this.data.lastDevice, this.data.deviceName)
  },

  async connect(id, name) {
    if (!id || this.data.connecting || this.data.ready) return
    this.setData({ connecting: true, lastDevice: id, deviceName: name, fault: '' })
    try {
      await this.ble.connect(id)
    } catch (error) {
      this.showError(error)
    } finally {
      this.setData({ connecting: false })
    }
  },

  disconnect() {
    return this.ble.disconnect()
  },

  async control(event) {
    if (!this.data.ready || this.data.stopPending) return
    const { command, value } = event.currentTarget.dataset
    this.setData({ fault: '', transfer: '正在发送' })
    try {
      await this.ble.send(Number(command), Number(value || 0))
      if (!this.data.stopPending) this.setData({ transfer: '指令已写入蓝牙' })
    } catch (error) {
      if (!error.cancelled) {
        this.setData({ transfer: '发送失败' })
        this.showError(error)
      }
    }
  },

  async stop() {
    if (!this.data.ready || this.data.stopPending) return
    this.stopSentAt = 0
    this.stopDeadline = 0
    this.setData({ fault: '', stopPending: true, transfer: '正在发送停止指令' })
    try {
      await this.ble.send(CMD.STOP)
      this.stopSentAt = Date.now()
      this.stopDeadline = this.stopSentAt + 1800
      this.setData({ transfer: '停止已发送，等待 C 板确认' })
    } catch (error) {
      if (error.cancelled) return
      this.setData({ stopPending: false, transfer: '停止发送失败' })
      this.showError(error)
    }
  }
})
