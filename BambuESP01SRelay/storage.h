#pragma once
#include <Arduino.h>
#include <EEPROM.h>
#include "config.h"

// EEPROM 布局
#define EEPROM_MAGIC_ADDR        0     // 4B
#define EEPROM_VERSION_ADDR      4     // 1B
#define EEPROM_WIFI_SSID_ADDR    8     // 33B
#define EEPROM_WIFI_PASS_ADDR    41    // 65B
#define EEPROM_PRINTER_IP_ADDR   106   // 16B
#define EEPROM_DEVICE_ID_ADDR    122   // 33B
#define EEPROM_ACCESS_CODE_ADDR  155   // 17B
#define EEPROM_OTA_URL_ADDR      172   // 129B
#define EEPROM_RELAY_MODE_ADDR   304   // 1B
#define EEPROM_RELAY_TRIG_ADDR   305   // 1B
#define EEPROM_RELAY_ON_ADDR     306   // 2B
#define EEPROM_RELAY_OFF_ADDR    308   // 2B
#define EEPROM_RELAY_TEMP_ADDR   310   // 2B
#define EEPROM_RELAY_OVR_ADDR    312   // 2B
#define EEPROM_RELAY_PAUSE_ADDR  314   // 2B  v3：暂停超时阈值（分钟）
#define EEPROM_RELAY_EVRUN_ADDR  316   // 2B  v3：事件模式吸合时长（分钟）
#define EEPROM_SIZE              512

class StorageManager {
public:
  void begin() {
    EEPROM.begin(EEPROM_SIZE);
  }

  DeviceConfig load() {
    uint32_t magic = 0;
    EEPROM.get(EEPROM_MAGIC_ADDR, magic);
    if (magic != CONFIG_MAGIC) return DeviceConfig();
    /* 版本容错：字符串字段（WiFi/打印机）在所有版本偏移一致，必须无条件沿用；
     * 只有新增字段按版本判断。这样固件版本前后漂移（回退、重复升级）都不会把配置
     * 当成"未配置"，避免设备意外退化成 AP 模式后原 IP 打不开 */
    uint8_t ver = EEPROM.read(EEPROM_VERSION_ADDR);
    if (ver < 2) return DeviceConfig();

    DeviceConfig cfg;
    readStr(EEPROM_WIFI_SSID_ADDR,   cfg.wifi_ssid,           sizeof(cfg.wifi_ssid));
    readStr(EEPROM_WIFI_PASS_ADDR,   cfg.wifi_password,       sizeof(cfg.wifi_password));
    readStr(EEPROM_PRINTER_IP_ADDR,  cfg.printer_ip,          sizeof(cfg.printer_ip));
    readStr(EEPROM_DEVICE_ID_ADDR,   cfg.printer_device_id,   sizeof(cfg.printer_device_id));
    readStr(EEPROM_ACCESS_CODE_ADDR, cfg.printer_access_code, sizeof(cfg.printer_access_code));
    readStr(EEPROM_OTA_URL_ADDR,     cfg.ota_url,             sizeof(cfg.ota_url));

    cfg.relay.mode           = EEPROM.read(EEPROM_RELAY_MODE_ADDR);
    cfg.relay.trigger        = EEPROM.read(EEPROM_RELAY_TRIG_ADDR);
    EEPROM.get(EEPROM_RELAY_ON_ADDR,   cfg.relay.delay_on);
    EEPROM.get(EEPROM_RELAY_OFF_ADDR,  cfg.relay.delay_off);
    EEPROM.get(EEPROM_RELAY_TEMP_ADDR, cfg.relay.temp_threshold);
    EEPROM.get(EEPROM_RELAY_OVR_ADDR,  cfg.relay.override_min);

    // v3 起新增字段：更早版本保持结构体默认值
    if (ver >= 3) {
      EEPROM.get(EEPROM_RELAY_PAUSE_ADDR, cfg.relay.pause_min);
      EEPROM.get(EEPROM_RELAY_EVRUN_ADDR, cfg.relay.event_run_min);
    }

    /* 越界值一律回退默认：版本漂移时这些偏移可能存的是别的字段，
     * 例如 0xFFFF 会被读成 65535 分钟，必须拦住 */
    RelaySettings def;
    cfg.relay.trigger &= 0x0F;
    if (cfg.relay.mode > RELAY_MODE_EVENT)  cfg.relay.mode = def.mode;
    if (cfg.relay.trigger == 0)             cfg.relay.trigger = def.trigger;
    if (cfg.relay.delay_on > 3600)          cfg.relay.delay_on = def.delay_on;
    if (cfg.relay.delay_off > 3600)         cfg.relay.delay_off = def.delay_off;
    if (cfg.relay.override_min > 120)       cfg.relay.override_min = def.override_min;
    if (cfg.relay.pause_min > 1440)         cfg.relay.pause_min = def.pause_min;
    if (cfg.relay.event_run_min > 1440)     cfg.relay.event_run_min = def.event_run_min;
    if (cfg.relay.temp_threshold < 0 ||
        cfg.relay.temp_threshold > 300)     cfg.relay.temp_threshold = def.temp_threshold;
    return cfg;
  }

  void save(const DeviceConfig& cfg) {
    uint32_t magic = CONFIG_MAGIC;
    EEPROM.put(EEPROM_MAGIC_ADDR, magic);
    EEPROM.write(EEPROM_VERSION_ADDR, CONFIG_VERSION);

    writeStr(EEPROM_WIFI_SSID_ADDR,   cfg.wifi_ssid,           sizeof(cfg.wifi_ssid));
    writeStr(EEPROM_WIFI_PASS_ADDR,   cfg.wifi_password,       sizeof(cfg.wifi_password));
    writeStr(EEPROM_PRINTER_IP_ADDR,  cfg.printer_ip,          sizeof(cfg.printer_ip));
    writeStr(EEPROM_DEVICE_ID_ADDR,   cfg.printer_device_id,   sizeof(cfg.printer_device_id));
    writeStr(EEPROM_ACCESS_CODE_ADDR, cfg.printer_access_code, sizeof(cfg.printer_access_code));
    writeStr(EEPROM_OTA_URL_ADDR,     cfg.ota_url,             sizeof(cfg.ota_url));

    EEPROM.write(EEPROM_RELAY_MODE_ADDR, cfg.relay.mode);
    EEPROM.write(EEPROM_RELAY_TRIG_ADDR, cfg.relay.trigger);
    EEPROM.put(EEPROM_RELAY_ON_ADDR,   cfg.relay.delay_on);
    EEPROM.put(EEPROM_RELAY_OFF_ADDR,  cfg.relay.delay_off);
    EEPROM.put(EEPROM_RELAY_TEMP_ADDR, cfg.relay.temp_threshold);
    EEPROM.put(EEPROM_RELAY_OVR_ADDR,  cfg.relay.override_min);
    EEPROM.put(EEPROM_RELAY_PAUSE_ADDR, cfg.relay.pause_min);
    EEPROM.put(EEPROM_RELAY_EVRUN_ADDR, cfg.relay.event_run_min);

    EEPROM.commit();
  }

  void reset() {
    DeviceConfig def;
    save(def);
  }

private:
  static void readStr(int addr, char* dst, size_t len) {
    for (size_t i = 0; i < len; i++) dst[i] = EEPROM.read(addr + i);
    dst[len - 1] = '\0';
  }

  static void writeStr(int addr, const char* src, size_t len) {
    size_t n = strlen(src);
    for (size_t i = 0; i < len; i++) EEPROM.write(addr + i, i < n ? src[i] : 0);
  }
};
