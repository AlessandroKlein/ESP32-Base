#include "core/EthernetManager.hpp"

#include <Arduino.h>

#include "hw/HwProfile.hpp"

#if BASE_USE_ETHERNET

#if BASE_NATIVE_ETH
#include <ETH.h>
#else
#include <ETH.h>
#endif

namespace base {

void EthernetManager::apply(const EthernetConfig& cfg) {
  cfg_ = cfg;
  ready_ = false;
  if (!cfg_.enabled) {
    return;
  }

#if BASE_NATIVE_ETH
  // LAN8720A por RMII: reloj de 50 MHz entrando por GPIO0.
  // begin(eth_phy_type_t type, int32_t phy_addr, int mdc, int mdio, int power, eth_clock_mode_t clk_mode)
  ETH.begin(ETH_PHY_LAN8720, cfg_.phyAddr, cfg_.mdcPin, cfg_.mdioPin, cfg_.powerPin, ETH_CLOCK_GPIO0_IN);
  ready_ = true;

#else
  // W5500 por SPI usando la API Arduino ETH
  // begin(eth_phy_type_t type, int32_t phy_addr, int cs, int irq, int rst, spi_host_device_t spi_host, int sck, int miso, int mosi)
  ETH.begin(ETH_PHY_W5500, cfg_.phyAddr, cfg_.csPin, cfg_.irqPin, cfg_.rstPin,
            static_cast<spi_host_device_t>(BASE_ETH_SPI_HOST),
            cfg_.sckPin, cfg_.misoPin, cfg_.mosiPin);
  ready_ = true;
#endif
}

void EthernetManager::loop() {
  // lwIP (nativo y W5500) gestiona DHCP automáticamente; sin mantenimiento.
}

bool EthernetManager::connected() const {
#if BASE_NATIVE_ETH
  return ready_ && ETH.linkUp();
#else
  return ready_ && ETH.linkUp();
#endif
}

String EthernetManager::localIP() const {
#if BASE_NATIVE_ETH
  return ETH.localIP().toString();
#else
  return ETH.localIP().toString();
#endif
}

}  // namespace base
#endif  // BASE_USE_ETHERNET
