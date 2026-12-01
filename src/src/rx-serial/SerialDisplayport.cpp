/************************************************************************************
Credits:
  This software is based on and uses software published by Richard Amiss 2023,
  QLiteOSD, which is based on work by Paul Kurucz (pkuruz):opentelem_to_bst_bridge 
  as well as software from d3ngit : djihdfpv_mavlink_to_msp_V2 and 
  crashsalot : VOT_to_DJIFPV

THIS SOFTWARE IS PROVIDED IN AN "AS IS" CONDITION. NO WARRANTIES, WHETHER EXPRESS, 
IMPLIED OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF 
MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE. THE 
COMPANY SHALL NOT, IN ANY CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL OR 
CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.
************************************************************************************/

#if defined(TARGET_RX)

#include "SerialDisplayport.h"
#include "OTA.h"
#include "common.h"
#include "options.h"
#include "devAnalogVbat.h"

static constexpr uint8_t MSP_ANALOG = 110;
static constexpr uint8_t MSP_BATTERY_STATE = 130;
static constexpr uint8_t MSP_DISPLAYPORT = 182;
enum DisplayPortCommand : uint8_t { DisplayHeartbeat = 0, DisplayClear = 2, DisplayWrite = 3, DisplayDraw = 4, DisplaySetOptions = 5 };
static constexpr uint8_t DISPLAY_HD_50X18 = 1;

void SerialDisplayport::send(uint8_t messageID, void * payload, uint8_t size, Stream * _stream)
{
    _stream->write('$');
    _stream->write('M');
    _stream->write('>');
    _stream->write(size);
    _stream->write(messageID);
    uint8_t checksum = size ^ messageID;
    uint8_t * payloadPtr = (uint8_t*)payload;
    for (uint8_t i = 0; i < size; ++i)
    {
      uint8_t b = *(payloadPtr++);
      checksum ^= b;
    }
    _stream->write((uint8_t*)payload, size);
    _stream->write(checksum);
}

