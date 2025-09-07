// utils/config.js
//onenet配置

const PRODUCT_ID  = "qrI98Kqaa6";          // 产品ID
const DEVICE_NAME = "host";                // 设备名称
const AUTHORIZATION = "version=2018-10-31&res=products%2FqrI98Kqaa6%2Fdevices%2Fhost&et=1817825262&method=md5&sign=%2B%2BxubWkH323D9qw6QlXcsQ%3D%3D";  // OneNet 通用鉴权 token 字符串

// 轮询周期（毫秒）
const POLL_MS = 3000;

// OneNet 域名
const ONE_NET_HOST = "https://iot-api.heclouds.com";

// 统一请求头
function headers() {
  return {
    "content-type": "application/json",
    "authorization": AUTHORIZATION
  }
}

module.exports = {
  PRODUCT_ID, DEVICE_NAME, POLL_MS, ONE_NET_HOST, headers
}

console.log("[config] loaded");
