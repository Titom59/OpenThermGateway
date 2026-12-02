#pragma once

#include "esphome/components/number/number.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "esphome/core/defines.h"
#ifdef USE_API
#include "esphome/components/api/api_server.h"
#endif
#include "input.h"

#ifndef OPENTHERMGW_OVERRIDE_TIMEOUT_MS
#define OPENTHERMGW_OVERRIDE_TIMEOUT_MS (15UL * 60UL * 1000UL)
#endif

namespace esphome {
namespace OpenThermGateway {

class OpenThermGatewayNumber : public number::Number, public Component, public OpenThermGatewayInput {
protected:
    void setup() override;
    
    // Last time Home Assistant was connected (or the override was set)
    uint32_t m_msLastHAConnected{0};
    uint32_t m_msTimeout{OPENTHERMGW_OVERRIDE_TIMEOUT_MS};

    void control(float value) override {
        this->m_msLastHAConnected = millis();
        this->publish_state(value);
    }

    // Overrides stay active as long as Home Assistant is connected.
    // If HA has been disconnected for longer than the timeout, the override is
    // cleared (set back to 0, also in HA) so the thermostat values pass through again.
    void loop() override {
        if (!this->has_state() || this->state == 0.f)
            return;
        const uint32_t now = millis();
        if (ha_connected()) {
            this->m_msLastHAConnected = now;
            return;
        }
        if (now - this->m_msLastHAConnected > this->m_msTimeout) {
            ESP_LOGW("OpenThermGatewayNumber", "'%s' : Home Assistant disconnected for more than %u min, override cleared",
                     this->get_name().c_str(), (unsigned) (this->m_msTimeout / 60000UL));
            this->publish_state(0);
        }
    }

    static bool ha_connected() {
#ifdef USE_API
        return api::global_api_server != nullptr && api::global_api_server->is_connected(true);
#else
        return false;
#endif
    }

public:
    void set_min_value(float min_value) override { this->traits.set_min_value(min_value); }
    void set_max_value(float max_value) override { this->traits.set_max_value(max_value); }
    void set_step(float step) override { this->traits.set_step(step); }

    // Override value to apply, or 0 when disabled
    float active_override() {
        if (!this->has_state() || this->state == 0.f)
            return 0.f;
        return this->state;
    }
};

} // namespace OpenThermGateway
} // namespace esphome