uint32_t SerialDisplayport::sendRCFrame(bool frameAvailable, bool frameMissed, uint32_t *channelData)
{
    bool armed = getArmedState();

    msp_status_t status;
    status.task_delta_time = 0;
    status.i2c_error_count = 0;
    status.sensor_status = 0;
    status.flight_mode_flags = armed ? 0x1 : 0x0;
    status.pid_profile = 0;
    status.system_load = 0;
    status.gyro_cycle_time = 0;
    status.box_mode_flags = 0;
    status.arming_disable_flags_count = 1;
    status.arming_disable_flags = armed ? 0x0 : 0x1;
    status.extra_flags = 0;

    // Send status MSP
    send(MSP_STATUS, &status, sizeof(status), _outputPort);

    // Send extended status MSP
    send(MSP_STATUS_EX, &status, sizeof(status), _outputPort);

    const uint32_t millivolts = Vbat_getMillivolts();
    if (millivolts != 0)
    {
        const uint32_t decivolts = (millivolts + 50) / 100;
        const uint16_t centivolts = (millivolts + 5) / 10;
        // MSP_ANALOG carries legacy voltage, mAh, RSSI, current and precise voltage.
        uint8_t analog[] = {
            static_cast<uint8_t>(decivolts > 255 ? 255 : decivolts),
            0, 0, 0, 0, 0, 0,
            static_cast<uint8_t>(centivolts),
            static_cast<uint8_t>(centivolts >> 8)
        };
        send(MSP_ANALOG, analog, sizeof(analog), _outputPort);

        // The native DJI voltage readout uses byte 3 of the Betaflight battery-state reply.
        // The receiver measures pack voltage only, so cell count, capacity and current are unknown.
        uint8_t batteryState[] = {
            0, 0, 0, analog[0], 0, 0, 0, 0, 0, analog[7], analog[8]
        };
        send(MSP_BATTERY_STATE, batteryState, sizeof(batteryState), _outputPort);
    }

    // Repeat the canvas announcement so a late-booting air unit receives it.
    const uint32_t now = millis();
    if (m_lastCanvasOptions == 0 || now - m_lastCanvasOptions >= 1000)
    {
        uint8_t options[] = {DisplaySetOptions, 0, DISPLAY_HD_50X18};
        send(MSP_DISPLAYPORT, options, sizeof(options), _outputPort);
        m_lastCanvasOptions = now;
    }

    // Redraw the entire overlay so an expired battery warning leaves no stale text.
    uint8_t command = DisplayHeartbeat;
    send(MSP_DISPLAYPORT, &command, 1, _outputPort);
    command = DisplayClear;
    send(MSP_DISPLAYPORT, &command, 1, _outputPort);

    const auto writeItem = [this](SurfaceOsdItem item, const char *text) {
        const auto &position = surfaceOsd[item];
        if (!position.enabled)
            return;
        uint8_t payload[34] = {DisplayWrite, position.y, position.x, 0};
        const size_t length = min(strlen(text), static_cast<size_t>(SURFACE_OSD_COLS - position.x));
        memcpy(payload + 4, text, length);
        send(MSP_DISPLAYPORT, payload, length + 4, _outputPort);
    };

    char text[30];
    const bool warningVisible = (now / 500) % 2 == 0;
    const bool linked = connectionState == connected && !failsafe;
    if (linked)
    {
        snprintf(text, sizeof(text), "LQ %u%%", static_cast<unsigned>(linkStats.uplink_Link_quality));
        writeItem(SurfaceLq, text);
        const unsigned rssi = linkStats.active_antenna ? linkStats.uplink_RSSI_2 : linkStats.uplink_RSSI_1;
        snprintf(text, sizeof(text), "RSSI -%u", rssi);
        writeItem(SurfaceRssi, text);
        if (warningVisible && surfaceRssiWarningDbm < 0
            && rssi > static_cast<unsigned>(-surfaceRssiWarningDbm))
        {
            writeItem(SurfaceRssiWarning, "LOW RSSI");
        }

    }
    else
    {
        writeItem(SurfaceLq, "LQ 0%");
        writeItem(SurfaceRssi, "RSSI --");
    }

    if (linked && frameAvailable)
    {
        const int throttle = constrain(static_cast<int>(channelData[1]), CRSF_CHANNEL_VALUE_1000, CRSF_CHANNEL_VALUE_2000);
        const int travel = throttle - CRSF_CHANNEL_VALUE_MID;
        const int fullTravel = travel >= 0
            ? CRSF_CHANNEL_VALUE_2000 - CRSF_CHANNEL_VALUE_MID
            : CRSF_CHANNEL_VALUE_MID - CRSF_CHANNEL_VALUE_1000;
        const int magnitude = (abs(travel) * 100 + fullTravel / 2) / fullTravel;
        if (magnitude == 0)
            snprintf(text, sizeof(text), "THR 0%%");
        else
            snprintf(text, sizeof(text), "THR %c %d%%", travel < 0 ? 'B' : 'F', magnitude);
        writeItem(SurfaceThrottle, text);

        const int steering = constrain(static_cast<int>(channelData[0]), CRSF_CHANNEL_VALUE_1000, CRSF_CHANNEL_VALUE_2000)
            - CRSF_CHANNEL_VALUE_MID;
        constexpr int steeringDeadband = 40;
        if (abs(steering) <= steeringDeadband)
        {
            writeItem(SurfaceSteering, "STR  |");
        }
        else
        {
            const int fullSteering = steering < 0
                ? CRSF_CHANNEL_VALUE_MID - CRSF_CHANNEL_VALUE_1000
                : CRSF_CHANNEL_VALUE_2000 - CRSF_CHANNEL_VALUE_MID;
            const int arrowIndex = (abs(steering) - steeringDeadband - 1) * 3 / (fullSteering - steeringDeadband);
            static constexpr const char *left[] = {"STR <", "STR <<", "STR <<<"};
            static constexpr const char *right[] = {"STR >", "STR >>", "STR >>>"};
            writeItem(SurfaceSteering, steering < 0 ? left[arrowIndex] : right[arrowIndex]);
        }
    }
    else
    {
        writeItem(SurfaceThrottle, "THR --%");
        writeItem(SurfaceSteering, "STR --");
    }

    if (millivolts)
    {
        const int range = surfaceBatteryFullMv - surfaceBatteryEmptyMv;
        const int aboveEmpty = constrain(static_cast<int>(millivolts) - surfaceBatteryEmptyMv, 0, range);
        snprintf(text, sizeof(text), "BAT %d%%", (aboveEmpty * 100 + range / 2) / range);
        writeItem(SurfaceBattery, text);

        if (millivolts < surfaceBatteryWarningMv && warningVisible)
            writeItem(SurfaceBatteryWarning, "LOW BAT");
    }

    command = DisplayDraw;
    send(MSP_DISPLAYPORT, &command, 1, _outputPort);

    return MSP_MSG_PERIOD_MS;   // Send MSP msgs to DJI at 10Hz
}

void SerialDisplayport::processBytes(uint8_t *bytes, u_int16_t size)
{
    // Super-basic air-unit detection:
    // Wait for at least 6 bytes to be received (minimum MSP msg length)
    // before we decide we are connected to a DJI air unit
    if (m_receivedBytes < 6)
    {
      m_receivedBytes += size;
    }
}

bool SerialDisplayport::getArmedState()
{
    if (firmwareOptions.dji_permanently_armed)
    {
        // If we are using permanent arming then we need to make sure the air-unti is connected
        // The O3 needs to see the arm state change (i.e. false --> true) after is has fully booted
        // Wait for activity on the UART from the air-unit, then wait 10 seconds before arming

        if (m_receivedBytes >= 6)
        {
            // Start the timer if it's the first time receiving 6 or more bytes
            if (m_receivedTimestamp == 0)
            {
                m_receivedTimestamp = millis();
            }
            // Arm permanently after 10 seconds
            return millis() > m_receivedTimestamp + 10000;
        }

        return false;
    }
    else
    {
        // If we are not using permanent arming then we don't need to wait for the air-unit to be connected
        // The arm channel will provide the required state change to arm the O3
        return isArmed;
    }
}

#endif // defined(TARGET_RX)
