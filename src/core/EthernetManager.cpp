#include "core/EthernetManager.hpp"

#include <Arduino.h>

#include "hw/HwProfile.hpp"

#if SEMA_USE_ETHERNET

#if SEMA_NATIVE_ETH
#include <ETH.h>
#else
#include <ETH.h>
#endif

namespace sema {

void EthernetManager::apply(const EthernetConfig& cfg) {
  cfg_ = cfg;
  ready_ = false;
  if (!cfg_.enabled) {
    return;
  }

#if SEMA_NATIVE_ETH
  // LAN8720A por RMII: reloj de 50 MHz entrando por GPIO0.
  ETH.begin(cfg_.phyAddr, cfg_.powerPin, cfg_.mdcPin, cfg_.mdioPin,
            ETH_PHY_LAN8720, ETH_CLOCK_GPIO0_IN);
  ready_ = true;

#else
  // W5500 por SPI usando la API Arduino ETH (simplificada)
  // ETH.begin(phy_type, phy_addr, cs_pin, irq_pin, rst_pin, spi_host, sck, miso, mosi)
  ETH.begin(ETH_PHY_W5500, cfg_.phyAddr, cfg_.csPin, cfg_.irqPin, cfg_.rstPin,
            static_cast<spi_host_device_t>(SEMA_ETH_SPI_HOST),
            cfg_.sckPin, cfg_.misoPin, cfg_.mosiPin);
  ready_ = true;
#endif
}

void EthernetManager::loop() {
  // lwIP (nativo y W5500) gestiona DHCP automáticamente; sin mantenimiento.
}

bool EthernetManager::connected() const {
#if SEMA_NATIVE_ETH
  return ready_ && ETH.linkUp();
#else
  return ready_ && ETH.linkUp();
#endif
  return false;
}

String EthernetManager::localIP() const {
#if SEMA_NATIVE_ETH
  return ETH.localIP().toString();
#else
  return ETH.localIP().toString();
#endif
  return String();
}

}  // namespace sema
#endif  // SEMA_USE_ETHERNET