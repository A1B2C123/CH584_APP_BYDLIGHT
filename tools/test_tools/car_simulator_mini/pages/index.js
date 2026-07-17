// pages/index.js
const app = getApp();

Page({
  data: {
    mode: 'plaintext',
    left: {
      connected: false,
      connInfo: '未连接',
      fwRev: '',
      deviceId: '',
      serviceId: '',
      sleep: false,
      runMode: 0,
      colorMode: 1,
      brightness: 65,
      flickerFreq: 0,
      raceMode: false,
    },
    right: {
      connected: false,
      connInfo: '未连接',
      fwRev: '',
      deviceId: '',
      serviceId: '',
      sleep: false,
      runMode: 0,
      colorMode: 1,
      brightness: 65,
      flickerFreq: 0,
      raceMode: false,
    },
    logs: [],
  },

  onLoad() {
    this.addLog('模拟器就绪', 'evt');
    this.addLog('注意：不发起加密握手，设备保持明文模式', 'evt');
  },

  // 切换模式
  switchMode(e) {
    const mode = e.currentTarget.dataset.mode;
    if (mode === 'encrypted') {
      wx.showToast({ title: '仅支持明文模式', icon: 'none' });
      return;
    }
    this.setData({ mode });
  },

  // 扫描设备
  startScan(e) {
    const side = e.currentTarget.dataset.side;
    this.addLog((side === 'L' ? '左灯' : '右灯') + ' 扫描中...', 'evt');

    // 初始化蓝牙适配器
    wx.openBluetoothAdapter({
      success: () => {
        // 开始扫描
        wx.startBluetoothDevicesDiscovery({
          services: [],
          success: () => {
            // 监听设备发现
            wx.onBluetoothDeviceFound((res) => {
              const device = res.devices[0];
              if (device.name && device.name.includes('氛围灯')) {
                wx.stopBluetoothDevicesDiscovery();
                this.connectDevice(side, device);
              }
            });

            // 5秒后停止扫描
            setTimeout(() => {
              wx.stopBluetoothDevicesDiscovery();
              if (!this.data[side].connected) {
                this.addLog('扫描超时，未发现设备', 'err');
              }
            }, 5000);
          },
          fail: (err) => {
            this.addLog('扫描失败: ' + err.errMsg, 'err');
          }
        });
      },
      fail: (err) => {
        this.addLog('蓝牙初始化失败: ' + err.errMsg, 'err');
        wx.showToast({ title: '请打开蓝牙', icon: 'none' });
      }
    });
  },

  // 连接设备
  connectDevice(side, device) {
    this.addLog('连接: ' + device.name, 'evt');
    this.setData({ [side + '.connInfo']: '连接中...' });

    wx.createBLEConnection({
      deviceId: device.deviceId,
      success: () => {
        this.addLog('连接成功', 'evt');
        this.setData({
          [side + '.connected']: true,
          [side + '.deviceId']: device.deviceId,
          [side + '.connInfo']: device.name,
        });

        // 获取服务
        wx.getBLEDeviceServices({
          deviceId: device.deviceId,
          success: (res) => {
            // 找到目标服务
            const service = res.services.find(s =>
              s.uuid.includes('3004') || s.uuid.includes('300b')
            );
            if (service) {
              this.setData({ [side + '.serviceId']: service.uuid });
              this.getCharacteristics(side, device.deviceId, service.uuid);
            }
          }
        });

        // 读取设备信息
        this.readDeviceInfo(side, device.deviceId);
      },
      fail: (err) => {
        this.addLog('连接失败: ' + err.errMsg, 'err');
        this.setData({ [side + '.connInfo']: '连接失败' });
      }
    });
  },

  // 获取特征
  getCharacteristics(side, deviceId, serviceId) {
    wx.getBLEDeviceCharacteristics({
      deviceId,
      serviceId,
      success: (res) => {
        // 订阅所有 Notify 特征
        res.characteristics.forEach(char => {
          if (char.properties.notify) {
            wx.notifyBLECharacteristicValueChange({
              deviceId,
              serviceId,
              characteristicId: char.uuid,
              state: true,
            });
          }
        });

        // 监听 Notify
        wx.onBLECharacteristicValueChange((res) => {
          this.handleNotify(side, res);
        });
      }
    });
  },

  // 读取设备信息
  readDeviceInfo(side, deviceId) {
    // 读取 Model Number
    wx.readBLECharacteristicValue({
      deviceId,
      serviceId: '0000180a-0000-1000-8000-00805f9b34fb',
      characteristicId: app.globalData.MODEL_NUMBER_UUID,
    });

    // 读取 Firmware Revision
    wx.readBLECharacteristicValue({
      deviceId,
      serviceId: '0000180a-0000-1000-8000-00805f9b34fb',
      characteristicId: app.globalData.FIRMWARE_REV_UUID,
    });
  },

  // 处理 Notify
  handleNotify(side, res) {
    const value = new Uint8Array(res.value);
    this.addLog((side === 'L' ? '左灯' : '右灯') + ' Notify: ' + this.toHexString(value), 'evt');
  },

  // 断开连接
  doDisconnect(e) {
    const side = e.currentTarget.dataset.side;
    const deviceId = this.data[side].deviceId;

    wx.closeBLEConnection({
      deviceId,
      success: () => {
        this.setData({
          [side + '.connected']: false,
          [side + '.connInfo']: '未连接',
          [side + '.fwRev']: '',
        });
        this.addLog((side === 'L' ? '左灯' : '右灯') + ' 已断开', 'err');
      }
    });
  },

  // 切换睡眠
  toggleSleep(e) {
    const side = e.currentTarget.dataset.side;
    const on = !this.data[side].sleep;
    this.setData({ [side + '.sleep']: on });
    this.writeChar(side, app.globalData.CHAR_SLEEP_SWITCH, on ? 1 : 0);
    this.addLog((side === 'L' ? '左灯' : '右灯') + ' 灯效: ' + (on ? '开' : '关'), 'evt');
  },

  // 选择模式
  selectMode(e) {
    const side = e.currentTarget.dataset.side;
    const mode = parseInt(e.currentTarget.dataset.mode);
    this.setData({ [side + '.runMode']: mode });
    this.writeChar(side, app.globalData.CHAR_RUN_MODE, mode);
  },

  // 选择颜色模式
  selectColorMode(e) {
    const side = e.currentTarget.dataset.side;
    const mode = parseInt(e.currentTarget.dataset.mode);
    this.setData({ [side + '.colorMode']: mode });
    this.writeChar(side, app.globalData.CHAR_COLOR_MODE, mode);
  },

  // 选择颜色
  selectColor(e) {
    const side = e.currentTarget.dataset.side;
    const r = parseInt(e.currentTarget.dataset.r);
    const g = parseInt(e.currentTarget.dataset.g);
    const b = parseInt(e.currentTarget.dataset.b);
    this.writeColor(side, r, g, b);
  },

  // 亮度变化
  onBrightnessChange(e) {
    const side = e.currentTarget.dataset.side;
    const value = e.detail.value;
    this.setData({ [side + '.brightness']: value });
    this.writeChar(side, app.globalData.CHAR_MANUAL_BRIGHT, value);
  },

  // 选择闪烁频率
  selectFlicker(e) {
    const side = e.currentTarget.dataset.side;
    const freq = parseInt(e.currentTarget.dataset.freq);
    this.setData({ [side + '.flickerFreq']: freq });
    this.writeChar(side, app.globalData.CHAR_FLICKER_FREQ, freq);
  },

  // 切换竞速模式
  toggleRace(e) {
    const side = e.currentTarget.dataset.side;
    const on = !this.data[side].raceMode;
    this.setData({ [side + '.raceMode']: on });
    this.writeChar(side, app.globalData.CHAR_RACE_MODE, on ? 1 : 0);
  },

  // 写入特征值
  writeChar(side, charId, value) {
    const deviceId = this.data[side].deviceId;
    const serviceId = this.data[side].serviceId;

    if (!deviceId || !serviceId) {
      this.addLog('未连接', 'err');
      return;
    }

    const buffer = new ArrayBuffer(1);
    const view = new Uint8Array(buffer);
    view[0] = value;

    wx.writeBLECharacteristicValue({
      deviceId,
      serviceId,
      characteristicId: charId,
      value: buffer,
      success: () => {
        this.addLog('写入成功: ' + charId + ' = ' + value, 'evt');
      },
      fail: (err) => {
        this.addLog('写入失败: ' + err.errMsg, 'err');
      }
    });
  },

  // 写入颜色
  writeColor(side, r, g, b) {
    const deviceId = this.data[side].deviceId;
    const serviceId = this.data[side].serviceId;

    if (!deviceId || !serviceId) {
      this.addLog('未连接', 'err');
      return;
    }

    // 9 字节: R G B R G B R G B
    const buffer = new ArrayBuffer(9);
    const view = new Uint8Array(buffer);
    view[0] = r; view[1] = g; view[2] = b;
    view[3] = r; view[4] = g; view[5] = b;
    view[6] = r; view[7] = g; view[8] = b;

    wx.writeBLECharacteristicValue({
      deviceId,
      serviceId,
      characteristicId: app.globalData.CHAR_COLOR_HEX,
      value: buffer,
      success: () => {
        this.addLog('写入颜色: #' + this.toHex(r) + this.toHex(g) + this.toHex(b), 'evt');
      },
      fail: (err) => {
        this.addLog('写入颜色失败: ' + err.errMsg, 'err');
      }
    });
  },

  // 添加日志
  addLog(msg, cls) {
    const now = new Date();
    const time = now.getHours().toString().padStart(2, '0') + ':' +
                 now.getMinutes().toString().padStart(2, '0') + ':' +
                 now.getSeconds().toString().padStart(2, '0');
    const logs = this.data.logs;
    logs.push({ time, msg, cls });
    if (logs.length > 100) logs.shift();
    this.setData({ logs });
  },

  // 工具函数
  toHexString(buffer) {
    return Array.from(new Uint8Array(buffer))
      .map(b => b.toString(16).padStart(2, '0'))
      .join(' ');
  },

  toHex(n) {
    return n.toString(16).padStart(2, '0').toUpperCase();
  },
});
