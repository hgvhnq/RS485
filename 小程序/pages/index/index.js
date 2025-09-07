/**
 * 485主机 · 小程序前端（index.js 完整版 · 支持批量合并下发）
 * 核心增强：
 *  - 发送队列自动把多条待发指令合并为一包 params 一次下发（配合设备端一次收多键）
 *  - 其它：轮询/乐观更新/动态丢弃/重发直到一致 保持原有策略
 */

const { PRODUCT_ID, DEVICE_NAME, ONE_NET_HOST, POLL_MS, headers } = require('../../utils/config.js')

// ====== 可调参数 ======
const PACE_MS   = 300   // 单次发送节奏（毫秒）
const BATCH_MAX = 12    // 一次合并的最大条目数（避免 params 过大）
const DROP_BASE = 4     // 动态丢弃基础值
const DROP_STEP = 3     // 每多一条指令所增加的丢弃次数
const DROP_MAX  = 18    // 动态丢弃次数上限

function toBool(v) {
  if (typeof v === 'boolean') return v
  if (typeof v === 'string')  return v.toLowerCase() === 'true'
  if (typeof v === 'number')  return v !== 0
  return false
}

Page({
  data: {
    productId: PRODUCT_ID,
    deviceName: DEVICE_NAME,

    // 轮询
    pollMs: POLL_MS,
    polling: false,
    pollTimer: null,

    // 从机实时数据
    s1: { light:0, soil_humi:0, soil_temp:0, co2:0, air_temp:0, air_humi:0, led:false, fan:false, bump:false },
    s2: { light:0, soil_humi:0, soil_temp:0, co2:0, air_temp:0, air_humi:0, led:false, fan:false, bump:false },

    // 阈值 + 模式
    limits: {
      light_low: 0, light_high: 0,
      soilHumi_low: 0, soilHumi_high: 0,
      co2_low: 0, co2_high: 0,
      airTemp_low: 0, airTemp_high: 0,
      airHumi_low: 0, airHumi_high: 0,
      auto_slave: 0
    },
    baseLimits: {
      light_low: 0, light_high: 0,
      soilHumi_low: 0, soilHumi_high: 0,
      co2_low: 0, co2_high: 0,
      airTemp_low: 0, airTemp_high: 0,
      airHumi_low: 0, airHumi_high: 0
    },
    editing: {
      light_low:false, light_high:false,
      soilHumi_low:false, soilHumi_high:false,
      co2_low:false, co2_high:false,
      airTemp_low:false, airTemp_high:false,
      airHumi_low:false, airHumi_high:false
    },
    dirty: {
      light_low:false, light_high:false,
      soilHumi_low:false, soilHumi_high:false,
      co2_low:false, co2_high:false,
      airTemp_low:false, airTemp_high:false,
      airHumi_low:false, airHumi_high:false
    },

    // 防回弹：丢弃计数
    dropNext: {
      led1:0, fan1:0, bump1:0, led2:0, fan2:0, bump2:0, auto:0,
      light_low:0, light_high:0,
      soilHumi_low:0, soilHumi_high:0,
      co2_low:0, co2_high:0,
      airTemp_low:0, airTemp_high:0,
      airHumi_low:0, airHumi_high:0
    },

    // 重发直到一致（开关）
    targets: { led1:null, fan1:null, bump1:null, led2:null, fan2:null, bump2:null },
    retry:   { led1:0,    fan1:0,    bump1:0,    led2:0,    fan2:0,    bump2:0    },
    syncTimer: null,

    // 下发队列（自动合并为一包）
    sendQueue: [],
    sending: false
  },

  // ===== 生命周期 =====
  onLoad() { this.refreshNow(); this.startPolling() },
  onUnload() { this.stopPolling(); this.stopSyncTimer(); this.clearQueue() },

  // ===== 轮询 =====
  startPolling() {
    if (this.data.pollTimer) return
    const t = setInterval(() => this.refreshNow(), this.data.pollMs)
    this.setData({ pollTimer: t, polling: true })
  },
  stopPolling() {
    if (this.data.pollTimer) {
      clearInterval(this.data.pollTimer)
      this.setData({ pollTimer: null, polling: false })
    }
  },
  pausePolling(ms) {
    if (!this.data.pollTimer) return
    this.stopPolling()
    setTimeout(() => this.startPolling(), ms || 1200)
  },

  computeDynamicDrop() {
    const qlen = Array.isArray(this.data.sendQueue) ? this.data.sendQueue.length : 0
    return Math.min(DROP_BASE + (qlen * DROP_STEP), DROP_MAX)
  },

  // ===== 拉属性 =====
  refreshNow() {
    wx.request({
      url: `${ONE_NET_HOST}/thingmodel/query-device-property`,
      method: 'GET',
      header: headers(),
      data: { product_id: this.data.productId, device_name: this.data.deviceName },
      success: (res) => {
        const raw = res.data || {}
        let list = []
        if (Array.isArray(raw.data)) list = raw.data
        else if (raw.data && Array.isArray(raw.data.list)) list = raw.data.list
        else if (raw.data && Array.isArray(raw.data.properties)) list = raw.data.properties
        this.consumePropertyList(list)
      },
      fail: (err) => {
        console.error('[query] fail:', err)
        wx.showToast({ icon:'none', title:'拉取失败' })
      }
    })
  },

  // ===== 消费属性：含防回弹 =====
  consumePropertyList(list) {
    if (!Array.isArray(list)) return
    const s1 = { ...this.data.s1 }
    const s2 = { ...this.data.s2 }
    const limits = { ...this.data.limits }
    const baseLimits = { ...this.data.baseLimits }
    const dropNext = { ...this.data.dropNext }
    const { editing, dirty } = this.data

    const acceptLimitFromCloud = (k, num) => {
      if (dropNext[k] && dropNext[k] > 0) { dropNext[k]--; return }
      baseLimits[k] = num
      if (!editing[k] && !dirty[k]) limits[k] = num
    }

    for (let i = 0; i < list.length; i++) {
      const it = list[i], id = it.identifier, v = it.value
      // s1 sensors
      if (id === 'light_slave1')     s1.light = Number(v)||0
      if (id === 'soil_humi_slave1') s1.soil_humi = Number(v)||0
      if (id === 'soil_temp_slave1') s1.soil_temp = Number(v)||0
      if (id === 'co2_slave1')       s1.co2 = Number(v)||0
      if (id === 'air_temp_slave1')  s1.air_temp = Number(v)||0
      if (id === 'air_humi_slave1')  s1.air_humi = Number(v)||0
      // s1 switches (drop)
      if (id === 'led_slave1')  { if (dropNext.led1  > 0) dropNext.led1--;  else s1.led  = toBool(v) }
      if (id === 'fan_slave1')  { if (dropNext.fan1  > 0) dropNext.fan1--;  else s1.fan  = toBool(v) }
      if (id === 'bump_slave1') { if (dropNext.bump1 > 0) dropNext.bump1--; else s1.bump = toBool(v) }

      // s2 sensors
      if (id === 'light_slave2')     s2.light = Number(v)||0
      if (id === 'soil_humi_slave2') s2.soil_humi = Number(v)||0
      if (id === 'soil_temp_slave2') s2.soil_temp = Number(v)||0
      if (id === 'co2_slave2')       s2.co2 = Number(v)||0
      if (id === 'air_temp_slave2')  s2.air_temp = Number(v)||0
      if (id === 'air_humi_slave2')  s2.air_humi = Number(v)||0
      // s2 switches (drop)
      if (id === 'led_slave2')  { if (dropNext.led2  > 0) dropNext.led2--;  else s2.led  = toBool(v) }
      if (id === 'fan_slave2')  { if (dropNext.fan2  > 0) dropNext.fan2--;  else s2.fan  = toBool(v) }
      if (id === 'bump_slave2') { if (dropNext.bump2 > 0) dropNext.bump2--; else s2.bump = toBool(v) }

      // limits
      if (id === 'light_low')     acceptLimitFromCloud('light_low',     Number(v)||0)
      if (id === 'light_high')    acceptLimitFromCloud('light_high',    Number(v)||0)
      if (id === 'soilHumi_low')  acceptLimitFromCloud('soilHumi_low',  Number(v)||0)
      if (id === 'soilHumi_high') acceptLimitFromCloud('soilHumi_high', Number(v)||0)
      if (id === 'co2_low')       acceptLimitFromCloud('co2_low',       Number(v)||0)
      if (id === 'co2_high')      acceptLimitFromCloud('co2_high',      Number(v)||0)
      if (id === 'airTemp_low')   acceptLimitFromCloud('airTemp_low',   Number(v)||0)
      if (id === 'airTemp_high')  acceptLimitFromCloud('airTemp_high',  Number(v)||0)
      if (id === 'airHumi_low')   acceptLimitFromCloud('airHumi_low',   Number(v)||0)
      if (id === 'airHumi_high')  acceptLimitFromCloud('airHumi_high',  Number(v)||0)

      // mode
      if (id === 'auto_slave') {
        if (dropNext.auto > 0) dropNext.auto--;
        else limits.auto_slave = Number(v)||0
      }
    }

    this.setData({ s1, s2, limits, baseLimits, dropNext })
    if (typeof this.checkSyncAchieved === 'function') this.checkSyncAchieved()
  },

  // ===== 阈值输入：编辑锁 + 脏标记 =====
  onLimitInput(e) {
    const field = e.currentTarget.dataset.field
    const value = e.detail.value
    const limits = { ...this.data.limits, [field]: value }
    const dirty  = { ...this.data.dirty,  [field]: true  }
    this.setData({ limits, dirty })
  },
  onLimitFocus(e) {
    const field = e.currentTarget.dataset.field
    const editing = { ...this.data.editing, [field]: true }
    this.setData({ editing })
  },
  onLimitBlur(e) {
    const field = e.currentTarget.dataset.field
    const editing = { ...this.data.editing, [field]: false }
    this.setData({ editing })
  },

  // ===== 保存阈值（合并下发） =====
  saveLimits() {
    const L = this.data.limits
    const B = this.data.baseLimits || {}
    const D = this.data.dirty || {}

    const order = [
      'light_low','light_high',
      'soilHumi_low','soilHumi_high',
      'co2_low','co2_high',
      'airTemp_low','airTemp_high',
      'airHumi_low','airHumi_high'
    ]
    const isFloat = (k) => (k === 'airTemp_low' || k === 'airTemp_high')
    const eq = (a,b,isF) => {
      const A = Number(a), Bb = Number(b)
      if (Number.isNaN(A) && Number.isNaN(Bb)) return true
      return isF ? Math.abs(A - Bb) < 0.05 : A === Bb
    }

    const changes = []
    for (let i = 0; i < order.length; i++) {
      const k = order[i]
      if (!D[k]) continue
      const val = L[k]
      if (val === '' || val === null || typeof val === 'undefined') continue
      const cur  = Number(val)
      const base = Number(B[k])
      if (!eq(cur, base, isFloat(k))) changes.push({ key:k, value:cur })
    }

    if (changes.length === 0) {
      wx.showToast({ icon:'none', title:'无改动，无需下发' })
      return
    }

    this.pausePolling(1500)

    // 为每个改动项设置动态丢弃
    const dropNext = { ...this.data.dropNext }
    for (let i = 0; i < changes.length; i++) {
      const add = this.computeDynamicDrop()
      dropNext[changes[i].key] = (dropNext[changes[i].key] || 0) + add
      // 入队（队列会自动合并为一包）
      this.enqueueOne(changes[i].key, changes[i].value, { label:`limit:${changes[i].key}` })
    }
    this.setData({ dropNext })

    // 更新基线和脏标记
    const dirty = { ...this.data.dirty }
    const baseLimits = { ...this.data.baseLimits }
    for (let i = 0; i < changes.length; i++) {
      dirty[changes[i].key] = false
      baseLimits[changes[i].key] = changes[i].value
    }
    this.setData({ dirty, baseLimits })
    wx.showToast({ icon:'success', title:`已下发 ${changes.length} 项` })
  },

  // ===== 自动模式 =====
  onAutoSwitch(e) {
    const val = e.detail.value ? 1 : 0
    const limits = { ...this.data.limits, auto_slave: val }
    const add = this.computeDynamicDrop()
    const dropNext = { ...this.data.dropNext, auto: (this.data.dropNext.auto || 0) + add }
    this.setData({ limits, dropNext })
    this.pausePolling(1200)
    this.enqueueOne('auto_slave', val, { priority:true, label:'auto' })
  },

  // ===== 开关控制 =====
  onSwitch(e) {
    const key   = e.currentTarget.dataset.key   // 'led'|'fan'|'bump'
    const slave = e.currentTarget.dataset.slave // '1'|'2'
    const on    = e.detail.value

    const sKey = (slave === '1') ? 's1' : 's2'
    const sObj = { ...this.data[sKey], [key]: on }
    this.setData({ [sKey]: sObj })

    const tKey = `${key}${slave}`
    const add = this.computeDynamicDrop()
    const dropNext = { ...this.data.dropNext, [tKey]: (this.data.dropNext[tKey] || 0) + add }
    this.setData({ dropNext })

    this.pausePolling(1200)
    const field = { led:`led_slave${slave}`, fan:`fan_slave${slave}`, bump:`bump_slave${slave}` }[key]
    this.enqueueOne(field, on, { label:`${key}${slave}` })

    const targets = { ...this.data.targets }
    const retry   = { ...this.data.retry }
    targets[tKey] = on
    retry[tKey] = 0
    this.setData({ targets, retry })
    this.startSyncTimer()
  },

  // ===== 目标达成校验 =====
  checkSyncAchieved() {
    const targets = { ...this.data.targets }
    const retry   = { ...this.data.retry }
    const lanes = [
      ['led','s1','1'], ['fan','s1','1'], ['bump','s1','1'],
      ['led','s2','2'], ['fan','s2','2'], ['bump','s2','2']
    ]
    for (let i = 0; i < lanes.length; i++) {
      const [k, s, idx] = lanes[i]
      const tKey = `${k}${idx}`
      if (targets[tKey] == null) continue
      if (this.data[s][k] === targets[tKey]) {
        targets[tKey] = null
        retry[tKey] = 0
      }
    }
    this.setData({ targets, retry })
  },

  // ===== 重发直到一致（开关）=====
  startSyncTimer() {
    if (this.data.syncTimer) return
    const t = setInterval(() => {
      const targets = { ...this.data.targets }
      const retry   = { ...this.data.retry }
      const lanes = [
        ['led','s1','1'], ['fan','s1','1'], ['bump','s1','1'],
        ['led','s2','2'], ['fan','s2','2'], ['bump','s2','2']
      ]
      let needMore = false
      for (let i = 0; i < lanes.length; i++) {
        const [k, s, idx] = lanes[i]
        const tKey = `${k}${idx}`
        const target = targets[tKey]
        if (target == null) continue
        if (this.data[s][k] === target) {
          targets[tKey] = null
          retry[tKey] = 0
        } else {
          const map = { led:`led_slave${idx}`, fan:`fan_slave${idx}`, bump:`bump_slave${idx}` }
          this.enqueueOne(map[k], target, { priority:true, label:`resend:${k}${idx}` })
          retry[tKey] = (retry[tKey] || 0) + 1
          if (retry[tKey] > 8) { targets[tKey] = null } else { needMore = true }
        }
      }
      this.setData({ targets, retry })
      if (!needMore) this.stopSyncTimer()
    }, 1000)
    this.setData({ syncTimer: t })
  },
  stopSyncTimer() {
    if (this.data.syncTimer) { clearInterval(this.data.syncTimer); this.setData({ syncTimer: null }) }
  },

  // ===== 队列：入队 & 批量合并发送 =====
  enqueueOne(key, value, opts = {}) {
    const item = { key, value, tries: 0, priority: !!opts.priority, label: opts.label || key }
    const q = this.data.sendQueue.slice()
    if (item.priority) q.unshift(item); else q.push(item)
    this.setData({ sendQueue: q })
    this.processQueue()
  },
  clearQueue() { this.setData({ sendQueue: [], sending: false }) },

  processQueue() {
    if (this.data.sending) return
    const q = this.data.sendQueue.slice()
    if (!q.length) return

    // —— 合并队头若干条为一包 params（最后值覆盖前值）——
    const batch = []
    const params = {}
    while (q.length && batch.length < BATCH_MAX) {
      const it = q.shift()
      batch.push(it)
      params[it.key] = it.value  // 同键以最后一次为准
    }

    this.setData({ sendQueue: q, sending: true })

    wx.request({
      url: `${ONE_NET_HOST}/thingmodel/set-device-property`,
      method: 'POST',
      header: headers(),
      data: {
        product_id: this.data.productId,
        device_name: this.data.deviceName,
        params    // ★ 多属性合并下发 ★
      },
      success: () => {
        // 节奏控制：给设备端 RS485 调度和 MQTT 呼吸时间
        setTimeout(() => {
          this.setData({ sending:false })
          this.processQueue()
        }, PACE_MS)
      },
      fail: (err) => {
        console.warn('[set] fail batch:', batch, err)
        // 失败回退：有限重试（把整批回到队头）
        const retryable = []
        for (let i = 0; i < batch.length; i++) {
          const it = batch[i]
          if (it.tries < 3) { it.tries++; retryable.push(it) }
        }
        if (retryable.length) {
          const nq = this.data.sendQueue.slice()
          // 回到队头优先重试
          this.setData({ sendQueue: retryable.concat(nq), sending:false })
        } else {
          this.setData({ sending:false })
        }
        setTimeout(() => this.processQueue(), PACE_MS)
      }
    })
  },

  // 手动刷新
  refreshNowBtn() { this.refreshNow() }
})
